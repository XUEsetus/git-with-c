#ifndef GITLET_H
#define GITLET_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>

#define MAX_PATH 4096
#define MAX_MESSAGE 256
#define SHA1_LENGTH 41
#define BLOB_PREFIX "blob "
#define COMMIT_PREFIX "commit "

/* Blob structure for file contents */
typedef struct {
    char sha1[SHA1_LENGTH];
    char filename[MAX_PATH];
    char *content;
    size_t size;
} Blob;

/* Commit structure */
typedef struct {
    char sha1[SHA1_LENGTH];
    char message[MAX_MESSAGE];
    time_t timestamp;
    char parent[SHA1_LENGTH];
    char second_parent[SHA1_LENGTH];  /* For merge commits */
    Blob **blobs;  /* Array of pointers to blobs */
    int blob_count;
} Commit;

/* Branch structure */
typedef struct {
    char name[MAX_PATH];
    char commit_sha1[SHA1_LENGTH];
} Branch;

/* Staging area structure */
typedef struct {
    Blob **blobs;
    int count;
    int capacity;
} StagingArea;

/* Gitlet repository structure */
typedef struct {
    char repo_path[MAX_PATH];
    char head[SHA1_LENGTH];  /* Current commit SHA1 */
    Branch *branches;
    int branch_count;
    int branch_capacity;
    StagingArea staging;
} GitletRepo;

/* Function declarations */

/* Repository initialization and management */
int gitlet_init(const char *path);
/* Repository management functions */
int gitlet_repo_exists(const char *repo_path);
GitletRepo* gitlet_repo_load(const char *repo_path);
void gitlet_repo_free(GitletRepo *repo);
int gitlet_update_head(const GitletRepo *repo, const char *commit_id);
int gitlet_update_branch(const GitletRepo *repo, const char *branch_name, const char *commit_id);
int gitlet_update_current_branch(const GitletRepo *repo, const char *commit_id);

/* Blob operations */
char* gitlet_sha1(const char *data, size_t length);
Blob* gitlet_blob_create(const char *filename, const char *content, size_t size);
void gitlet_blob_free(Blob *blob);
int gitlet_blob_save(const GitletRepo *repo, const Blob *blob);
Blob* gitlet_blob_load(const GitletRepo *repo, const char *sha1);

/* Commit operations */
Commit* gitlet_commit_create(const char *message, const char *parent, const char *second_parent);
void gitlet_commit_free(Commit *commit);
int gitlet_commit_save(const GitletRepo *repo, const Commit *commit);
Commit* gitlet_commit_load(const GitletRepo *repo, const char *sha1);
char* gitlet_commit_generate_sha1(const Commit *commit);
int gitlet_commit_get_files(const Commit *commit, char **files_out, int *count_out);

/* Staging area operations */
int gitlet_add(const GitletRepo *repo, const char *filename);
int gitlet_remove(const GitletRepo *repo, const char *filename);
int gitlet_commit(const GitletRepo *repo, const char *message);

/* Log and history */
void gitlet_log(const GitletRepo *repo);
void gitlet_global_log(const GitletRepo *repo);

/* Status */
void gitlet_status(const GitletRepo *repo);

/* Checkout operations */
int gitlet_checkout_file(const GitletRepo *repo, const char *commit_id, const char *filename);
int gitlet_checkout_branch(const GitletRepo *repo, const char *branch_name);

/* Branch operations */
int gitlet_branch(const GitletRepo *repo, const char *branch_name);
int gitlet_rm_branch(const GitletRepo *repo, const char *branch_name);
char* gitlet_get_current_branch(const GitletRepo *repo);

/* Reset and merge */
int gitlet_reset(const GitletRepo *repo, const char *commit_id);
int gitlet_merge(const GitletRepo *repo, const char *branch_name);

/* Utility functions */
char* gitlet_read_file(const char *path, size_t *size);
int gitlet_write_file(const char *path, const char *content, size_t size);
int gitlet_file_exists(const char *path);
int gitlet_is_directory(const char *path);
void gitlet_format_time(char *buffer, size_t size, time_t timestamp);
int gitlet_mkdir_p(const char *path);
int gitlet_copy_file(const char *src, const char *dst);
int gitlet_remove_recursive(const char *path);

#endif /* GITLET_H */