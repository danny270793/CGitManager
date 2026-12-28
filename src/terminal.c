/*
 * terminal.c: runs another program and captures what it prints.
 *
 * WORDS USED HERE
 *
 *   File descriptor  a number the system uses for something you can read or write.
 *                    0 = keyboard input, 1 = normal output, 2 = error output.
 *
 *   Pipe             a tube in memory: what is written in one end comes out the other.
 *
 *   fork             copies the running program. After it there are two programs:
 *                    the "parent" (the original) and the "child" (the copy).
 *
 *   exec             replaces the current program with a different one.
 *
 * The plan: create a pipe, fork, let the child turn into git and write into the
 * pipe, and let the parent read from the other end.
 */

#include "terminal.h"

#include <stdlib.h>   // malloc, realloc, free
#include <sys/wait.h> // waitpid, WIFEXITED, WEXITSTATUS
#include <unistd.h>   // pipe, fork, dup2, read, close, execvp, _exit

// Reads everything from fd into a growing buffer. Returns NULL on failure.
// A buffer is just a block of memory used to hold data.
static char *read_all(int fd) {
    size_t capacity = 256;           // size of the block in bytes
    size_t length = 0;               // bytes used so far
    char *buffer = malloc(capacity); // ask for the memory; NULL if there is none

    while (buffer != NULL) {
        // Keep one byte free for the final '\0'.
        // "buffer + length" is the address just after the data we already have.
        // read returns how many bytes it got: 0 = no more data, -1 = error.
        // ssize_t is like size_t but can be negative.
        ssize_t count = read(fd, buffer + length, capacity - length - 1);
        if (count == 0) {
            buffer[length] = '\0'; // mark the end of the string
            return buffer;         // the caller must free it
        }
        if (count < 0) {
            break; // leave the loop
        }

        length += (size_t)count; // same as: length = length + count
        if (length == capacity - 1) {
            // The block is full: double it.
            capacity *= 2;
            // Use a second variable: if realloc fails, "buffer" is still valid
            // and can be freed below.
            char *bigger = realloc(buffer, capacity);
            if (bigger == NULL) {
                break;
            }
            buffer = bigger;
        }
    }

    // We only get here if something failed.
    free(buffer);
    return NULL;
}

int terminal_run(char *const argv[], CommandResult *result) {
    // An array of two ints. pipe() fills it with two file descriptors:
    // pipe_fd[0] is the reading end, pipe_fd[1] is the writing end.
    int pipe_fd[2];
    // pipe() returns 0 on success, so "!= 0" means it failed.
    if (pipe(pipe_fd) != 0) {
        return -1;
    }

    // fork returns TWICE, once in each program:
    //   in the child it returns 0
    //   in the parent it returns the child's process id (pid), a positive number
    //   on failure it returns -1 and there is no child
    pid_t pid = fork();
    if (pid < 0) {
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        return -1;
    }

    if (pid == 0) {
        // Child: send stdout and stderr into the pipe, then become the command.
        // dup2(a, b) makes descriptor b point to the same place as a.
        dup2(pipe_fd[1], STDOUT_FILENO); // STDOUT_FILENO is 1
        dup2(pipe_fd[1], STDERR_FILENO); // STDERR_FILENO is 2
        // The originals are no longer needed.
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        // Run the program named argv[0]. If it works, this never returns.
        execvp(argv[0], argv);
        // Only reached if execvp failed. 127 is the usual "command not found" code.
        _exit(127);
    }

    // Everything from here runs only in the parent.
    // Parent: close the writing end, otherwise read never reaches the end.
    close(pipe_fd[1]);
    // Read before waiting, so the child is not blocked on a full pipe.
    char *output = read_all(pipe_fd[0]);
    close(pipe_fd[0]);

    // waitpid waits for the child to finish and stores how it ended in wait_status.
    // WIFEXITED is true if it ended normally (it did not crash or get killed).
    int wait_status;
    if (waitpid(pid, &wait_status, 0) < 0 || !WIFEXITED(wait_status) || output == NULL) {
        free(output);
        return -1;
    }

    // "result" is a pointer, so we use -> to set the caller's fields.
    result->exit_code = WEXITSTATUS(wait_status); // the child's exit code
    result->output = output;                      // the caller now owns this memory
    return 0;
}

void terminal_free(CommandResult *result) {
    free(result->output);
    result->output = NULL; // so nobody uses the freed memory by mistake
}
