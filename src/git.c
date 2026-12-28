// git.c: asks git about a folder and interprets the answer.

#include "git.h"

#include <string.h>    // strstr
#include <sys/stat.h>  // stat, S_ISDIR

#include "terminal.h"

GitStatus git_status(const char *path) {
    // "struct stat" is a struct from the system that describes a file or folder
    // (type, size, dates...). "info" is an empty one that stat() will fill in.
    struct stat info;

    // stat(path, &info) writes the details of "path" into info.
    // It returns 0 on success, and not 0 if the path does not exist.
    // S_ISDIR checks in info.st_mode whether it is a folder.
    // "!" means NOT and "||" means OR, so this reads:
    // "if the path cannot be read, or it is not a folder".
    // If the first part is true, C does not even run the second.
    if (stat(path, &info) != 0 || !S_ISDIR(info.st_mode)) {
        return GIT_STATUS_ERROR;
    }

    // The command as a list of words, ending with NULL to mark the end.
    // It is the same as typing: git -C <path> status --porcelain
    // "(char *)path" is a cast: it treats the const string as a normal one,
    // because execvp expects that type. It does not change the text.
    char *const argv[] = {"git", "-C", (char *)path, "status", "--porcelain", NULL};

    CommandResult result;  // terminal_run fills this in
    if (terminal_run(argv, &result) != 0) {
        return GIT_STATUS_ERROR;
    }

    // Assume an error until we know better.
    GitStatus status = GIT_STATUS_ERROR;
    if (result.exit_code == 0) {
        status = GIT_STATUS_REPO;
    } else if (strstr(result.output, "not a git repository") != NULL) {
        // strstr searches for a text inside another; NULL means it was not found.
        status = GIT_STATUS_NOT_REPO;
    }

    terminal_free(&result);  // release the output text
    return status;
}
