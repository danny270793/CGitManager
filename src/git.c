// git.c: asks git about a folder and interprets the answer.

#include "git.h"

#include <string.h>    // strstr, strchr, strncmp
#include <sys/stat.h>  // stat, S_ISDIR

#include "terminal.h"

// A change line looks like "XY file": two status letters and a space.
// Anything else (for example a warning from git) is not a change.
static int is_change_line(const char *line, size_t length) {
    const char *codes = " MTADRCU?!";
    // strchr looks for one char inside a string; NULL means it is not there.
    return length > 3 && line[2] == ' ' && strchr(codes, line[0]) != NULL &&
           strchr(codes, line[1]) != NULL;
}

GitStatus git_parse_status(const char *output) {
    int pending_commit = 0;  // C uses 0 for false and 1 for true
    int pending_push = 0;

    // "line" points to the start of each line in turn.
    const char *line = output;
    while (*line != '\0') {
        // strcspn counts the chars before the next '\n' (or the end).
        size_t length = strcspn(line, "\n");

        if (strncmp(line, "## ", 3) == 0) {
            // Branch line, for example: ## main...origin/main [ahead 1]
            const char *ahead = strstr(line, "[ahead ");
            // Only count it if it was found on this line.
            pending_push = ahead != NULL && ahead < line + length;
        } else if (is_change_line(line, length)) {
            // Untracked files win over everything else.
            if (strncmp(line, "??", 2) == 0) {
                return GIT_STATUS_PENDING_ADD;
            }
            pending_commit = 1;
        }

        line += length;
        if (*line == '\n') {
            line++;  // skip the new line char
        }
    }

    if (pending_commit) {
        return GIT_STATUS_PENDING_COMMIT;
    }
    if (pending_push) {
        return GIT_STATUS_PENDING_PUSH;
    }
    return GIT_STATUS_NOTHING_TO_COMMIT;
}

const char *git_status_name(GitStatus status) {
    switch (status) {
        case GIT_STATUS_ERROR:
            return "UNKNOW_STATE";
        case GIT_STATUS_NOT_REPO:
            return "NO_GIT_REPO";
        case GIT_STATUS_PENDING_ADD:
            return "PENDING_ADD";
        case GIT_STATUS_PENDING_COMMIT:
            return "PENDING_COMMIT";
        case GIT_STATUS_PENDING_PUSH:
            return "PENDING_PUSH";
        case GIT_STATUS_NOTHING_TO_COMMIT:
            return "NOTHING_TO_COMMIT";
    }
    return "UNKNOW_STATE";
}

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
    // It is the same as typing: git -C <path> status --porcelain --branch
    // "(char *)path" is a cast: it treats the const string as a normal one,
    // because execvp expects that type. It does not change the text.
    char *const argv[] = {"git", "-C", (char *)path, "status", "--porcelain", "--branch", NULL};

    CommandResult result;  // terminal_run fills this in
    if (terminal_run(argv, &result) != 0) {
        return GIT_STATUS_ERROR;
    }

    // Assume an error until we know better.
    GitStatus status = GIT_STATUS_ERROR;
    if (result.exit_code == 0) {
        status = git_parse_status(result.output);
    } else if (strstr(result.output, "not a git repository") != NULL) {
        // strstr searches for a text inside another; NULL means it was not found.
        status = GIT_STATUS_NOT_REPO;
    }

    terminal_free(&result);  // release the output text
    return status;
}
