#include "table.h"

#include <stdio.h>
#include <string.h>

#define COLUMN_COUNT 4
#define BUFFER_SIZE 64

static const char *const HEADERS[COLUMN_COUNT] = {"Path", "Status", "Size", "Files"};

static void format_size(unsigned long long bytes, char *buffer, size_t size) {
    static const char *const UNITS[] = {"b", "Kb", "Mb", "Gb", "Tb"};
    double value = (double)bytes;
    size_t unit = 0;
    while (value >= 1024 && unit < 4) {
        value /= 1024;
        unit++;
    }
    snprintf(buffer, size, "%.2f %s", value, UNITS[unit]);
}

static const char *cell_text(const Repo *repo, size_t column, char *buffer) {
    switch (column) {
        case 0:
            return repo->path;
        case 1:
            return repo->status;
        case 2:
            format_size(repo->bytes, buffer, BUFFER_SIZE);
            return buffer;
        default:
            snprintf(buffer, BUFFER_SIZE, "%llu", repo->files);
            return buffer;
    }
}

static void print_separator(const size_t widths[COLUMN_COUNT]) {
    putchar('+');
    for (size_t c = 0; c < COLUMN_COUNT; c++) {
        for (size_t i = 0; i < widths[c] + 2; i++) {
            putchar('-');
        }
        putchar('+');
    }
    putchar('\n');
}

static void print_line(const char *const texts[COLUMN_COUNT], const size_t widths[COLUMN_COUNT]) {
    putchar('|');
    for (size_t c = 0; c < COLUMN_COUNT; c++) {
        printf(" %-*s |", (int)widths[c], texts[c]);
    }
    putchar('\n');
}

void table_print(const Repo *repos, size_t count) {
    if (count == 0) {
        return;
    }

    size_t widths[COLUMN_COUNT];
    for (size_t c = 0; c < COLUMN_COUNT; c++) {
        widths[c] = strlen(HEADERS[c]);
    }
    for (size_t r = 0; r < count; r++) {
        for (size_t c = 0; c < COLUMN_COUNT; c++) {
            char buffer[BUFFER_SIZE];
            size_t length = strlen(cell_text(&repos[r], c, buffer));
            if (length > widths[c]) {
                widths[c] = length;
            }
        }
    }

    print_separator(widths);
    print_line(HEADERS, widths);
    print_separator(widths);
    for (size_t r = 0; r < count; r++) {
        char buffers[COLUMN_COUNT][BUFFER_SIZE];
        const char *texts[COLUMN_COUNT];
        for (size_t c = 0; c < COLUMN_COUNT; c++) {
            texts[c] = cell_text(&repos[r], c, buffers[c]);
        }
        print_line(texts, widths);
        print_separator(widths);
    }
}
