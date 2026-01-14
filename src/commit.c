#include "../include/gitlet.h"

/* Generate SHA1 hash for a commit */
char* gitlet_commit_generate_sha1(const Commit *commit) {
    if (!commit) {
        return NULL;
    }

    /* Build commit content string */
    size_t content_size = 0;
    content_size += strlen(COMMIT_PREFIX) + 20;  /* prefix + size placeholder */
    content_size += strlen(commit->message) + 1;
    content_size += strlen(commit->parent) + 1;
    content_size += strlen(commit->second_parent) + 1;
    content_size += 20;  /* timestamp */

    /* Add blob information */
    for (int i = 0; i < commit->blob_count; i++) {
        if (commit->blobs[i]) {
            content_size += strlen(commit->blobs[i]->filename) + 1;
            content_size += SHA1_LENGTH + 1;
        }
    }

    char *content = malloc(content_size);
    if (!content) {
        return NULL;
    }

    size_t offset = 0;
    offset += sprintf(content + offset, "%s%zu\n", COMMIT_PREFIX, content_size - 20);
    offset += sprintf(content + offset, "%s\n", commit->message);
    offset += sprintf(content + offset, "%s\n", commit->parent);
    offset += sprintf(content + offset, "%s\n", commit->second_parent);
    offset += sprintf(content + offset, "%ld\n", commit->timestamp);

    /* Add blob information */
    for (int i = 0; i < commit->blob_count; i++) {
        if (commit->blobs[i]) {
            offset += sprintf(content + offset, "%s %s\n",
                             commit->blobs[i]->filename, commit->blobs[i]->sha1);
        }
    }

    char *sha1 = gitlet_sha1(content, offset);
    free(content);

    return sha1;
}

/* Create a new commit */
Commit* gitlet_commit_create(const char *message, const char *parent, const char *second_parent) {
    if (!message) {
        return NULL;
    }

    Commit *commit = malloc(sizeof(Commit));
    if (!commit) {
        return NULL;
    }

    strncpy(commit->message, message, MAX_MESSAGE - 1);
    commit->message[MAX_MESSAGE - 1] = '\0';

    if (parent) {
        strncpy(commit->parent, parent, SHA1_LENGTH - 1);
        commit->parent[SHA1_LENGTH - 1] = '\0';
    } else {
        commit->parent[0] = '\0';
    }

    if (second_parent) {
        strncpy(commit->second_parent, second_parent, SHA1_LENGTH - 1);
        commit->second_parent[SHA1_LENGTH - 1] = '\0';
    } else {
        commit->second_parent[0] = '\0';
    }

    commit->timestamp = time(NULL);
    commit->blobs = NULL;
    commit->blob_count = 0;

    /* Generate SHA1 */
    char *sha1 = gitlet_commit_generate_sha1(commit);
    if (sha1) {
        strncpy(commit->sha1, sha1, SHA1_LENGTH - 1);
        commit->sha1[SHA1_LENGTH - 1] = '\0';
        free(sha1);
    }

    return commit;
}

/* Free commit memory */
void gitlet_commit_free(Commit *commit) {
    if (commit) {
        if (commit->blobs) {
            free(commit->blobs);
        }
        free(commit);
    }
}

/* Save commit to repository */
int gitlet_commit_save(const GitletRepo *repo, const Commit *commit) {
    if (!repo || !commit) {
        return -1;
    }

    /* Create objects directory if it doesn't exist */
    char objects_path[MAX_PATH];
    snprintf(objects_path, sizeof(objects_path), "%s/.gitlet/objects", repo->repo_path);
    gitlet_mkdir_p(objects_path);

    /* Create subdirectory using first 2 characters of SHA1 */
    char subdir[MAX_PATH];
    snprintf(subdir, sizeof(subdir), "%s/%.2s", objects_path, commit->sha1);
    gitlet_mkdir_p(subdir);

    /* Save commit content */
    char commit_path[MAX_PATH];
    snprintf(commit_path, sizeof(commit_path), "%s/%s", subdir, commit->sha1 + 2);

    /* Build commit content */
    size_t content_size = 0;
    content_size += strlen(commit->message) + 1;
    content_size += strlen(commit->parent) + 1;
    content_size += strlen(commit->second_parent) + 1;
    content_size += 20;  /* timestamp */

    /* Add blob information */
    for (int i = 0; i < commit->blob_count; i++) {
        if (commit->blobs[i]) {
            content_size += strlen(commit->blobs[i]->filename) + 1;
            content_size += SHA1_LENGTH + 1;
        }
    }

    char *content = malloc(content_size + 100);
    if (!content) {
        return -1;
    }

    size_t offset = 0;
    offset += sprintf(content + offset, "%s\n", commit->message);
    offset += sprintf(content + offset, "%s\n", commit->parent);
    offset += sprintf(content + offset, "%s\n", commit->second_parent);
    offset += sprintf(content + offset, "%ld\n", commit->timestamp);

    /* Add blob information */
    for (int i = 0; i < commit->blob_count; i++) {
        if (commit->blobs[i]) {
            offset += sprintf(content + offset, "%s %s\n",
                             commit->blobs[i]->filename, commit->blobs[i]->sha1);
        }
    }

    /* Create commit content with header */
    char *commit_content = malloc(strlen(COMMIT_PREFIX) + 20 + offset);
    if (!commit_content) {
        free(content);
        return -1;
    }

    sprintf(commit_content, "%s%zu", COMMIT_PREFIX, offset);
    size_t header_len = strlen(commit_content) + 1;  /* Include null terminator */
    memcpy(commit_content + header_len, content, offset);

    int result = gitlet_write_file(commit_path, commit_content, header_len + offset);
    free(content);
    free(commit_content);

    return result;
}

/* Load commit from repository */
Commit* gitlet_commit_load(const GitletRepo *repo, const char *sha1) {
    if (!repo || !sha1) {
        return NULL;
    }

    char commit_path[MAX_PATH];
    snprintf(commit_path, sizeof(commit_path), "%s/.gitlet/objects/%.2s/%s",
             repo->repo_path, sha1, sha1 + 2);

    size_t size;
    char *content = gitlet_read_file(commit_path, &size);
    if (!content) {
        return NULL;
    }

    /* Parse header - find first null character which separates header from content */
    char *header_end = strchr(content, '\0');
    if (!header_end) {
        free(content);
        return NULL;
    }

    size_t header_len = header_end - content + 1;  /* +1 to skip the null terminator */
    char *data = content + header_len;

    Commit *commit = malloc(sizeof(Commit));
    if (!commit) {
        free(content);
        return NULL;
    }

    /* Parse commit data manually to handle empty lines correctly */
    char *data_start = data;
    
    /* Parse message */
    char *newline = strchr(data_start, '\n');
    if (newline) {
        *newline = '\0';
        strncpy(commit->message, data_start, MAX_MESSAGE - 1);
        commit->message[MAX_MESSAGE - 1] = '\0';
        data_start = newline + 1;
    } else {
        commit->message[0] = '\0';
    }
    
    /* Parse parent */
    newline = strchr(data_start, '\n');
    if (newline) {
        *newline = '\0';
        if (strlen(data_start) > 0) {
            strncpy(commit->parent, data_start, SHA1_LENGTH - 1);
            commit->parent[SHA1_LENGTH - 1] = '\0';
        } else {
            commit->parent[0] = '\0';
        }
        data_start = newline + 1;
    } else {
        commit->parent[0] = '\0';
    }
    
    /* Parse second parent */
    newline = strchr(data_start, '\n');
    if (newline) {
        *newline = '\0';
        if (strlen(data_start) > 0) {
            strncpy(commit->second_parent, data_start, SHA1_LENGTH - 1);
            commit->second_parent[SHA1_LENGTH - 1] = '\0';
        } else {
            commit->second_parent[0] = '\0';
        }
        data_start = newline + 1;
    } else {
        commit->second_parent[0] = '\0';
    }
    
    /* Parse timestamp */
    newline = strchr(data_start, '\n');
    if (newline) {
        *newline = '\0';
        commit->timestamp = atol(data_start);
        data_start = newline + 1;
    } else {
        commit->timestamp = time(NULL);
    }

    /* Count blobs */
    int blob_count = 0;
    char *temp_ptr = data_start;
    while (temp_ptr && *temp_ptr != '\0') {
        char *next_newline = strchr(temp_ptr, '\n');
        if (next_newline) {
            blob_count++;
            temp_ptr = next_newline + 1;
        } else {
            break;
        }
    }

    /* Parse blobs */
    commit->blobs = malloc(sizeof(Blob*) * blob_count);
    commit->blob_count = 0;

    for (int i = 0; i < blob_count; i++) {
        char *next_newline = strchr(data_start, '\n');
        if (next_newline) {
            *next_newline = '\0';
            char *space = strchr(data_start, ' ');
            if (space) {
                *space = '\0';
                Blob *blob = malloc(sizeof(Blob));
                strncpy(blob->filename, data_start, MAX_PATH - 1);
                blob->filename[MAX_PATH - 1] = '\0';
                strncpy(blob->sha1, space + 1, SHA1_LENGTH - 1);
                blob->sha1[SHA1_LENGTH - 1] = '\0';
                blob->content = NULL;
                blob->size = 0;
                commit->blobs[commit->blob_count++] = blob;
            }
            data_start = next_newline + 1;
        }
    }

    strncpy(commit->sha1, sha1, SHA1_LENGTH - 1);
    commit->sha1[SHA1_LENGTH - 1] = '\0';

    free(content);
    return commit;
}