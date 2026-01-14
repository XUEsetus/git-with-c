#include "../include/gitlet.h"

/* Create a blob from file content */
Blob* gitlet_blob_create(const char *filename, const char *content, size_t size) {
    if (!filename || !content) {
        return NULL;
    }

    Blob *blob = malloc(sizeof(Blob));
    if (!blob) {
        return NULL;
    }

    blob->content = malloc(size);
    if (!blob->content) {
        free(blob);
        return NULL;
    }

    memcpy(blob->content, content, size);
    blob->size = size;
    strncpy(blob->filename, filename, MAX_PATH - 1);
    blob->filename[MAX_PATH - 1] = '\0';

    /* Generate SHA1 hash for the blob */
    char *header = malloc(strlen(BLOB_PREFIX) + 20 + size);
    if (!header) {
        free(blob->content);
        free(blob);
        return NULL;
    }

    sprintf(header, "%s%zu", BLOB_PREFIX, size);
    size_t header_len = strlen(header);
    memcpy(header + header_len, content, size);

    char *sha1 = gitlet_sha1(header, header_len + size);
    if (sha1) {
        strncpy(blob->sha1, sha1, SHA1_LENGTH - 1);
        blob->sha1[SHA1_LENGTH - 1] = '\0';
        free(sha1);
    }

    free(header);
    return blob;
}

/* Free blob memory */
void gitlet_blob_free(Blob *blob) {
    if (blob) {
        if (blob->content) {
            free(blob->content);
        }
        free(blob);
    }
}

/* Save blob to repository */
int gitlet_blob_save(const GitletRepo *repo, const Blob *blob) {
    if (!repo || !blob) {
        return -1;
    }

    /* Create objects directory if it doesn't exist */
    char objects_path[MAX_PATH];
    snprintf(objects_path, sizeof(objects_path), "%s/.gitlet/objects", repo->repo_path);
    gitlet_mkdir_p(objects_path);

    /* Create subdirectory using first 2 characters of SHA1 */
    char subdir[MAX_PATH];
    snprintf(subdir, sizeof(subdir), "%s/%.2s", objects_path, blob->sha1);
    gitlet_mkdir_p(subdir);

    /* Save blob content */
    char blob_path[MAX_PATH];
    snprintf(blob_path, sizeof(blob_path), "%s/%s", subdir, blob->sha1 + 2);

    /* Create blob content with header */
    char *blob_content = malloc(strlen(BLOB_PREFIX) + 20 + blob->size);
    if (!blob_content) {
        return -1;
    }

    sprintf(blob_content, "%s%zu", BLOB_PREFIX, blob->size);
    size_t header_len = strlen(blob_content);
    memcpy(blob_content + header_len, blob->content, blob->size);

    int result = gitlet_write_file(blob_path, blob_content, header_len + blob->size);
    free(blob_content);

    return result;
}

/* Load blob from repository */
Blob* gitlet_blob_load(const GitletRepo *repo, const char *sha1) {
    if (!repo || !sha1) {
        return NULL;
    }

    char blob_path[MAX_PATH];
    snprintf(blob_path, sizeof(blob_path), "%s/.gitlet/objects/%.2s/%s",
             repo->repo_path, sha1, sha1 + 2);

    size_t size;
    char *content = gitlet_read_file(blob_path, &size);
    if (!content) {
        return NULL;
    }

    /* Parse header */
    char *header_end = strchr(content, '\0');
    if (!header_end) {
        free(content);
        return NULL;
    }

    size_t header_len = strlen(content);
    size_t content_size = size - header_len;

    Blob *blob = malloc(sizeof(Blob));
    if (!blob) {
        free(content);
        return NULL;
    }

    blob->content = malloc(content_size);
    if (!blob->content) {
        free(content);
        free(blob);
        return NULL;
    }

    memcpy(blob->content, content + header_len, content_size);
    blob->size = content_size;
    strncpy(blob->sha1, sha1, SHA1_LENGTH - 1);
    blob->sha1[SHA1_LENGTH - 1] = '\0';
    blob->filename[0] = '\0';  /* Filename not stored in blob object */

    free(content);
    return blob;
}