#include "../include/gitlet.h"

/* Add file to staging area */
int gitlet_add(const GitletRepo *repo, const char *filename) {
    if (!repo || !filename) {
        fprintf(stderr, "Error: Invalid arguments\n");
        return -1;
    }

    /* Check if file exists */
    char file_path[MAX_PATH];
    snprintf(file_path, sizeof(file_path), "%s/%s", repo->repo_path, filename);

    if (!gitlet_file_exists(file_path)) {
        fprintf(stderr, "Error: File %s does not exist.\n", filename);
        return -1;
    }

    /* Read file content */
    size_t size;
    char *content = gitlet_read_file(file_path, &size);
    if (!content) {
        fprintf(stderr, "Error: Failed to read file %s\n", filename);
        return -1;
    }

    /* Create blob */
    Blob *blob = gitlet_blob_create(filename, content, size);
    free(content);

    if (!blob) {
        fprintf(stderr, "Error: Failed to create blob for %s\n", filename);
        return -1;
    }

    /* Save blob to repository */
    if (gitlet_blob_save(repo, blob) != 0) {
        fprintf(stderr, "Error: Failed to save blob for %s\n", filename);
        gitlet_blob_free(blob);
        return -1;
    }

    /* Save to staging area */
    char staging_path[MAX_PATH];
    snprintf(staging_path, sizeof(staging_path), "%s/.gitlet/staging/%s", repo->repo_path, filename);

    if (gitlet_write_file(staging_path, blob->content, blob->size) != 0) {
        fprintf(stderr, "Error: Failed to stage file %s\n", filename);
        gitlet_blob_free(blob);
        return -1;
    }

    gitlet_blob_free(blob);
    return 0;
}

/* Remove file from staging area */
int gitlet_remove(const GitletRepo *repo, const char *filename) {
    if (!repo || !filename) {
        fprintf(stderr, "Error: Invalid arguments\n");
        return -1;
    }

    char staging_path[MAX_PATH];
    snprintf(staging_path, sizeof(staging_path), "%s/.gitlet/staging/%s", repo->repo_path, filename);

    if (!gitlet_file_exists(staging_path)) {
        fprintf(stderr, "Error: No reason to remove the file.\n");
        return -1;
    }

#ifdef _WIN32
    _unlink(staging_path);
#else
    unlink(staging_path);
#endif

    return 0;
}

/* Commit staged changes */
int gitlet_commit(const GitletRepo *repo, const char *message) {
    if (!repo || !message) {
        fprintf(stderr, "Error: Invalid arguments\n");
        return -1;
    }

    if (strlen(message) == 0) {
        fprintf(stderr, "Error: Please enter a commit message.\n");
        return -1;
    }

    /* Check if there are any staged changes */
    if (repo->staging.count == 0) {
        fprintf(stderr, "Error: No changes added to the commit.\n");
        return -1;
    }

    /* Load parent commit */
    Commit *parent_commit = NULL;
    if (strlen(repo->head) > 0) {
        parent_commit = gitlet_commit_load(repo, repo->head);
    }

    /* Create new commit */
    Commit *new_commit = gitlet_commit_create(message,
                                              parent_commit ? parent_commit->sha1 : NULL,
                                              NULL);

    if (!new_commit) {
        fprintf(stderr, "Error: Failed to create commit\n");
        if (parent_commit) {
            gitlet_commit_free(parent_commit);
        }
        return -1;
    }

    /* Copy blobs from staging area */
    new_commit->blob_count = repo->staging.count;
    new_commit->blobs = malloc(sizeof(Blob*) * repo->staging.count);

    for (int i = 0; i < repo->staging.count; i++) {
        new_commit->blobs[i] = repo->staging.blobs[i];
    }

    /* Save commit */
    if (gitlet_commit_save(repo, new_commit) != 0) {
        fprintf(stderr, "Error: Failed to save commit\n");
        gitlet_commit_free(new_commit);
        if (parent_commit) {
            gitlet_commit_free(parent_commit);
        }
        return -1;
    }

    /* Update HEAD */
    if (gitlet_update_head(repo, new_commit->sha1) != 0) {
        fprintf(stderr, "Error: Failed to update HEAD\n");
        gitlet_commit_free(new_commit);
        if (parent_commit) {
            gitlet_commit_free(parent_commit);
        }
        return -1;
    }

    /* Update current branch */
    char *current_branch = gitlet_get_current_branch(repo);
    if (current_branch) {
        gitlet_update_branch(repo, current_branch, new_commit->sha1);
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

    gitlet_commit_free(new_commit);
    if (parent_commit) {
        gitlet_commit_free(parent_commit);
    }

    return 0;
}

/* Display commit log */
void gitlet_log(const GitletRepo *repo) {
    if (!repo) {
        return;
    }

    char current_sha1[SHA1_LENGTH];
    strncpy(current_sha1, repo->head, SHA1_LENGTH - 1);
    current_sha1[SHA1_LENGTH - 1] = '\0';

    while (strlen(current_sha1) > 0) {
        Commit *commit = gitlet_commit_load(repo, current_sha1);
        if (!commit) {
            break;
        }

        printf("===\n");
        printf("commit %s\n", commit->sha1);

        if (strlen(commit->second_parent) > 0) {
            printf("Merge: %.7s %.7s\n", commit->parent, commit->second_parent);
        }

        char time_str[100];
        gitlet_format_time(time_str, sizeof(time_str), commit->timestamp);
        printf("Date: %s\n", time_str);
        printf("%s\n\n", commit->message);

        strncpy(current_sha1, commit->parent, SHA1_LENGTH - 1);
        current_sha1[SHA1_LENGTH - 1] = '\0';

        gitlet_commit_free(commit);
    }
}

/* Display global log */
void gitlet_global_log(const GitletRepo *repo) {
    if (!repo) {
        return;
    }

    /* Iterate through all commits in objects directory */
    char objects_path[MAX_PATH];
    snprintf(objects_path, sizeof(objects_path), "%s/.gitlet/objects", repo->repo_path);

    DIR *dir = opendir(objects_path);
    if (!dir) {
        return;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        /* Iterate through subdirectories */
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

            /* Build full SHA1 */
            char sha1[SHA1_LENGTH];
            snprintf(sha1, sizeof(sha1), "%.2s%s", entry->d_name, sub_entry->d_name);

            /* Load and display commit */
            Commit *commit = gitlet_commit_load(repo, sha1);
            if (commit) {
                printf("===\n");
                printf("commit %s\n", commit->sha1);

                if (strlen(commit->second_parent) > 0) {
                    printf("Merge: %.7s %.7s\n", commit->parent, commit->second_parent);
                }

                char time_str[100];
                gitlet_format_time(time_str, sizeof(time_str), commit->timestamp);
                printf("Date: %s\n", time_str);
                printf("%s\n\n", commit->message);

                gitlet_commit_free(commit);
            }
        }

        closedir(subdir);
    }

    closedir(dir);
}

/* Display repository status */
void gitlet_status(const GitletRepo *repo) {
    if (!repo) {
        return;
    }

    printf("=== Branches ===\n");
    char *current_branch = gitlet_get_current_branch(repo);
    for (int i = 0; i < repo->branch_count; i++) {
        if (current_branch && strcmp(repo->branches[i].name, current_branch) == 0) {
            printf("*");
        }
        printf("%s\n", repo->branches[i].name);
    }
    if (current_branch) {
        free(current_branch);
    }
    printf("\n");

    printf("=== Staged Files ===\n");
    for (int i = 0; i < repo->staging.count; i++) {
        if (repo->staging.blobs[i]) {
            printf("%s\n", repo->staging.blobs[i]->filename);
        }
    }
    printf("\n");

    printf("=== Modifications Not Staged For Commit ===\n");
    /* TODO: Implement modification tracking */
    printf("\n");

    printf("=== Untracked Files ===\n");
    /* TODO: Implement untracked file detection */
    printf("\n");
}