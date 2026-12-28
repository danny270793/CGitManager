#include "git.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

GitStatus git_status(const char *path) {
    struct stat info;
    if (stat(path, &info) != 0 || !S_ISDIR(info.st_mode)) {
        return GIT_STATUS_ERROR;
    }

    pid_t pid = fork();
    if (pid < 0) {
        return GIT_STATUS_ERROR;
    }

    if (pid == 0) {
        // Child: only the exit code matters, so discard git's output.
        int null_fd = open("/dev/null", O_WRONLY);
        if (null_fd >= 0) {
            dup2(null_fd, STDOUT_FILENO);
            dup2(null_fd, STDERR_FILENO);
        }
        // No shell is involved, so odd characters in path cannot run commands.
        execlp("git", "git", "-C", path, "rev-parse", "--is-inside-work-tree", (char *)NULL);
        _exit(127);
    }

    int wait_status;
    if (waitpid(pid, &wait_status, 0) < 0 || !WIFEXITED(wait_status)) {
        return GIT_STATUS_ERROR;
    }

    switch (WEXITSTATUS(wait_status)) {
        case 0:
            return GIT_STATUS_REPO;
        case 128:
            return GIT_STATUS_NOT_REPO;
        default:
            return GIT_STATUS_ERROR;
    }
}
