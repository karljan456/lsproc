// SPDX-License-Identifier: MIT
// AI-assisted: written with help from Claude (Anthropic).
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <getopt.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "proc.h"

static void usage(FILE *out, const char *prog) {
    fprintf(out,
            "Usage: %s [-f] [-u USER]\n"
            "\n"
            "List running processes (read from /proc).\n"
            "\n"
            "Options:\n"
            "  -f, --full       show the full command line instead of the\n"
            "                   program name\n"
            "  -u, --user USER  only show processes owned by USER\n"
            "                   (a user name or a numeric UID)\n"
            "  -h, --help       show this help text\n",
            prog);
}

// Turns a user name or numeric UID into a UID. Returns 0 on success.
static int parse_user(const char *text, uid_t *out) {
    errno = 0;
    struct passwd *pw = getpwnam(text);
    if (pw != NULL) {
        *out = pw->pw_uid;
        return 0;
    }

    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno == 0 && end != text && *end == '\0' && value >= 0) {
        *out = (uid_t)value;
        return 0;
    }
    return -1;
}

// Prints the user name for `uid`, or the number if it has no name.
static void print_user(uid_t uid) {
    struct passwd *pw = getpwuid(uid);
    if (pw != NULL) {
        printf("%-10.10s", pw->pw_name);
    } else {
        printf("%-10u", (unsigned)uid);
    }
}

int main(int argc, char **argv) {
    int full = 0;
    int filter_user = 0;
    uid_t user = 0;

    static const struct option long_opts[] = {
        {"full", no_argument, NULL, 'f'},
        {"user", required_argument, NULL, 'u'},
        {"help", no_argument, NULL, 'h'},
        {NULL, 0, NULL, 0},
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "fu:h", long_opts, NULL)) != -1) {
        switch (opt) {
        case 'f': full = 1; break;
        case 'u':
            if (parse_user(optarg, &user) != 0) {
                fprintf(stderr, "lsproc: unknown user \"%s\"\n", optarg);
                return 1;
            }
            filter_user = 1;
            break;
        case 'h': usage(stdout, argv[0]); return 0;
        default:
            // getopt_long already printed an error message.
            usage(stderr, argv[0]);
            return 1;
        }
    }

    if (optind < argc) {
        fprintf(stderr, "lsproc: unexpected argument \"%s\"\n", argv[optind]);
        usage(stderr, argv[0]);
        return 1;
    }

    struct proc_list list;
    if (proc_list_read(&list) != 0) return 1;

    printf("%7s %7s %-10s %s %s\n", "PID", "PPID", "USER", "S", "COMMAND");
    for (size_t i = 0; i < list.count; i++) {
        const struct proc_info *p = &list.items[i];
        if (filter_user && p->uid != user) continue;

        printf("%7d %7d ", (int)p->pid, (int)p->ppid);
        print_user(p->uid);
        printf(" %c ", p->state);

        // Kernel threads have no command line; show [name] like ps does.
        if (!full) {
            printf("%s\n", p->comm);
        } else if (p->cmdline[0] != '\0') {
            printf("%s\n", p->cmdline);
        } else {
            printf("[%s]\n", p->comm);
        }
    }

    proc_list_free(&list);

    if (fflush(stdout) != 0) {
        fprintf(stderr, "lsproc: write error: %s\n", strerror(errno));
        return 1;
    }
    return 0;
}
