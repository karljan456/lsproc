<!-- SPDX-License-Identifier: MIT -->

# lsproc

`lsproc` lists the running processes on a Linux system, similar to a
simplified `ps`. It reads the information directly from the `/proc`
filesystem.

> **AI-assisted:** this program was written with help from Claude
> (Anthropic's AI assistant). This is also noted at the top of every
> source file.

For each process it shows:

| Column  | Meaning                                              |
|---------|------------------------------------------------------|
| PID     | process ID                                           |
| PPID    | parent process ID                                    |
| USER    | owner of the process (UID if the user has no name)   |
| S       | state: R running, S sleeping, D disk wait, Z zombie, T stopped, I idle |
| COMMAND | program name, or the full command line with `-f`     |

## Platform

Linux only, because it needs the `/proc` filesystem.

Tested on **Ubuntu 24.04.5 LTS** (WSL 2) with GCC and GNU Make.

## Build

```sh
make
```

Other targets: `make clean` removes the build output and `make format`
formats the code with `clang-format`.

## Usage

```
Usage: ./lsproc [-f] [-u USER]

List running processes (read from /proc).

Options:
  -f, --full       show the full command line instead of the
                   program name
  -u, --user USER  only show processes owned by USER
                   (a user name or a numeric UID)
  -h, --help       show this help text
```

Example:

```console
$ ./lsproc -u root
    PID    PPID USER       S COMMAND
      1       0 root       S systemd
     58       1 root       S systemd-journal
    111       1 root       S systemd-udevd
```

Kernel threads have no command line, so with `-f` they are shown as
`[name]`, like `ps` does.

The exit code is 0 on success and 1 on any error (bad option, unknown
user, `/proc` not readable, write error). Error messages go to `stderr`.

## How it works

1. Open `/proc` with `opendir` and go through its entries with `readdir`.
   Every entry whose name is only digits is a process.
2. For each process:
   - `stat("/proc/<pid>")` gives the owner UID.
   - `/proc/<pid>/stat` gives the name, state and parent PID.
   - `/proc/<pid>/cmdline` gives the arguments, separated by `\0` bytes.
3. Store the processes in a growing array (`realloc`) and sort it by PID
   with `qsort`.
4. Print the table, converting UIDs to names with `getpwuid`.

A process can exit while it is being read. In that case the files are
gone (`ENOENT`/`ESRCH`) and the process is simply skipped.

## Files

- `lsproc.c` – command line handling and printing
- `proc.c`, `proc.h` – reading process information from `/proc`

## References

- [proc(5)](https://man7.org/linux/man-pages/man5/proc.5.html)
- [opendir(3)](https://man7.org/linux/man-pages/man3/opendir.3.html),
  [readdir(3)](https://man7.org/linux/man-pages/man3/readdir.3.html)
- [getpwuid(3)](https://man7.org/linux/man-pages/man3/getpwuid.3.html)
- [getopt_long(3)](https://man7.org/linux/man-pages/man3/getopt.3.html)

## License

MIT, see [LICENSE](LICENSE).
