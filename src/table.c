// table.c: prints the repos as a table with borders.

#include "table.h"

#include <stdio.h>   // printf, snprintf, putchar
#include <string.h>  // strlen

// #define creates a constant: the name is replaced by the value before compiling.
#define COLUMN_COUNT 4
#define BUFFER_SIZE 64

// An array of 4 strings. The two "const" mean neither the texts nor the array change.
static const char *const HEADERS[COLUMN_COUNT] = {"Path", "Status", "Size", "Files"};

// Writes a readable size such as "1.50 Kb" into buffer (which is "size" bytes long).
// C cannot easily return a new string, so the caller provides the space.
static void format_size(unsigned long long bytes, char *buffer, size_t size) {
    // "static" inside a function: created once, not on every call.
    static const char *const UNITS[] = {"b", "Kb", "Mb", "Gb", "Tb"};
    double value = (double)bytes;  // double = number with decimals
    size_t unit = 0;               // position in UNITS
    // "&&" means AND. Divide until the number is small or we run out of units.
    while (value >= 1024 && unit < 4) {
        value /= 1024;
        unit++;
    }
    // %.2f = decimal number with 2 decimals, %s = string.
    snprintf(buffer, size, "%.2f %s", value, UNITS[unit]);
}

// Returns the text of one cell. Numbers are first written into "buffer".
static const char *cell_text(const Repo *repo, size_t column, char *buffer) {
    // switch jumps to the "case" that matches the value of column.
    switch (column) {
        case 0:
            return repo->path;
        case 1:
            return repo->status;
        case 2:
            format_size(repo->bytes, buffer, BUFFER_SIZE);
            return buffer;
        default:  // any other value: the Files column
            // %llu prints an unsigned long long.
            snprintf(buffer, BUFFER_SIZE, "%llu", repo->files);
            return buffer;
    }
}

// Prints a border line such as +------+----+
static void print_separator(const size_t widths[COLUMN_COUNT]) {
    putchar('+');  // prints a single char
    for (size_t c = 0; c < COLUMN_COUNT; c++) {
        // + 2 for the space on each side of the text.
        for (size_t i = 0; i < widths[c] + 2; i++) {
            putchar('-');
        }
        putchar('+');
    }
    putchar('\n');
}

// Prints one line of texts such as | abc  | de |
static void print_line(const char *const texts[COLUMN_COUNT], const size_t widths[COLUMN_COUNT]) {
    putchar('|');
    for (size_t c = 0; c < COLUMN_COUNT; c++) {
        // %-*s: print a string, aligned to the left ("-"), padded with spaces
        // to a width taken from the arguments ("*"). (int) converts size_t to int.
        printf(" %-*s |", (int)widths[c], texts[c]);
    }
    putchar('\n');
}

void table_print(const Repo *repos, size_t count) {
    if (count == 0) {
        return;  // nothing to print
    }

    // Step 1: each column is at least as wide as its title...
    size_t widths[COLUMN_COUNT];
    for (size_t c = 0; c < COLUMN_COUNT; c++) {
        widths[c] = strlen(HEADERS[c]);
    }
    // ...and as wide as its longest value. r = row, c = column.
    for (size_t r = 0; r < count; r++) {
        for (size_t c = 0; c < COLUMN_COUNT; c++) {
            char buffer[BUFFER_SIZE];  // temporary space, gone after this turn
            // &repos[r] is the address of the repo number r.
            size_t length = strlen(cell_text(&repos[r], c, buffer));
            if (length > widths[c]) {
                widths[c] = length;
            }
        }
    }

    // Step 2: print the titles, then one line per repo.
    print_separator(widths);
    print_line(HEADERS, widths);
    print_separator(widths);
    for (size_t r = 0; r < count; r++) {
        char buffers[COLUMN_COUNT][BUFFER_SIZE];  // 4 buffers of 64 chars each
        const char *texts[COLUMN_COUNT];          // 4 pointers, one per cell
        for (size_t c = 0; c < COLUMN_COUNT; c++) {
            texts[c] = cell_text(&repos[r], c, buffers[c]);
        }
        print_line(texts, widths);
        print_separator(widths);
    }
}
