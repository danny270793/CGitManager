#ifndef GIT_H
#define GIT_H

typedef enum {
    GIT_STATUS_REPO,
    GIT_STATUS_NOT_REPO,
    GIT_STATUS_ERROR
} GitStatus;

GitStatus git_status(const char *path);

#endif
