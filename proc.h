// SPDX-License-Identifier: MIT
// AI-assisted: written with help from Claude (Anthropic).
#ifndef LSPROC_PROC_H
#define LSPROC_PROC_H

#include <stddef.h>
#include <sys/types.h>

// Information about one running process, read from /proc/<pid>/.
struct proc_info {
    pid_t pid;
    pid_t ppid;
    char state;     // R, S, D, Z, T, I, ...
    uid_t uid;      // owner of the process
    char comm[64];  // short program name from /proc/<pid>/stat
    char *cmdline;  // full command line (malloc'd), "" for kernel threads
};

// A growable array of processes.
struct proc_list {
    struct proc_info *items;
    size_t count;
    size_t capacity;
};

// Reads all running processes from /proc into `list`, sorted by PID.
// Returns 0 on success, -1 on error (an error message is printed).
// On success the caller must call proc_list_free().
int proc_list_read(struct proc_list *list);

// Frees all memory owned by `list`.
void proc_list_free(struct proc_list *list);

#endif
