/*
 * main.c: reads the command line arguments and runs the requested action.
 *
 * C BASICS USED IN ALL THE FILES
 *
 *   Types       int (whole number), char (one byte / one letter), void (nothing),
 *               size_t (a size or a count, never negative).
 *
 *   Pointers    "char *p" means p holds the ADDRESS of a char, not the char itself.
 *               &x     gives the address of x.
 *               *p     gives the value stored at the address p.
 *               NULL   is the address that means "points to nothing".
 *
 *   Strings     C has no string type. A string is a row of chars in memory that ends
 *               with the special char '\0'. A "char *" points to the first one.
 *
 *   Arrays      "int a[3]" is three ints side by side. a[0] is the first one.
 *
 *   Structs     a group of variables with one name. Use s.field on a struct,
 *               and p->field on a pointer to a struct (same as (*p).field).
 *
 *   Memory      nothing is freed for you. malloc/realloc ask for memory,
 *               and free gives it back.
 *
 *   Errors      there are no exceptions. Functions return a special value
 *               (often -1 or NULL) and the caller has to check it.
 */

// <...> includes headers that come with the C library.
#include <stdio.h>   // printf, fprintf
#include <stdlib.h>  // realloc, free, qsort
#include <string.h>  // strcmp, strdup

// "..." includes headers written in this project.
#include "directory.h"
#include "git.h"
#include "table.h"

// VERSION comes from the Makefile (-DVERSION=...). This is only a fallback
// for when the file is compiled by hand.
#ifndef VERSION
#define VERSION "dev"
#endif

// "struct { ... }" groups variables. "typedef" gives that group a name, so we can
// write "RepoList" as a type, like a class with only fields and no methods.
// This is a list that can grow, like Vec<Repo> in Rust.
typedef struct {
    Repo *items;      // address of the first Repo in the list
    size_t count;     // how many Repos are stored now
    size_t capacity;  // how many Repos fit before we need more memory
} RepoList;

// "static" on a function means: only this file can use it.
// "void" as return type: returns nothing. "(void)" as parameters: takes nothing.
static void print_help(void) {
    // \n is a new line and \t is a tab.
    printf("Usage of git-manager [action] <...options>\n");
    printf("\tactions:\n");
    printf("\t\thelp    : show current message\n");
    printf("\t\tversion : show version of the program\n");
    printf("\t\tlookup  : search for repos on specified\n");
    printf("\t\t\t<path> : route to the repos\n");
    printf("Run git-manager <action> --help for the usage of one action.\n");
}

static void print_version(void) {
    // C joins strings written next to each other.
    printf("git-manager " VERSION "\n");
}

// Prints the usage of one command. Returns 1 if there is no such command.
static int print_command_help(const char *action) {
    if (strcmp(action, "help") == 0) {
        printf("Usage: git-manager help\n");
        printf("\tshows the list of commands\n");
    } else if (strcmp(action, "version") == 0) {
        printf("Usage: git-manager version\n");
        printf("\tshows the version of the program\n");
    } else if (strcmp(action, "lookup") == 0) {
        printf("Usage: git-manager lookup <path>\n");
        printf("\tfinds the git repos at or below <path> and prints them as a table\n");
    } else {
        return 1;
    }
    return 0;
}

// Adds repo at the end of the list. Returns 0 on success, -1 if there is no memory.
// "RepoList *list" receives the address of the list, so changes are seen by the caller.
// Without the *, the function would only change its own copy.
static int repo_list_add(RepoList *list, Repo repo) {
    // Is the list full?
    if (list->count == list->capacity) {
        // "condition ? a : b" means: if condition then a, otherwise b.
        // Start with room for 8, then double each time.
        size_t capacity = list->capacity == 0 ? 8 : list->capacity * 2;

        // realloc makes a block of memory bigger (it may move it) and returns its new address.
        // "sizeof *items" is the number of bytes of one Repo.
        Repo *items = realloc(list->items, capacity * sizeof *items);
        if (items == NULL) {
            return -1;  // no memory; the old list is still valid
        }
        list->items = items;
        list->capacity = capacity;
    }
    // "count++" uses the current value as the position, then adds 1 to count.
    list->items[list->count++] = repo;
    return 0;
}

// Releases all the memory the list owns.
static void repo_list_free(RepoList *list) {
    // for (start; keep going while this is true; do this after each turn)
    for (size_t i = 0; i < list->count; i++) {
        free(list->items[i].path);  // each path was copied with strdup
    }
    free(list->items);  // then the array itself
}

// Tells qsort how to order two repos: bigger first.
// qsort can sort anything, so it passes "const void *": the address of "some type".
// Return value: 0 = equal, positive = a goes after b, negative = a goes before b.
static int compare_by_bytes_desc(const void *a, const void *b) {
    // We know these addresses really point to Repos.
    // "const" means we promise not to change them.
    const Repo *left = a;
    const Repo *right = b;
    if (left->bytes == right->bytes) {
        return 0;
    }
    return left->bytes < right->bytes ? 1 : -1;
}

// Collects every repo at or below path into repos. Does not look inside a repo once found.
// Returns 0 on success, 1 if any folder could not be checked.
// This function calls itself for each subfolder (recursion).
static int iterate_over_repos(const char *path, RepoList *repos) {
    GitStatus status = git_status(path);
    if (status == GIT_STATUS_ERROR) {
        // stderr is the output for error messages. %s is replaced by the string "path".
        fprintf(stderr, "unable to check %s\n", path);
        return 1;
    }

    if (status != GIT_STATUS_NOT_REPO) {
        // {0, 0} sets the two fields of the struct: bytes = 0, files = 0.
        DirStats stats = {0, 0};

        // strdup makes our own copy of the string, because the original is freed later.
        char *repo_path = strdup(path);

        // "||" means OR. "&stats" passes the address so the function can fill it in.
        if (repo_path == NULL || directory_stats(path, &stats) != 0) {
            free(repo_path);  // free(NULL) is allowed and does nothing
            fprintf(stderr, "unable to measure %s\n", path);
            return 1;
        }

        // Values go into the fields in the order they are declared in table.h.
        Repo repo = {repo_path, git_status_name(status), stats.bytes, stats.files};
        if (repo_list_add(repos, repo) != 0) {
            free(repo_path);
            return 1;
        }
        return 0;
    }

    // Not a repo: look in its subfolders.
    StringList folders;  // declared empty; directory_get_folders fills it
    if (directory_get_folders(path, &folders) != 0) {
        fprintf(stderr, "unable to read %s\n", path);
        return 1;
    }

    int result = 0;
    for (size_t i = 0; i < folders.count; i++) {
        // Keep going after a failure, but remember that something failed.
        if (iterate_over_repos(folders.items[i], repos) != 0) {
            result = 1;
        }
    }

    string_list_free(&folders);
    return result;
}

// The program starts here.
//   argc = how many words were typed, including the program name
//   argv = the words. For "gitmanager lookup /tmp":
//          argv[0] = "gitmanager", argv[1] = "lookup", argv[2] = "/tmp"
// The number returned is the exit code: 0 = success, anything else = error.
int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("missing arguments\n");
        print_help();
        return 1;
    }

    const char *action = argv[1];

    // "git-manager lookup --help" shows the usage of lookup instead of running it.
    if (argc == 3 && strcmp(argv[2], "--help") == 0 && print_command_help(action) == 0) {
        return 0;
    }

    // Strings cannot be compared with ==, that would compare their addresses.
    // strcmp returns 0 when the two strings have the same text.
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

        // An empty list: items = NULL (no memory yet), count = 0, capacity = 0.
        RepoList repos = {NULL, 0, 0};
        int result = iterate_over_repos(argv[2], &repos);

        if (repos.count > 1) {
            // qsort(array, number of items, bytes per item, comparison function)
            qsort(repos.items, repos.count, sizeof *repos.items, compare_by_bytes_desc);
        }
        table_print(repos.items, repos.count);
        repo_list_free(&repos);
        return result;
    } else {
        // \" prints a double quote inside a string.
        printf("invalid action \"%s\"\n", action);
        print_help();
        return 1;
    }

    return 0;
}
