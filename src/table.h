// Include guard: stops the header from being processed twice.
#ifndef TABLE_H
#define TABLE_H

#include <stddef.h>  // size_t

// The information shown for one repo (one row of the table).
typedef struct {
    char *path;
    const char *status;  // "const": the text cannot be changed through this pointer
    unsigned long long bytes;
    unsigned long long files;
} Repo;

// Prints one row per repo, in the order given.
// "repos" points to the first Repo and "count" says how many there are,
// because a C array does not know its own length.
void table_print(const Repo *repos, size_t count);

#endif
