// directory.c: reads folders from the disk.

#include "directory.h"

#include <dirent.h>    // opendir, readdir, closedir
#include <stdio.h>     // snprintf
#include <stdlib.h>    // malloc, realloc, free
#include <string.h>    // strlen, strcmp
#include <sys/stat.h>  // lstat, S_ISDIR, S_ISREG

// Returns "parent/name" in new memory, or NULL on failure.
static char *join_path(const char *parent, const char *name) {
    size_t parent_length = strlen(parent);  // number of chars, without the '\0'

    // Add "/" only if parent does not already end with one.
    // parent[parent_length - 1] is its last char. 'x' is one char, "x" is a string.
    const char *separator = parent_length > 0 && parent[parent_length - 1] == '/' ? "" : "/";

    // The + 1 is room for the final '\0'.
    size_t size = parent_length + strlen(separator) + strlen(name) + 1;

    char *joined = malloc(size);
    if (joined != NULL) {
        // Like printf, but writes into "joined", never more than "size" bytes.
        snprintf(joined, size, "%s%s%s", parent, separator, name);
    }
    return joined;  // the caller must free it
}

// Adds item to the list, which then owns it. Returns -1 if there is no memory.
static int string_list_add(StringList *list, char *item) {
    if (list->count == list->capacity) {
        // Full: start with 8 places, then double.
        size_t capacity = list->capacity == 0 ? 8 : list->capacity * 2;
        // "sizeof *items" is the bytes of one element (one "char *").
        char **items = realloc(list->items, capacity * sizeof *items);
        if (items == NULL) {
            return -1;
        }
        list->items = items;
        list->capacity = capacity;
    }
    // Store at position count, then add 1 to count.
    list->items[list->count++] = item;
    return 0;
}

int directory_get_folders(const char *path, StringList *list) {
    // Start with an empty list.
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;

    // DIR is an open folder, similar to an open file.
    DIR *directory = opendir(path);
    if (directory == NULL) {
        return -1;
    }

    int result = 0;
    struct dirent *entry;  // one item inside the folder; d_name is its name

    // readdir returns the next item each time, and NULL when there are no more.
    // The line both stores it in "entry" and checks it.
    while ((entry = readdir(directory)) != NULL) {
        // Every folder contains itself "." and its parent "..".
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;  // skip to the next item
        }

        char *full_path = join_path(path, entry->d_name);
        if (full_path == NULL) {
            result = -1;
            break;  // leave the loop
        }

        // lstat does not follow links, so a link cannot cause endless recursion.
        struct stat info;
        if (lstat(full_path, &info) != 0 || !S_ISDIR(info.st_mode)) {
            free(full_path);  // not a folder, we do not keep it
            continue;
        }

        if (string_list_add(list, full_path) != 0) {
            free(full_path);
            result = -1;
            break;
        }
        // On success the list owns full_path, so it is not freed here.
    }

    closedir(directory);  // always close what you open
    if (result != 0) {
        string_list_free(list);
    }
    return result;
}

void string_list_free(StringList *list) {
    for (size_t i = 0; i < list->count; i++) {
        free(list->items[i]);  // first each string
    }
    free(list->items);  // then the array that held them
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

int directory_stats(const char *path, DirStats *stats) {
    DIR *directory = opendir(path);
    if (directory == NULL) {
        return -1;
    }

    int result = 0;
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        char *full_path = join_path(path, entry->d_name);
        if (full_path == NULL) {
            result = -1;
            break;
        }

        struct stat info;
        if (lstat(full_path, &info) == 0) {
            if (S_ISDIR(info.st_mode)) {
                // A folder: measure it with this same function (recursion),
                // then add its totals to ours.
                DirStats child = {0, 0};
                if (directory_stats(full_path, &child) != 0) {
                    result = -1;
                } else {
                    stats->bytes += child.bytes;
                    stats->files += child.files;
                }
            } else if (S_ISREG(info.st_mode)) {
                // A regular file. st_size is its size in bytes.
                stats->bytes += (unsigned long long)info.st_size;
                stats->files++;
            }
        }

        free(full_path);
        if (result != 0) {
            break;
        }
    }

    closedir(directory);
    return result;
}
