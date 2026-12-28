#ifndef TERMINAL_H
#define TERMINAL_H

typedef struct {
    int exit_code;
    char *output; // stdout and stderr together, ends with '\0'
} CommandResult;

// argv is the program and its arguments, ending with NULL.
// Returns 0 if the command ran, -1 if it could not be run.
// After a 0 return, release the result with terminal_free.
int terminal_run(char *const argv[], CommandResult *result);

void terminal_free(CommandResult *result);

#endif
