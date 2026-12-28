#ifndef TABLE_H
#define TABLE_H

#include <stddef.h>

typedef struct {
    char *path;
    const char *status;
    unsigned long long bytes;
    unsigned long long files;
} Repo;

// Prints one row per repo, in the order given.
void table_print(const Repo *repos, size_t count);

#endif
