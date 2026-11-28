# SPDX-License-Identifier: MIT
# AI-assisted: written with help from Claude (Anthropic).

CC ?= cc
CFLAGS ?= -std=c17 -Wall -Wextra -Wpedantic -O2

PROG = lsproc
OBJS = lsproc.o proc.o

.PHONY: all clean format

all: $(PROG)

$(PROG): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

lsproc.o: lsproc.c proc.h
proc.o: proc.c proc.h

format:
	clang-format -i *.c *.h

clean:
	rm -f $(PROG) *.o
