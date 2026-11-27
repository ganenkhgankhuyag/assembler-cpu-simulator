CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -O2

.PHONY: all test clean
all: assembler simulator

assembler: assembler.c assembler.h
	$(CC) $(CFLAGS) assembler.c -o assembler

simulator: simulator.c
	$(CC) $(CFLAGS) simulator.c -o simulator

test: all
	python3 tests/run_tests.py

clean:
	rm -f assembler simulator tests/sim/*.bin
