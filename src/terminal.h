// Include guard: stops the header from being processed twice.
#ifndef TERMINAL_H
#define TERMINAL_H

// What a command gave back.
typedef struct {
    int exit_code;  // 0 usually means success
    char *output; // stdout and stderr together, ends with '\0'
} CommandResult;

// argv is the program and its arguments, ending with NULL.
// Returns 0 if the command ran, -1 if it could not be run.
// After a 0 return, release the result with terminal_free.
int terminal_run(char *const argv[], CommandResult *result);

// Releases the memory of result->output.
void terminal_free(CommandResult *result);

#endif
