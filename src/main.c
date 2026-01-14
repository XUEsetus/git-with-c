#include "gitlet.h"
#include <getopt.h>

void print_usage(const char *program_name) {
    printf("Usage: %s <command> [arguments]\n\n", program_name);
    printf("Commands:\n");
    printf("  init                    Initialize a new Gitlet repository\n");
    printf("  add <file>              Add a file to the staging area\n");
    printf("  commit <message>        Commit staged changes\n");
    printf("  rm <file>               Remove a file from the staging area\n");
    printf("  log                     Show commit log\n");
    printf("  global-log              Show all commits\n");
    printf("  find <message>          Find commits with message\n");
    printf("  status                  Show repository status\n");
    printf("  checkout -- <file>      Checkout file from HEAD commit\n");
    printf("  checkout <commit> -- <file>  Checkout file from specific commit\n");
    printf("  checkout <branch>       Switch to branch\n");
    printf("  branch <name>           Create a new branch\n");
    printf("  rm-branch <name>        Remove a branch\n");
    printf("  reset <commit>          Reset to a specific commit\n");
    printf("  merge <branch>          Merge a branch into current branch\n");
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    const char *command = argv[1];

    /* Handle init command separately (doesn't require repo to exist) */
    if (strcmp(command, "init") == 0) {
        char cwd[MAX_PATH];
#ifdef _WIN32
        _getcwd(cwd, sizeof(cwd));
#else
        getcwd(cwd, sizeof(cwd));
#endif
        return gitlet_init(cwd);
    }

    /* Load repository */
    char cwd[MAX_PATH];
#ifdef _WIN32
    _getcwd(cwd, sizeof(cwd));
#else
    getcwd(cwd, sizeof(cwd));
#endif

    if (!gitlet_repo_exists(cwd)) {
        fprintf(stderr, "Error: Not in an initialized Gitlet directory.\n");
        return 1;
    }

    GitletRepo *repo = gitlet_repo_load(cwd);
    if (!repo) {
        fprintf(stderr, "Error: Failed to load repository\n");
        return 1;
    }

    int result = 0;

    /* Handle commands */
    if (strcmp(command, "add") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: Please specify a file to add.\n");
            result = 1;
        } else {
            for (int i = 2; i < argc; i++) {
                if (gitlet_add(repo, argv[i]) != 0) {
                    result = 1;
                }
            }
        }
    } else if (strcmp(command, "commit") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: Please enter a commit message.\n");
            result = 1;
        } else {
            /* Combine all arguments after "commit" as the message */
            char message[MAX_MESSAGE] = "";
            for (int i = 2; i < argc; i++) {
                if (i > 2) {
                    strcat(message, " ");
                }
                strcat(message, argv[i]);
            }
            result = gitlet_commit(repo, message);
        }
    } else if (strcmp(command, "rm") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: Please specify a file to remove.\n");
            result = 1;
        } else {
            result = gitlet_remove(repo, argv[2]);
        }
    } else if (strcmp(command, "log") == 0) {
        gitlet_log(repo);
    } else if (strcmp(command, "global-log") == 0) {
        gitlet_global_log(repo);
    } else if (strcmp(command, "status") == 0) {
        gitlet_status(repo);
    } else if (strcmp(command, "checkout") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: Please specify what to checkout.\n");
            result = 1;
        } else if (strcmp(argv[2], "--") == 0) {
            /* Checkout file from HEAD */
            if (argc < 4) {
                fprintf(stderr, "Error: Please specify a file.\n");
                result = 1;
            } else {
                result = gitlet_checkout_file(repo, repo->head, argv[3]);
            }
        } else if (argc >= 4 && strcmp(argv[3], "--") == 0) {
            /* Checkout file from specific commit */
            if (argc < 5) {
                fprintf(stderr, "Error: Please specify a file.\n");
                result = 1;
            } else {
                result = gitlet_checkout_file(repo, argv[2], argv[4]);
            }
        } else {
            /* Checkout branch */
            result = gitlet_checkout_branch(repo, argv[2]);
        }
    } else if (strcmp(command, "branch") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: Please specify a branch name.\n");
            result = 1;
        } else {
            result = gitlet_branch(repo, argv[2]);
        }
    } else if (strcmp(command, "rm-branch") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: Please specify a branch name.\n");
            result = 1;
        } else {
            result = gitlet_rm_branch(repo, argv[2]);
        }
    } else if (strcmp(command, "reset") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: Please specify a commit id.\n");
            result = 1;
        } else {
            result = gitlet_reset(repo, argv[2]);
        }
    } else if (strcmp(command, "merge") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: Please specify a branch name.\n");
            result = 1;
        } else {
            result = gitlet_merge(repo, argv[2]);
        }
    } else {
        fprintf(stderr, "Error: Unknown command '%s'\n", command);
        print_usage(argv[0]);
        result = 1;
    }

    gitlet_repo_free(repo);
    return result;
}