#include "../include/gitlet.h"

/* Check if gitlet repository exists */
int gitlet_repo_exists(const char *path) {
    char gitlet_path[MAX_PATH];
    snprintf(gitlet_path, sizeof(gitlet_path), "%s/.gitlet", path);
    return gitlet_is_directory(gitlet_path);
}

/* Initialize a new gitlet repository */
int gitlet_init(const char *path) {
    if (!path) {
        fprintf(stderr, "Error: Invalid path\n");
        return -1;
    }

    /* Check if repository already exists */
    if (gitlet_repo_exists(path)) {
        fprintf(stderr, "Error: A gitlet version control system already exists in the current directory.\n");
        return -1;
    }

    /* Create .gitlet directory structure */
    char gitlet_path[MAX_PATH];
    snprintf(gitlet_path, sizeof(gitlet_path), "%s/.gitlet", path);

    if (gitlet_mkdir_p(gitlet_path) != 0) {
        fprintf(stderr, "Error: Failed to create .gitlet directory\n");
        return -1;
    }

    /* Create subdirectories */
    char objects_path[MAX_PATH];
    snprintf(objects_path, sizeof(objects_path), "%s/.gitlet/objects", path);
    gitlet_mkdir_p(objects_path);

    char refs_path[MAX_PATH];
    snprintf(refs_path, sizeof(refs_path), "%s/.gitlet/refs/heads", path);
    gitlet_mkdir_p(refs_path);

    char staging_path[MAX_PATH];
    snprintf(staging_path, sizeof(staging_path), "%s/.gitlet/staging", path);
    gitlet_mkdir_p(staging_path);

    /* Create initial commit */
    Commit *initial_commit = gitlet_commit_create("initial commit", NULL, NULL);
    if (!initial_commit) {
        fprintf(stderr, "Error: Failed to create initial commit\n");
        return -1;
    }

    /* Create temporary repo structure to save commit */
    GitletRepo temp_repo;
    strncpy(temp_repo.repo_path, path, MAX_PATH - 1);
    temp_repo.repo_path[MAX_PATH - 1] = '\0';

    if (gitlet_commit_save(&temp_repo, initial_commit) != 0) {
        fprintf(stderr, "Error: Failed to save initial commit\n");
        gitlet_commit_free(initial_commit);
        return -1;
    }

    /* Create HEAD file pointing to initial commit */
    char head_path[MAX_PATH];
    snprintf(head_path, sizeof(head_path), "%s/.gitlet/HEAD", path);

    FILE *head_file = fopen(head_path, "w");
    if (!head_file) {
        fprintf(stderr, "Error: Failed to create HEAD file\n");
        gitlet_commit_free(initial_commit);
        return -1;
    }

    fprintf(head_file, "%s\n", initial_commit->sha1);
    fclose(head_file);

    /* Create master branch */
    char master_path[MAX_PATH];
    snprintf(master_path, sizeof(master_path), "%s/.gitlet/refs/heads/master", path);

    FILE *master_file = fopen(master_path, "w");
    if (!master_file) {
        fprintf(stderr, "Error: Failed to create master branch\n");
        gitlet_commit_free(initial_commit);
        return -1;
    }

    fprintf(master_file, "%s\n", initial_commit->sha1);
    fclose(master_file);

    /* Create current branch file */
    char current_branch_path[MAX_PATH];
    snprintf(current_branch_path, sizeof(current_branch_path), "%s/.gitlet/CURRENT_BRANCH", path);

    FILE *current_branch_file = fopen(current_branch_path, "w");
    if (!current_branch_file) {
        fprintf(stderr, "Error: Failed to create CURRENT_BRANCH file\n");
        gitlet_commit_free(initial_commit);
        return -1;
    }

    fprintf(current_branch_file, "master\n");
    fclose(current_branch_file);

    gitlet_commit_free(initial_commit);

    printf("Initialized empty Gitlet repository in %s/.gitlet\n", path);
    return 0;
}

/* Load gitlet repository */
GitletRepo* gitlet_repo_load(const char *path) {
    if (!path || !gitlet_repo_exists(path)) {
        fprintf(stderr, "Error: Not in an initialized Gitlet directory.\n");
        return NULL;
    }

    GitletRepo *repo = malloc(sizeof(GitletRepo));
    if (!repo) {
        return NULL;
    }

    strncpy(repo->repo_path, path, MAX_PATH - 1);
    repo->repo_path[MAX_PATH - 1] = '\0';

    /* Load HEAD */
    char head_path[MAX_PATH];
    snprintf(head_path, sizeof(head_path), "%s/.gitlet/HEAD", path);

    size_t size;
    char *head_content = gitlet_read_file(head_path, &size);
    if (head_content) {
        /* Remove newline if present */
        char *newline = strchr(head_content, '\n');
        if (newline) {
            *newline = '\0';
        }
        strncpy(repo->head, head_content, SHA1_LENGTH - 1);
        repo->head[SHA1_LENGTH - 1] = '\0';
        free(head_content);
    } else {
        repo->head[0] = '\0';
    }

    /* Load branches */
    repo->branch_count = 0;
    repo->branch_capacity = 10;
    repo->branches = malloc(sizeof(Branch) * repo->branch_capacity);

    char refs_path[MAX_PATH];
    snprintf(refs_path, sizeof(refs_path), "%s/.gitlet/refs/heads", path);

    DIR *dir = opendir(refs_path);
    if (dir) {
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }

            if (repo->branch_count >= repo->branch_capacity) {
                repo->branch_capacity *= 2;
                repo->branches = realloc(repo->branches, sizeof(Branch) * repo->branch_capacity);
            }

            strncpy(repo->branches[repo->branch_count].name, entry->d_name, MAX_PATH - 1);
            repo->branches[repo->branch_count].name[MAX_PATH - 1] = '\0';

            /* Load branch commit SHA1 */
            char branch_path[MAX_PATH];
            snprintf(branch_path, sizeof(branch_path), "%s/%s", refs_path, entry->d_name);

            char *branch_content = gitlet_read_file(branch_path, &size);
            if (branch_content) {
                char *newline = strchr(branch_content, '\n');
                if (newline) {
                    *newline = '\0';
                }
                strncpy(repo->branches[repo->branch_count].commit_sha1, branch_content, SHA1_LENGTH - 1);
                repo->branches[repo->branch_count].commit_sha1[SHA1_LENGTH - 1] = '\0';
                free(branch_content);
            } else {
                repo->branches[repo->branch_count].commit_sha1[0] = '\0';
            }

            repo->branch_count++;
        }
        closedir(dir);
    }

    /* Initialize staging area */
    repo->staging.count = 0;
    repo->staging.capacity = 10;
    repo->staging.blobs = malloc(sizeof(Blob*) * repo->staging.capacity);

    /* Load staging area */
    char staging_path[MAX_PATH];
    snprintf(staging_path, sizeof(staging_path), "%s/.gitlet/staging", path);

    dir = opendir(staging_path);
    if (dir) {
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }

            if (repo->staging.count >= repo->staging.capacity) {
                repo->staging.capacity *= 2;
                repo->staging.blobs = realloc(repo->staging.blobs, sizeof(Blob*) * repo->staging.capacity);
            }

            /* Load staged blob */
            char staged_path[MAX_PATH];
            snprintf(staged_path, sizeof(staged_path), "%s/%s", staging_path, entry->d_name);

            char *staged_content = gitlet_read_file(staged_path, &size);
            if (staged_content) {
                Blob *blob = gitlet_blob_create(entry->d_name, staged_content, size);
                if (blob) {
                    repo->staging.blobs[repo->staging.count++] = blob;
                }
                free(staged_content);
            }
        }
        closedir(dir);
    }

    return repo;
}

/* Free repository memory */
void gitlet_repo_free(GitletRepo *repo) {
    if (repo) {
        if (repo->branches) {
            free(repo->branches);
        }
        if (repo->staging.blobs) {
            for (int i = 0; i < repo->staging.count; i++) {
                if (repo->staging.blobs[i]) {
                    gitlet_blob_free(repo->staging.blobs[i]);
                }
            }
            free(repo->staging.blobs);
        }
        free(repo);
    }
}

/* Get current branch name */
char* gitlet_get_current_branch(const GitletRepo *repo) {
    if (!repo) {
        return NULL;
    }

    char current_branch_path[MAX_PATH];
    snprintf(current_branch_path, sizeof(current_branch_path), "%s/.gitlet/CURRENT_BRANCH", repo->repo_path);

    size_t size;
    char *content = gitlet_read_file(current_branch_path, &size);
    if (!content) {
        return NULL;
    }

    /* Remove newline if present */
    char *newline = strchr(content, '\n');
    if (newline) {
        *newline = '\0';
    }

    return content;
}

/* Update HEAD */
int gitlet_update_head(const GitletRepo *repo, const char *commit_sha1) {
    if (!repo || !commit_sha1) {
        return -1;
    }

    char head_path[MAX_PATH];
    snprintf(head_path, sizeof(head_path), "%s/.gitlet/HEAD", repo->repo_path);

    FILE *file = fopen(head_path, "w");
    if (!file) {
        return -1;
    }

    fprintf(file, "%s\n", commit_sha1);
    fclose(file);

    return 0;
}

/* Update branch */
int gitlet_update_branch(const GitletRepo *repo, const char *branch_name, const char *commit_sha1) {
    if (!repo || !branch_name || !commit_sha1) {
        return -1;
    }

    char branch_path[MAX_PATH];
    snprintf(branch_path, sizeof(branch_path), "%s/.gitlet/refs/heads/%s", repo->repo_path, branch_name);

    FILE *file = fopen(branch_path, "w");
    if (!file) {
        return -1;
    }

    fprintf(file, "%s\n", commit_sha1);
    fclose(file);

    return 0;
}

/* Update current branch */
int gitlet_update_current_branch(const GitletRepo *repo, const char *branch_name) {
    if (!repo || !branch_name) {
        return -1;
    }

    char current_branch_path[MAX_PATH];
    snprintf(current_branch_path, sizeof(current_branch_path), "%s/.gitlet/CURRENT_BRANCH", repo->repo_path);

    FILE *file = fopen(current_branch_path, "w");
    if (!file) {
        return -1;
    }

    fprintf(file, "%s\n", branch_name);
    fclose(file);

    return 0;
}