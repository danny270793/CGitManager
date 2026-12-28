#include "git.h"

#include <string.h>
#include <sys/stat.h>

#include "terminal.h"

GitStatus git_status(const char *path) {
    struct stat info;
    if (stat(path, &info) != 0 || !S_ISDIR(info.st_mode)) {
        return GIT_STATUS_ERROR;
    }

    // execvp takes non-const strings but does not modify them.
    char *const argv[] = {"git", "-C", (char *)path, "status", "--porcelain", NULL};
    CommandResult result;
    if (terminal_run(argv, &result) != 0) {
        return GIT_STATUS_ERROR;
    }

    GitStatus status = GIT_STATUS_ERROR;
    if (result.exit_code == 0) {
        status = GIT_STATUS_REPO;
    } else if (strstr(result.output, "not a git repository") != NULL) {
        status = GIT_STATUS_NOT_REPO;
    }

    terminal_free(&result);
    return status;
}
