// Include guard: stops the header from being processed twice.
#ifndef DIRECTORY_H
#define DIRECTORY_H

#include <stddef.h>  // size_t

// A growable list of strings, like Vec<String> in Rust.
typedef struct {
    // Two stars: a pointer to pointers. Each string is a "char *",
    // and "items" points to the first of many of them.
    char **items;
    size_t count;     // strings stored now
    size_t capacity;  // strings that fit before asking for more memory
} StringList;

// Fills list with the full path of each folder directly inside path.
// Symbolic links are skipped. Returns 0 on success, -1 on failure.
// After a 0 return, release the list with string_list_free.
int directory_get_folders(const char *path, StringList *list);

// Releases every string and the list's array.
void string_list_free(StringList *list);

// Totals of the regular files below a folder. Symbolic links are not followed.
// "unsigned long long" is a very big whole number that is never negative.
typedef struct {
    unsigned long long bytes;
    unsigned long long files;
} DirStats;

// Returns 0 on success, -1 on failure.
// It ADDS to the values already in stats, so set them to 0 before calling.
int directory_stats(const char *path, DirStats *stats);

#endif
