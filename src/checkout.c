#include "../include/gitlet.h"

/* Checkout file from a specific commit */
int gitlet_checkout_file(const GitletRepo *repo, const char *commit_id, const char *filename) {
    if (!repo || !commit_id || !filename) {
        fprintf(stderr, "Error: Invalid arguments\n");
        return -1;
    }

    /* Find the commit (support short SHA1) */
    char full_sha1[SHA1_LENGTH];
    strncpy(full_sha1, commit_id, SHA1_LENGTH - 1);
    full_sha1[SHA1_LENGTH - 1] = '\0';

    /* If short SHA1, find full SHA1 */
    if (strlen(commit_id) < SHA1_LENGTH - 1) {
        char objects_path[MAX_PATH];
        snprintf(objects_path, sizeof(objects_path), "%s/.gitlet/objects", repo->repo_path);

        DIR *dir = opendir(objects_path);
        if (!dir) {
            fprintf(stderr, "Error: No commit with that id exists.\n");
            return -1;
        }

        int found = 0;
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }

            char subdir_path[MAX_PATH];
            snprintf(subdir_path, sizeof(subdir_path), "%s/%s", objects_path, entry->d_name);

            DIR *subdir = opendir(subdir_path);
            if (!subdir) {
                continue;
            }

            struct dirent *sub_entry;
            while ((sub_entry = readdir(subdir)) != NULL) {
                if (strcmp(sub_entry->d_name, ".") == 0 || strcmp(sub_entry->d_name, "..") == 0) {
                    continue;
                }

                char sha1[SHA1_LENGTH];
                snprintf(sha1, sizeof(sha1), "%.2s%s", entry->d_name, sub_entry->d_name);

                if (strncmp(sha1, commit_id, strlen(commit_id)) == 0) {
                    strncpy(full_sha1, sha1, SHA1_LENGTH - 1);
                    full_sha1[SHA1_LENGTH - 1] = '\0';
                    found = 1;
                    break;
                }
            }

            closedir(subdir);
            if (found) {
                break;
            }
        }

        closedir(dir);

        if (!found) {
            fprintf(stderr, "Error: No commit with that id exists.\n");
            return -1;
        }
    }

    /* Load commit */
    Commit *commit = gitlet_commit_load(repo, full_sha1);
    if (!commit) {
        fprintf(stderr, "Error: No commit with that id exists.\n");
        return -1;
    }

    /* Find the file in the commit */
    Blob *target_blob = NULL;
    for (int i = 0; i < commit->blob_count; i++) {
        if (commit->blobs[i] && strcmp(commit->blobs[i]->filename, filename) == 0) {
            target_blob = commit->blobs[i];
            break;
        }
    }

    if (!target_blob) {
        fprintf(stderr, "Error: File does not exist in that commit.\n");
        gitlet_commit_free(commit);
        return -1;
    }

    /* Load blob content */
    Blob *blob = gitlet_blob_load(repo, target_blob->sha1);
    if (!blob) {
        fprintf(stderr, "Error: Failed to load blob\n");
        gitlet_commit_free(commit);
        return -1;
    }

    /* Write file to working directory */
    char file_path[MAX_PATH];
    snprintf(file_path, sizeof(file_path), "%s/%s", repo->repo_path, filename);

    if (gitlet_write_file(file_path, blob->content, blob->size) != 0) {
        fprintf(stderr, "Error: Failed to write file\n");
        gitlet_blob_free(blob);
        gitlet_commit_free(commit);
        return -1;
    }

    gitlet_blob_free(blob);
    gitlet_commit_free(commit);

    return 0;
}

/* Checkout to a branch */
int gitlet_checkout_branch(const GitletRepo *repo, const char *branch_name) {
    if (!repo || !branch_name) {
        fprintf(stderr, "Error: Invalid arguments\n");
        return -1;
    }

    /* Check if branch exists */
    int branch_found = 0;
    for (int i = 0; i < repo->branch_count; i++) {
        if (strcmp(repo->branches[i].name, branch_name) == 0) {
            branch_found = 1;
            break;
        }
    }

    if (!branch_found) {
        fprintf(stderr, "Error: No such branch exists.\n");
        return -1;
    }

    /* Check if there are uncommitted changes */
    if (repo->staging.count > 0) {
        fprintf(stderr, "Error: There is an untracked file in the way; delete it or add it first.\n");
        return -1;
    }

    /* Load branch commit */
    char branch_path[MAX_PATH];
    snprintf(branch_path, sizeof(branch_path), "%s/.gitlet/refs/heads/%s", repo->repo_path, branch_name);

    size_t size;
    char *commit_sha1 = gitlet_read_file(branch_path, &size);
    if (!commit_sha1) {
        fprintf(stderr, "Error: Failed to load branch\n");
        return -1;
    }

    /* Remove newline */
    char *newline = strchr(commit_sha1, '\n');
    if (newline) {
        *newline = '\0';
    }

    /* Load commit */
    Commit *commit = gitlet_commit_load(repo, commit_sha1);
    if (!commit) {
        fprintf(stderr, "Error: Failed to load commit\n");
        free(commit_sha1);
        return -1;
    }

    /* Clear working directory files that are tracked in current commit */
    Commit *current_commit = NULL;
    if (strlen(repo->head) > 0) {
        current_commit = gitlet_commit_load(repo, repo->head);
    }

    if (current_commit) {
        for (int i = 0; i < current_commit->blob_count; i++) {
            if (current_commit->blobs[i]) {
                char file_path[MAX_PATH];
                snprintf(file_path, sizeof(file_path), "%s/%s", repo->repo_path, current_commit->blobs[i]->filename);

                /* Check if file exists in new commit */
                int file_in_new_commit = 0;
                for (int j = 0; j < commit->blob_count; j++) {
                    if (commit->blobs[j] && strcmp(commit->blobs[j]->filename, current_commit->blobs[i]->filename) == 0) {
                        file_in_new_commit = 1;
                        break;
                    }
                }

                if (!file_in_new_commit) {
#ifdef _WIN32
                    _unlink(file_path);
#else
                    unlink(file_path);
#endif
                }
            }
        }
        gitlet_commit_free(current_commit);
    }

    /* Checkout all files from new commit */
    for (int i = 0; i < commit->blob_count; i++) {
        if (commit->blobs[i]) {
            Blob *blob = gitlet_blob_load(repo, commit->blobs[i]->sha1);
            if (blob) {
                char file_path[MAX_PATH];
                snprintf(file_path, sizeof(file_path), "%s/%s", repo->repo_path, commit->blobs[i]->filename);

                /* Create directory if needed */
                char *last_slash = strrchr(file_path, '/');
                if (last_slash) {
                    *last_slash = '\0';
                    gitlet_mkdir_p(file_path);
                    *last_slash = '/';
                }

                gitlet_write_file(file_path, blob->content, blob->size);
                gitlet_blob_free(blob);
            }
        }
    }

    /* Update HEAD and current branch */
    gitlet_update_head(repo, commit_sha1);
    gitlet_update_current_branch(repo, branch_name);

    free(commit_sha1);
    gitlet_commit_free(commit);

    return 0;
}

/* Create a new branch */
int gitlet_branch(const GitletRepo *repo, const char *branch_name) {
    if (!repo || !branch_name) {
        fprintf(stderr, "Error: Invalid arguments\n");
        return -1;
    }

    /* Check if branch already exists */
    for (int i = 0; i < repo->branch_count; i++) {
        if (strcmp(repo->branches[i].name, branch_name) == 0) {
            fprintf(stderr, "Error: A branch with that name already exists.\n");
            return -1;
        }
    }

    /* Create branch file */
    char branch_path[MAX_PATH];
    snprintf(branch_path, sizeof(branch_path), "%s/.gitlet/refs/heads/%s", repo->repo_path, branch_name);

    FILE *file = fopen(branch_path, "w");
    if (!file) {
        fprintf(stderr, "Error: Failed to create branch\n");
        return -1;
    }

    fprintf(file, "%s\n", repo->head);
    fclose(file);

    return 0;
}

/* Remove a branch */
int gitlet_rm_branch(const GitletRepo *repo, const char *branch_name) {
    if (!repo || !branch_name) {
        fprintf(stderr, "Error: Invalid arguments\n");
        return -1;
    }

    /* Check if branch exists */
    int branch_found = 0;
    for (int i = 0; i < repo->branch_count; i++) {
        if (strcmp(repo->branches[i].name, branch_name) == 0) {
            branch_found = 1;
            break;
        }
    }

    if (!branch_found) {
        fprintf(stderr, "Error: A branch with that name does not exist.\n");
        return -1;
    }

    /* Check if it's the current branch */
    char *current_branch = gitlet_get_current_branch(repo);
    if (current_branch && strcmp(current_branch, branch_name) == 0) {
        fprintf(stderr, "Error: Cannot remove the current branch.\n");
        free(current_branch);
        return -1;
    }
    if (current_branch) {
        free(current_branch);
    }

    /* Remove branch file */
    char branch_path[MAX_PATH];
    snprintf(branch_path, sizeof(branch_path), "%s/.gitlet/refs/heads/%s", repo->repo_path, branch_name);

#ifdef _WIN32
    _unlink(branch_path);
#else
    unlink(branch_path);
#endif

    return 0;
}

/* Reset to a specific commit */
int gitlet_reset(const GitletRepo *repo, const char *commit_id) {
    if (!repo || !commit_id) {
        fprintf(stderr, "Error: Invalid arguments\n");
        return -1;
    }

    /* Find the commit (support short SHA1) */
    char full_sha1[SHA1_LENGTH];
    strncpy(full_sha1, commit_id, SHA1_LENGTH - 1);
    full_sha1[SHA1_LENGTH - 1] = '\0';

    /* If short SHA1, find full SHA1 */
    if (strlen(commit_id) < SHA1_LENGTH - 1) {
        char objects_path[MAX_PATH];
        snprintf(objects_path, sizeof(objects_path), "%s/.gitlet/objects", repo->repo_path);

        DIR *dir = opendir(objects_path);
        if (!dir) {
            fprintf(stderr, "Error: No commit with that id exists.\n");
            return -1;
        }

        int found = 0;
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }

            char subdir_path[MAX_PATH];
            snprintf(subdir_path, sizeof(subdir_path), "%s/%s", objects_path, entry->d_name);

            DIR *subdir = opendir(subdir_path);
            if (!subdir) {
                continue;
            }

            struct dirent *sub_entry;
            while ((sub_entry = readdir(subdir)) != NULL) {
                if (strcmp(sub_entry->d_name, ".") == 0 || strcmp(sub_entry->d_name, "..") == 0) {
                    continue;
                }

                char sha1[SHA1_LENGTH];
                snprintf(sha1, sizeof(sha1), "%.2s%s", entry->d_name, sub_entry->d_name);

                if (strncmp(sha1, commit_id, strlen(commit_id)) == 0) {
                    strncpy(full_sha1, sha1, SHA1_LENGTH - 1);
                    full_sha1[SHA1_LENGTH - 1] = '\0';
                    found = 1;
                    break;
                }
            }

            closedir(subdir);
            if (found) {
                break;
            }
        }

        closedir(dir);

        if (!found) {
            fprintf(stderr, "Error: No commit with that id exists.\n");
            return -1;
        }
    }

    /* Load commit */
    Commit *commit = gitlet_commit_load(repo, full_sha1);
    if (!commit) {
        fprintf(stderr, "Error: No commit with that id exists.\n");
        return -1;
    }

    /* Checkout all files from the commit */
    for (int i = 0; i < commit->blob_count; i++) {
        if (commit->blobs[i]) {
            Blob *blob = gitlet_blob_load(repo, commit->blobs[i]->sha1);
            if (blob) {
                char file_path[MAX_PATH];
                snprintf(file_path, sizeof(file_path), "%s/%s", repo->repo_path, commit->blobs[i]->filename);

                /* Create directory if needed */
                char *last_slash = strrchr(file_path, '/');
                if (last_slash) {
                    *last_slash = '\0';
                    gitlet_mkdir_p(file_path);
                    *last_slash = '/';
                }

                gitlet_write_file(file_path, blob->content, blob->size);
                gitlet_blob_free(blob);
            }
        }
    }

    /* Update HEAD and current branch */
    gitlet_update_head(repo, full_sha1);

    char *current_branch = gitlet_get_current_branch(repo);
    if (current_branch) {
        gitlet_update_branch(repo, current_branch, full_sha1);
        free(current_branch);
    }

    /* Clear staging area */
    char staging_path[MAX_PATH];
    snprintf(staging_path, sizeof(staging_path), "%s/.gitlet/staging", repo->repo_path);

    DIR *dir = opendir(staging_path);
    if (dir) {
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }

            char file_path[MAX_PATH];
            snprintf(file_path, sizeof(file_path), "%s/%s", staging_path, entry->d_name);
#ifdef _WIN32
            _unlink(file_path);
#else
            unlink(file_path);
#endif
        }
        closedir(dir);
    }

    gitlet_commit_free(commit);

    return 0;
}

/* Merge a branch */
int gitlet_merge(const GitletRepo *repo, const char *branch_name) {
    if (!repo || !branch_name) {
        fprintf(stderr, "Error: Invalid arguments\n");
        return -1;
    }

    /* Check if branch exists */
    int branch_found = 0;
    for (int i = 0; i < repo->branch_count; i++) {
        if (strcmp(repo->branches[i].name, branch_name) == 0) {
            branch_found = 1;
            break;
        }
    }

    if (!branch_found) {
        fprintf(stderr, "Error: A branch with that name does not exist.\n");
        return -1;
    }

    /* Check if it's the current branch */
    char *current_branch = gitlet_get_current_branch(repo);
    if (current_branch && strcmp(current_branch, branch_name) == 0) {
        fprintf(stderr, "Error: Cannot merge a branch with itself.\n");
        free(current_branch);
        return -1;
    }

    /* Check for uncommitted changes */
    if (repo->staging.count > 0) {
        fprintf(stderr, "Error: You have uncommitted changes.\n");
        if (current_branch) {
            free(current_branch);
        }
        return -1;
    }

    /* Load current commit */
    Commit *current_commit = NULL;
    if (strlen(repo->head) > 0) {
        current_commit = gitlet_commit_load(repo, repo->head);
    }

    if (!current_commit) {
        fprintf(stderr, "Error: Failed to load current commit\n");
        if (current_branch) {
            free(current_branch);
        }
        return -1;
    }

    /* Load branch commit */
    char branch_path[MAX_PATH];
    snprintf(branch_path, sizeof(branch_path), "%s/.gitlet/refs/heads/%s", repo->repo_path, branch_name);

    size_t size;
    char *branch_commit_sha1 = gitlet_read_file(branch_path, &size);
    if (!branch_commit_sha1) {
        fprintf(stderr, "Error: Failed to load branch\n");
        gitlet_commit_free(current_commit);
        if (current_branch) {
            free(current_branch);
        }
        return -1;
    }

    /* Remove newline */
    char *newline = strchr(branch_commit_sha1, '\n');
    if (newline) {
        *newline = '\0';
    }

    Commit *branch_commit = gitlet_commit_load(repo, branch_commit_sha1);
    if (!branch_commit) {
        fprintf(stderr, "Error: Failed to load branch commit\n");
        free(branch_commit_sha1);
        gitlet_commit_free(current_commit);
        if (current_branch) {
            free(current_branch);
        }
        return -1;
    }

    /* Find split point (simplified: use parent of current commit) */
    char *split_point = current_commit->parent;

    /* Check if branch commit is an ancestor of current commit */
    if (strcmp(branch_commit_sha1, split_point) == 0) {
        printf("Given branch is an ancestor of the current branch.\n");
        free(branch_commit_sha1);
        gitlet_commit_free(branch_commit);
        gitlet_commit_free(current_commit);
        if (current_branch) {
            free(current_branch);
        }
        return 0;
    }

    /* Check if current commit is an ancestor of branch commit */
    if (strcmp(current_commit->sha1, split_point) == 0) {
        printf("Current branch fast-forwarded.\n");
        gitlet_checkout_branch(repo, branch_name);
        free(branch_commit_sha1);
        gitlet_commit_free(branch_commit);
        gitlet_commit_free(current_commit);
        if (current_branch) {
            free(current_branch);
        }
        return 0;
    }

    /* Perform merge (simplified) */
    /* TODO: Implement proper conflict detection and resolution */

    /* Create merge commit */
    Commit *merge_commit = gitlet_commit_create(
        "Merged " /* branch_name */ " into " /* current_branch */,
        current_commit->sha1,
        branch_commit_sha1
    );

    if (!merge_commit) {
        fprintf(stderr, "Error: Failed to create merge commit\n");
        free(branch_commit_sha1);
        gitlet_commit_free(branch_commit);
        gitlet_commit_free(current_commit);
        if (current_branch) {
            free(current_branch);
        }
        return -1;
    }

    /* Copy blobs from both commits (simplified) */
    merge_commit->blob_count = current_commit->blob_count + branch_commit->blob_count;
    merge_commit->blobs = malloc(sizeof(Blob*) * merge_commit->blob_count);

    int index = 0;
    for (int i = 0; i < current_commit->blob_count; i++) {
        merge_commit->blobs[index++] = current_commit->blobs[i];
    }

    for (int i = 0; i < branch_commit->blob_count; i++) {
        /* Check if file already exists */
        int file_exists = 0;
        for (int j = 0; j < current_commit->blob_count; j++) {
            if (strcmp(current_commit->blobs[j]->filename, branch_commit->blobs[i]->filename) == 0) {
                file_exists = 1;
                break;
            }
        }

        if (!file_exists) {
            merge_commit->blobs[index++] = branch_commit->blobs[i];
        }
    }

    merge_commit->blob_count = index;

    /* Save merge commit */
    if (gitlet_commit_save(repo, merge_commit) != 0) {
        fprintf(stderr, "Error: Failed to save merge commit\n");
        gitlet_commit_free(merge_commit);
        free(branch_commit_sha1);
        gitlet_commit_free(branch_commit);
        gitlet_commit_free(current_commit);
        if (current_branch) {
            free(current_branch);
        }
        return -1;
    }

    /* Update HEAD and current branch */
    gitlet_update_head(repo, merge_commit->sha1);
    if (current_branch) {
        gitlet_update_branch(repo, current_branch, merge_commit->sha1);
        free(current_branch);
    }

    /* Checkout files from merge commit */
    for (int i = 0; i < merge_commit->blob_count; i++) {
        if (merge_commit->blobs[i]) {
            Blob *blob = gitlet_blob_load(repo, merge_commit->blobs[i]->sha1);
            if (blob) {
                char file_path[MAX_PATH];
                snprintf(file_path, sizeof(file_path), "%s/%s", repo->repo_path, merge_commit->blobs[i]->filename);

                /* Create directory if needed */
                char *last_slash = strrchr(file_path, '/');
                if (last_slash) {
                    *last_slash = '\0';
                    gitlet_mkdir_p(file_path);
                    *last_slash = '/';
                }

                gitlet_write_file(file_path, blob->content, blob->size);
                gitlet_blob_free(blob);
            }
        }
    }

    free(branch_commit_sha1);
    gitlet_commit_free(merge_commit);
    gitlet_commit_free(branch_commit);
    gitlet_commit_free(current_commit);

    return 0;
}