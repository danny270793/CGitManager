#include <stdio.h>
#include <string.h>

#include "git.h"

static void print_help(void) {
    printf("Usage of git-manager [action] <...options>\n");
    printf("\tactions:\n");
    printf("\t\thelp    : show current message\n");
    printf("\t\tversion : show version of the program\n");
    printf("\t\tlookup  : search for repos on specified\n");
    printf("\t\t\t<path> : route the the repos\n");
}

static void print_version(void) {
    printf("git-manager 0.1.0\n");
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("missing arguments\n");
        print_help();
        return 1;
    }

    const char *action = argv[1];

    if (strcmp(action, "help") == 0) {
        if (argc != 2) {
            printf("too many arguments for command %s\n", action);
            return 1;
        }
        print_help();
    } else if (strcmp(action, "version") == 0) {
        if (argc != 2) {
            printf("too many arguments for command %s\n", action);
            return 1;
        }
        print_version();
    } else if (strcmp(action, "lookup") == 0) {
        if (argc != 3) {
            printf("lookup needs exactly one <path> argument\n");
            return 1;
        }
        switch (git_status(argv[2])) {
            case GIT_STATUS_REPO:
                printf("%s is a git repo\n", argv[2]);
                break;
            case GIT_STATUS_NOT_REPO:
                printf("%s is not a git repo\n", argv[2]);
                break;
            case GIT_STATUS_ERROR:
                printf("unable to check %s\n", argv[2]);
                return 1;
        }
    } else {
        printf("invalid action \"%s\"\n", action);
        print_help();
        return 1;
    }

    return 0;
}
