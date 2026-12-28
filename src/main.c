#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "directory.h"
#include "git.h"
#include "table.h"

typedef struct {
    Repo *items;
    size_t count;
    size_t capacity;
} RepoList;

static void print_help(void) {
    printf("Usage of git-manager [action] <...options>\n");
    printf("\tactions:\n");
    printf("\t\thelp    : show current message\n");
    printf("\t\tversion : show version of the program\n");
    printf("\t\tlookup  : search for repos on specified\n");
    printf("\t\t\t<path> : route the the repos\n");
}

static void print_version(void) {
    printf("git-manager 0.1.0\n");
}

static int repo_list_add(RepoList *list, Repo repo) {
    if (list->count == list->capacity) {
        size_t capacity = list->capacity == 0 ? 8 : list->capacity * 2;
        Repo *items = realloc(list->items, capacity * sizeof *items);
        if (items == NULL) {
            return -1;
        }
        list->items = items;
        list->capacity = capacity;
    }
    list->items[list->count++] = repo;
    return 0;
}

static void repo_list_free(RepoList *list) {
    for (size_t i = 0; i < list->count; i++) {
        free(list->items[i].path);
    }
    free(list->items);
}

static int compare_by_bytes_desc(const void *a, const void *b) {
    const Repo *left = a;
    const Repo *right = b;
    if (left->bytes == right->bytes) {
        return 0;
    }
    return left->bytes < right->bytes ? 1 : -1;
}

// Collects every repo at or below path into repos. Does not look inside a repo once found.
// Returns 0 on success, 1 if any folder could not be checked.
static int iterate_over_repos(const char *path, RepoList *repos) {
    GitStatus status = git_status(path);
    if (status == GIT_STATUS_ERROR) {
        fprintf(stderr, "unable to check %s\n", path);
        return 1;
    }

    if (status == GIT_STATUS_REPO) {
        DirStats stats = {0, 0};
        char *repo_path = strdup(path);
        if (repo_path == NULL || directory_stats(path, &stats) != 0) {
            free(repo_path);
            fprintf(stderr, "unable to measure %s\n", path);
            return 1;
        }
        Repo repo = {repo_path, "GIT_REPO", stats.bytes, stats.files};
        if (repo_list_add(repos, repo) != 0) {
            free(repo_path);
            return 1;
        }
        return 0;
    }

    StringList folders;
    if (directory_get_folders(path, &folders) != 0) {
        fprintf(stderr, "unable to read %s\n", path);
        return 1;
    }

    int result = 0;
    for (size_t i = 0; i < folders.count; i++) {
        if (iterate_over_repos(folders.items[i], repos) != 0) {
            result = 1;
        }
    }

    string_list_free(&folders);
    return result;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("missing arguments\n");
        print_help();
        return 1;
    }

    const char *action = argv[1];

    if (strcmp(action, "help") == 0) {
        if (argc != 2) {
            printf("too many arguments for command %s\n", action);
            return 1;
        }
        print_help();
    } else if (strcmp(action, "version") == 0) {
        if (argc != 2) {
            printf("too many arguments for command %s\n", action);
            return 1;
        }
        print_version();
    } else if (strcmp(action, "lookup") == 0) {
        if (argc != 3) {
            printf("lookup needs exactly one <path> argument\n");
            return 1;
        }

        RepoList repos = {NULL, 0, 0};
        int result = iterate_over_repos(argv[2], &repos);
        if (repos.count > 1) {
            qsort(repos.items, repos.count, sizeof *repos.items, compare_by_bytes_desc);
        }
        table_print(repos.items, repos.count);
        repo_list_free(&repos);
        return result;
    } else {
        printf("invalid action \"%s\"\n", action);
        print_help();
        return 1;
    }

    return 0;
}
