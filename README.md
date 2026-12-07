<!-- SPDX-License-Identifier: MIT -->

# lsproc

A simple version of `ps`. Lists running processes on Linux by reading `/proc`.

## AI assistance

I used Claude (Anthropic's AI assistant) while working on this project, for
help with writing and debugging the code and this README.

## Build and run

Linux only (needs `/proc`). I tested it on Ubuntu 24.04.5 (WSL 2) with gcc
and make.

```sh
make
./lsproc
```

`make clean` removes the build files, `make format` runs clang-format.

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

Columns: PID, parent PID, user (or the UID if the user has no name), state
(R running, S sleeping, D disk wait, Z zombie, T stopped, I idle) and the
command. With `-f` kernel threads are shown as `[name]` because they don't
have a command line (same as `ps`).

Exit code is 1 on errors (bad option, unknown user, can't read `/proc`, write
error), otherwise 0. Errors go to stderr.

## How it works

- `opendir`/`readdir` on `/proc`, every entry that is only digits is a process
- `stat("/proc/<pid>")` for the owner, `/proc/<pid>/stat` for name, state and
  parent PID, `/proc/<pid>/cmdline` for the arguments (separated by `\0`)
- processes go into an array that grows with `realloc`, then `qsort` by PID
- UIDs are turned into names with `getpwuid` when printing

If a process exits while it's being read its files are gone
(`ENOENT`/`ESRCH`), so it is skipped.

Code is in `lsproc.c` (options and printing) and `proc.c`/`proc.h` (reading
`/proc`).

## References

- [proc(5)](https://man7.org/linux/man-pages/man5/proc.5.html)
- [opendir(3)](https://man7.org/linux/man-pages/man3/opendir.3.html),
  [readdir(3)](https://man7.org/linux/man-pages/man3/readdir.3.html)
- [getpwuid(3)](https://man7.org/linux/man-pages/man3/getpwuid.3.html)
- [getopt_long(3)](https://man7.org/linux/man-pages/man3/getopt.3.html)

## License

MIT, see [LICENSE](LICENSE).
