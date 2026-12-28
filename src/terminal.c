#include "terminal.h"

#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

// Reads everything from fd into a growing buffer. Returns NULL on failure.
static char *read_all(int fd) {
    size_t capacity = 256;
    size_t length = 0;
    char *buffer = malloc(capacity);

    while (buffer != NULL) {
        // Keep one byte free for the final '\0'.
        ssize_t count = read(fd, buffer + length, capacity - length - 1);
        if (count == 0) {
            buffer[length] = '\0';
            return buffer;
        }
        if (count < 0) {
            break;
        }

        length += (size_t)count;
        if (length == capacity - 1) {
            capacity *= 2;
            char *bigger = realloc(buffer, capacity);
            if (bigger == NULL) {
                break;
            }
            buffer = bigger;
        }
    }

    free(buffer);
    return NULL;
}

int terminal_run(char *const argv[], CommandResult *result) {
    // pipe_fd[0] is the reading end, pipe_fd[1] is the writing end.
    int pipe_fd[2];
    if (pipe(pipe_fd) != 0) {
        return -1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        return -1;
    }

    if (pid == 0) {
        // Child: send stdout and stderr into the pipe, then become the command.
        dup2(pipe_fd[1], STDOUT_FILENO);
        dup2(pipe_fd[1], STDERR_FILENO);
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        execvp(argv[0], argv);
        _exit(127);
    }

    // Parent: close the writing end, otherwise read never reaches the end.
    close(pipe_fd[1]);
    // Read before waiting, so the child is not blocked on a full pipe.
    char *output = read_all(pipe_fd[0]);
    close(pipe_fd[0]);

    int wait_status;
    if (waitpid(pid, &wait_status, 0) < 0 || !WIFEXITED(wait_status) || output == NULL) {
        free(output);
        return -1;
    }

    result->exit_code = WEXITSTATUS(wait_status);
    result->output = output;
    return 0;
}

void terminal_free(CommandResult *result) {
    free(result->output);
    result->output = NULL;
}
