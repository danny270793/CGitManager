#include "directory.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

// Returns "parent/name" in new memory, or NULL on failure.
static char *join_path(const char *parent, const char *name) {
    size_t parent_length = strlen(parent);
    const char *separator = parent_length > 0 && parent[parent_length - 1] == '/' ? "" : "/";
    size_t size = parent_length + strlen(separator) + strlen(name) + 1;

    char *joined = malloc(size);
    if (joined != NULL) {
        snprintf(joined, size, "%s%s%s", parent, separator, name);
    }
    return joined;
}

// Adds item to the list, which then owns it. Returns -1 if there is no memory.
static int string_list_add(StringList *list, char *item) {
    if (list->count == list->capacity) {
        size_t capacity = list->capacity == 0 ? 8 : list->capacity * 2;
        char **items = realloc(list->items, capacity * sizeof *items);
        if (items == NULL) {
            return -1;
        }
        list->items = items;
        list->capacity = capacity;
    }
    list->items[list->count++] = item;
    return 0;
}

int directory_get_folders(const char *path, StringList *list) {
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;

    DIR *directory = opendir(path);
    if (directory == NULL) {
        return -1;
    }

    int result = 0;
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL) {
        // Every folder contains itself "." and its parent "..".
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        char *full_path = join_path(path, entry->d_name);
        if (full_path == NULL) {
            result = -1;
            break;
        }

        // lstat does not follow links, so a link cannot cause endless recursion.
        struct stat info;
        if (lstat(full_path, &info) != 0 || !S_ISDIR(info.st_mode)) {
            free(full_path);
            continue;
        }

        if (string_list_add(list, full_path) != 0) {
            free(full_path);
            result = -1;
            break;
        }
    }

    closedir(directory);
    if (result != 0) {
        string_list_free(list);
    }
    return result;
}

void string_list_free(StringList *list) {
    for (size_t i = 0; i < list->count; i++) {
        free(list->items[i]);
    }
    free(list->items);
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
                DirStats child = {0, 0};
                if (directory_stats(full_path, &child) != 0) {
                    result = -1;
                } else {
                    stats->bytes += child.bytes;
                    stats->files += child.files;
                }
            } else if (S_ISREG(info.st_mode)) {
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
