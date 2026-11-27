# Assembler & Multiprocess CPU Simulator

An educational computing system implemented in C, developed across three course projects: a custom instruction-set assembler, a single-process simulator, and an extended multiprocess simulator. This repository contains the final multiprocess implementation and selected original test fixtures.

## Features

- Instruction parsing, symbol resolution and machine-code encoding
- Instruction execution with registers, a program counter and memory
- Multiple processes with separate saved CPU state and program/stack allocation
- Contiguous memory allocation and bounds-checked address translation
- Configurable time-slice scheduling, context switching and process termination
- Interactive commands for loading programs and inspecting execution state

## Build and test

Use a little-endian Linux environment (including WSL) with a C compiler, GNU Make and Python 3.9 or newer.

```sh
make
make test
```

The test runner uses the 22 numbered assembler fixtures and seven simulator fixtures from the final project. Tests t6 and t8 use memory size 12, stack size 1 and time slice 1; other simulator tests use 16, 4 and 2. The t8 comparison tolerates one final newline difference. Original C source files and expected outputs are unchanged. The earlier single-process simulator and additional standalone tests are not included in this initial repository.

## Example

```sh
./assembler tests/sim/p1.lc > /tmp/p1.hex
python3 -c 'import pathlib; pathlib.Path("/tmp/p1.bin").write_bytes(bytes.fromhex(pathlib.Path("/tmp/p1.hex").read_text()))'
./simulator 16 4 2
```

At the simulator prompt, enter:

```text
load /tmp/p1.bin
jobs
reg
step
run
exit
```

The simulator accepts `load`, `jobs`, `mem`, `reg`, `pc`, `ir`, `step`, `run`, `kill` and `exit` commands. It is an educational simulator, not a production operating system or hardware emulator.
