// Include guard: if this header is included twice, the second copy is skipped.
// "#ifndef GIT_H" = if GIT_H is not defined yet; "#endif" at the bottom closes it.
#ifndef GIT_H
#define GIT_H

// An enum is a list of named numbers (here 0, 1, 2...), so the code can say
// GIT_STATUS_NOT_REPO instead of 1. "typedef" lets us write "GitStatus" as a type.
typedef enum {
    GIT_STATUS_ERROR,
    GIT_STATUS_NOT_REPO,
    GIT_STATUS_PENDING_ADD,       // there are untracked files
    GIT_STATUS_PENDING_COMMIT,    // there are changes to commit
    GIT_STATUS_PENDING_PUSH,      // there are commits to push
    GIT_STATUS_NOTHING_TO_COMMIT  // clean
} GitStatus;

// A declaration: the name, parameters and return type. The code is in git.c.
// "const char *path" is a string this function will read but not change.
GitStatus git_status(const char *path);

// Interprets the text printed by "git status --porcelain --branch".
GitStatus git_parse_status(const char *output);

// The text shown in the table for a status.
const char *git_status_name(GitStatus status);

#endif
