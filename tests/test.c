// Tests for the modules in src/. "make test" builds and runs this file.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>  // mkdtemp

#include "directory.h"
#include "git.h"
#include "terminal.h"

static int failures = 0;

// A macro is replaced by its text before compiling. #condition turns the code
// into a string, and __LINE__ is the current line number.
#define CHECK(condition)                                          \
    do {                                                          \
        if (!(condition)) {                                       \
            printf("FAIL line %d: %s\n", __LINE__, #condition);   \
            failures++;                                           \
        }                                                         \
    } while (0)

// Runs a shell script inside folder. Stops the tests if it fails.
static void shell(const char *folder, const char *script) {
    char command[2048];
    snprintf(command, sizeof command, "cd '%s' && %s", folder, script);
    char *const argv[] = {"sh", "-c", command, NULL};
    CommandResult result;
    if (terminal_run(argv, &result) != 0 || result.exit_code != 0) {
        printf("setup failed: %s\n", script);
        exit(1);
    }
    terminal_free(&result);
}

static void test_parse_status(void) {
    CHECK(git_parse_status("") == GIT_STATUS_NOTHING_TO_COMMIT);
    CHECK(git_parse_status("## main...origin/main\n") == GIT_STATUS_NOTHING_TO_COMMIT);
    CHECK(git_parse_status("## main...origin/main [behind 1]\n") == GIT_STATUS_NOTHING_TO_COMMIT);
    CHECK(git_parse_status("## main...origin/main [ahead 2]\n") == GIT_STATUS_PENDING_PUSH);
    CHECK(git_parse_status("## main...origin/main [ahead 1, behind 1]\n") == GIT_STATUS_PENDING_PUSH);
    CHECK(git_parse_status("## main\n M file.c\n") == GIT_STATUS_PENDING_COMMIT);
    CHECK(git_parse_status("## main\nMM file.c\n") == GIT_STATUS_PENDING_COMMIT);
    CHECK(git_parse_status("## main\nR  a.c -> b.c\n") == GIT_STATUS_PENDING_COMMIT);
    CHECK(git_parse_status("## main\n M a.c\n?? b.c\n") == GIT_STATUS_PENDING_ADD);
    CHECK(git_parse_status("warning: something\n## main\n") == GIT_STATUS_NOTHING_TO_COMMIT);
}

static void test_terminal(void) {
    // More output than the first buffer, to check that it grows.
    char *const argv[] = {"sh", "-c", "printf '%01000d' 0; exit 3", NULL};
    CommandResult result;
    CHECK(terminal_run(argv, &result) == 0);
    CHECK(result.exit_code == 3);
    CHECK(strlen(result.output) == 1000);
    terminal_free(&result);
    CHECK(result.output == NULL);
}

static void test_directory(const char *root) {
    shell(root, "mkdir -p dir/a dir/b && printf 12345 > dir/a/file && ln -s a dir/link");
    char path[1024];
    snprintf(path, sizeof path, "%s/dir", root);

    StringList folders;
    CHECK(directory_get_folders(path, &folders) == 0);
    CHECK(folders.count == 2);  // the link is skipped
    string_list_free(&folders);

    DirStats stats = {0, 0};
    CHECK(directory_stats(path, &stats) == 0);
    CHECK(stats.files == 1);
    CHECK(stats.bytes == 5);
}

static void test_git_status(const char *root) {
    char path[1024];
    snprintf(path, sizeof path, "%s/repo", root);

    CHECK(git_status(root) == GIT_STATUS_NOT_REPO);
    CHECK(git_status(path) == GIT_STATUS_ERROR);  // does not exist yet

    shell(root,
          "git init -q --bare remote.git && git clone -q remote.git repo 2>/dev/null && "
          "cd repo && git config user.name test && git config user.email test@example.com && "
          "git config commit.gpgsign false && "
          "echo one > file && git add file && git commit -qm one && git push -q -u origin HEAD");
    CHECK(git_status(path) == GIT_STATUS_NOTHING_TO_COMMIT);

    shell(path, "echo two > file");
    CHECK(git_status(path) == GIT_STATUS_PENDING_COMMIT);

    shell(path, "git commit -qam two");
    CHECK(git_status(path) == GIT_STATUS_PENDING_PUSH);

    shell(path, "touch new");
    CHECK(git_status(path) == GIT_STATUS_PENDING_ADD);
}

int main(void) {
    // mkdtemp replaces XXXXXX and creates a new empty folder.
    char root[] = "/tmp/cgitmanager-test-XXXXXX";
    if (mkdtemp(root) == NULL) {
        printf("unable to create a temporary folder\n");
        return 1;
    }

    test_parse_status();
    test_terminal();
    test_directory(root);
    test_git_status(root);

    char *const cleanup[] = {"rm", "-rf", root, NULL};
    CommandResult result;
    if (terminal_run(cleanup, &result) == 0) {
        terminal_free(&result);
    }

    if (failures > 0) {
        printf("%d checks failed\n", failures);
        return 1;
    }
    printf("all C tests passed\n");
    return 0;
}
