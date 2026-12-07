// SPDX-License-Identifier: MIT
#define _POSIX_C_SOURCE 200809L
#include "proc.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define PROC_DIR "/proc"
#define CMDLINE_MAX 4096
// d_name is max 255 bytes so this is enough
#define DIR_LEN 300
#define PATH_LEN 512

// process can exit while we read it -> just skip it
static int vanished(int err) { return err == ENOENT || err == ESRCH; }

// only digits = pid directory
static int is_pid_name(const char *name) {
    if (name[0] == '\0') return 0;
    for (size_t i = 0; name[i] != '\0'; i++) {
        if (!isdigit((unsigned char)name[i])) return 0;
    }
    return 1;
}

// returns bytes read or -1 (errno set)
static long read_file(const char *path, char *buf, size_t size) {
    FILE *f = fopen(path, "r");
    if (f == NULL) return -1;

    size_t n = fread(buf, 1, size - 1, f);
    int failed = ferror(f);
    int saved_errno = errno;
    fclose(f);

    if (failed) {
        errno = saved_errno;
        return -1;
    }
    buf[n] = '\0';
    return (long)n;
}

// /proc/<pid>/stat is "pid (comm) state ppid ..."
// comm can have spaces and ')' in it so look for the last ')'
static int read_stat(struct proc_info *info, const char *dir) {
    char path[PATH_LEN];
    char buf[1024];
    snprintf(path, sizeof(path), "%s/stat", dir);
    if (read_file(path, buf, sizeof(buf)) < 0) return -1;

    char *open = strchr(buf, '(');
    char *close = strrchr(buf, ')');
    if (open == NULL || close == NULL || close < open) {
        errno = EINVAL;
        return -1;
    }

    size_t len = (size_t)(close - open - 1);
    if (len >= sizeof(info->comm)) len = sizeof(info->comm) - 1;
    memcpy(info->comm, open + 1, len);
    info->comm[len] = '\0';

    int ppid;
    if (sscanf(close + 1, " %c %d", &info->state, &ppid) != 2) {
        errno = EINVAL;
        return -1;
    }
    info->ppid = (pid_t)ppid;
    return 0;
}

// args in cmdline are separated by '\0', join them with spaces
static int read_cmdline(struct proc_info *info, const char *dir) {
    char path[PATH_LEN];
    char *buf = malloc(CMDLINE_MAX);
    if (buf == NULL) return -1;

    snprintf(path, sizeof(path), "%s/cmdline", dir);
    long n = read_file(path, buf, CMDLINE_MAX);
    if (n < 0) {
        free(buf);
        return -1;
    }

    while (n > 0 && buf[n - 1] == '\0') n--;
    for (long i = 0; i < n; i++) {
        if (buf[i] == '\0') buf[i] = ' ';
    }
    buf[n] = '\0';

    info->cmdline = buf;
    return 0;
}

static int list_push(struct proc_list *list, const struct proc_info *info) {
    // full -> double the size
    if (list->count == list->capacity) {
        size_t cap;
        if (list->capacity == 0) {
            cap = 64;
        } else {
            cap = list->capacity * 2;
        }
        // temp pointer so the old array can still be freed if realloc fails
        struct proc_info *items =
            realloc(list->items, cap * sizeof(struct proc_info));
        if (items == NULL) return -1;
        list->items = items;
        list->capacity = cap;
    }
    list->items[list->count] = *info;
    list->count++;
    return 0;
}

static int compare_pid(const void *a, const void *b) {
    const struct proc_info *pa = a;
    const struct proc_info *pb = b;
    if (pa->pid < pb->pid) return -1;
    if (pa->pid > pb->pid) return 1;
    return 0;
}

int proc_list_read(struct proc_list *list) {
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;

    DIR *proc = opendir(PROC_DIR);
    if (proc == NULL) {
        fprintf(stderr, "lsproc: cannot open %s: %s\n", PROC_DIR,
                strerror(errno));
        return -1;
    }

    struct dirent *entry;
    errno = 0;
    while ((entry = readdir(proc)) != NULL) {
        if (!is_pid_name(entry->d_name)) continue;

        char dir[DIR_LEN];
        snprintf(dir, sizeof(dir), "%s/%s", PROC_DIR, entry->d_name);

        struct proc_info info;
        memset(&info, 0, sizeof(info));
        info.pid = (pid_t)strtol(entry->d_name, NULL, 10);

        // owner of /proc/<pid> = user of the process
        struct stat st;
        int failed = 0;
        if (stat(dir, &st) == -1) {
            failed = 1;
        } else if (read_stat(&info, dir) == -1) {
            failed = 1;
        } else if (read_cmdline(&info, dir) == -1) {
            failed = 1;
        }
        if (failed) {
            int err = errno;
            if (!vanished(err)) {
                fprintf(stderr, "lsproc: cannot read %s: %s\n", dir,
                        strerror(err));
            }
            free(info.cmdline);
            errno = 0;
            continue;
        }
        info.uid = st.st_uid;

        if (list_push(list, &info) == -1) {
            fprintf(stderr, "lsproc: out of memory\n");
            free(info.cmdline);
            closedir(proc);
            proc_list_free(list);
            return -1;
        }
        errno = 0;
    }

    // readdir gives NULL at the end and on error, errno tells which one
    int err = errno;
    closedir(proc);
    if (err != 0) {
        fprintf(stderr, "lsproc: error reading %s: %s\n", PROC_DIR,
                strerror(err));
        proc_list_free(list);
        return -1;
    }

    qsort(list->items, list->count, sizeof(struct proc_info), compare_pid);
    return 0;
}

void proc_list_free(struct proc_list *list) {
    for (size_t i = 0; i < list->count; i++) {
        free(list->items[i].cmdline);
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}
