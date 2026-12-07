// SPDX-License-Identifier: MIT
#ifndef LSPROC_PROC_H
#define LSPROC_PROC_H

#include <stddef.h>
#include <sys/types.h>

struct proc_info {
    pid_t pid;
    pid_t ppid;
    char state;     // R, S, D, Z, T, I, ...
    uid_t uid;
    char comm[64];  // name from /proc/<pid>/stat
    char *cmdline;  // malloc'd, "" for kernel threads
};

struct proc_list {
    struct proc_info *items;
    size_t count;
    size_t capacity;
};

// reads all processes sorted by pid, 0 on success / -1 on error
// call proc_list_free() after
int proc_list_read(struct proc_list *list);

void proc_list_free(struct proc_list *list);

#endif
