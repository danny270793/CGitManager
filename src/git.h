// Include guard: if this header is included twice, the second copy is skipped.
// "#ifndef GIT_H" = if GIT_H is not defined yet; "#endif" at the bottom closes it.
#ifndef GIT_H
#define GIT_H

// An enum is a list of named numbers (here 0, 1, 2), so the code can say
// GIT_STATUS_REPO instead of 0. "typedef" lets us write "GitStatus" as a type.
typedef enum {
    GIT_STATUS_REPO,
    GIT_STATUS_NOT_REPO,
    GIT_STATUS_ERROR
} GitStatus;

// A declaration: the name, parameters and return type. The code is in git.c.
// "const char *path" is a string this function will read but not change.
GitStatus git_status(const char *path);

#endif
