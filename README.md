
# Assembler & Multiprocess CPU Simulator

A simulated computing system implemented in C, featuring a two-pass
assembler, a custom 32-bit instruction set, and multiprocess execution
on a shared CPU.

The system integrates assembly parsing, symbolic label resolution,
machine-code generation, memory management, process scheduling,
and context switching.

## Features

### Assembler

- Two-pass assembly and symbol resolution
- Custom assembly language parsing and syntax validation
- Forward label references
- 32-bit machine-code generation
- Little-endian instruction encoding
- Data declarations and immediate operands

### CPU Simulation

- Instruction fetching, decoding, and execution
- 16 registers, a program counter, and an instruction register
- Arithmetic and bitwise operations
- Memory load and store operations
- Conditional branching and register-based jumps

### Process and Memory Management

- Round-robin scheduling with configurable time slices
- Independent process execution states
- CPU context saving and restoration
- Contiguous first-fit memory allocation
- Virtual-to-physical address translation
- Memory bounds checking
- Process termination and memory reclamation

### Interactive Simulator

- Custom assembly program editor
- Configurable memory, stack size, and scheduling quantum
- Step-by-step and animated execution
- Live register and memory visualization
- Process queue and execution timeline
- Completed process results
- Assembly language and instruction-set reference

## System Architecture

```text
Assembly Source
       |
       v
Two-Pass Assembler
       |
       v
32-bit Machine Code
       |
       v
Program Loader
       |
       v
Physical Memory <----> Simulated CPU
                            |
                            v
                   Round-Robin Scheduler
                            |
                    +-------+-------+
                    |       |       |
                   P0      P1      P2
```

Each process maintains its own saved register values, program
counter, instruction register, and allocated memory region.

The scheduler rotates the process queue after a configurable
number of instructions, preserving and restoring CPU state
during context switches.

## Technical Specifications

| Component | Specification |
|---|---|
| Core language | C |
| Machine word | 32 bits |
| Registers | 16 |
| Instruction set | 8 instructions |
| Assembler | Two-pass |
| Scheduling | Round-robin |
| Memory allocation | Contiguous first-fit |
| Address translation | Base and bounds |
| Execution model | Single CPU, multiple processes |

## Instruction Set

| Instruction | Operation |
|---|---|
| `add` | Register addition |
| `nand` | Bitwise NAND |
| `addi` | Immediate addition |
| `lw` | Load word |
| `sw` | Store word |
| `beq` | Conditional branch |
| `jalr` | Jump and link register |
| `halt` | Terminate process |
| `.word` | Data declaration |

### Example Program

```asm
% Add two numbers
addi $t0 $zero 5
addi $t1 $zero 3
add $v0 $t0 $t1
halt
```

The resulting value in register `$v0` is `8` before
the process terminates.

## Build and Run

### Requirements

- Little-endian Linux environment, including WSL
- C compiler
- GNU Make
- Python 3.9 or newer

Python is used for automated testing and hexadecimal-to-binary
conversion. The assembler and CPU simulator are implemented in C.

### Build

```sh
make
```

### Assemble a Program

```sh
./assembler tests/sim/p1.lc > /tmp/p1.hex
```

Convert the hexadecimal output into a binary file:

```sh
python3 -c 'import pathlib; pathlib.Path("/tmp/p1.bin").write_bytes(bytes.fromhex(pathlib.Path("/tmp/p1.hex").read_text()))'
```

### Start the Simulator

```sh
./simulator 16 4 2
```

The arguments specify physical memory size, stack size,
and instruction time slice, respectively.

At the simulator prompt:

```text
load /tmp/p1.bin
jobs
reg
step
run
exit
```

### Simulator Commands

| Command | Description |
|---|---|
| `load filename` | Load a binary program |
| `jobs` | Display the process queue |
| `reg` | Display CPU registers |
| `mem` | Display physical memory |
| `pc` | Display the program counter |
| `ir` | Display the instruction register |
| `step` | Execute one instruction |
| `run` | Execute until all processes terminate |
| `kill id` | Terminate a specified process |
| `exit` | Exit the simulator |

## Testing

```sh
make test
```

The automated regression suite contains 22 assembler tests
and seven multiprocess simulator tests.

GitHub Actions additionally performs WebAssembly smoke tests
and automated browser tests covering instruction execution,
context switching, custom assembly programs, memory allocation,
process termination, and invalid input handling.

Simulator fixtures t6 and t8 use configuration 12/1/1;
the remaining fixtures use 16/4/2. The t8 comparison tolerates
a final newline difference.

## Repository Structure

```text
assembler-cpu-simulator/
├── assembler.c
├── assembler.h
├── simulator.c
├── Makefile
├── browser/
│   ├── bridge.c
│   ├── index.html
│   ├── smoke.cjs
│   └── e2e.py
├── tests/
│   ├── assembler/
│   ├── sim/
│   └── run_tests.py
└── .github/
    └── workflows/
```

## Project Background

Developed incrementally across three computer systems projects:
a custom assembler, a single-process CPU simulator, and a
multiprocess extension.

The original C implementation is preserved, with a browser
interface and automated testing added for interactive exploration.

## Implementation Notes

The simulator uses word-addressed memory. The original stack
pointer convention uses physical addresses, while load/store
instructions use process-relative addresses.

The browser demonstration bounds input size and execution length.
The test suite covers selected supported behaviors and is not
an exhaustive correctness audit.
