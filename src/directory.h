#ifndef DIRECTORY_H
#define DIRECTORY_H

#include <stddef.h>

// A growable list of strings, like Vec<String> in Rust.
typedef struct {
    char **items;
    size_t count;
    size_t capacity;
} StringList;

// Fills list with the full path of each folder directly inside path.
// Symbolic links are skipped. Returns 0 on success, -1 on failure.
// After a 0 return, release the list with string_list_free.
int directory_get_folders(const char *path, StringList *list);

void string_list_free(StringList *list);

// Totals of the regular files below a folder. Symbolic links are not followed.
typedef struct {
    unsigned long long bytes;
    unsigned long long files;
} DirStats;

// Returns 0 on success, -1 on failure.
int directory_stats(const char *path, DirStats *stats);

#endif
