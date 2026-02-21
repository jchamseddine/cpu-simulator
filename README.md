# cpu-simulator

![Language](https://img.shields.io/badge/language-C-blue)

A simple CPU simulator written in C that can execute programs written in a simplified assembly language. The simulator manages memory through segments, handles multiple addressing modes, and provides a set of core instructions including branching and stack operations.

This project was developed as part of a data structures course to explore hash maps, linked lists, and memory management algorithms in a practical context.

## Features

- **Segmented memory model** — DS (data), CS (code), SS (stack), ES (extra/dynamic) segments
- **Hash map-based symbol tables** — registers, labels, variables, and constants stored in open-addressing hash maps
- **Multiple addressing modes** — immediate, register, direct memory, register indirect, segment override
- **Instruction set** — `MOV`, `ADD`, `CMP`, `JMP`, `JZ`, `JNZ`, `HALT`, `PUSH`, `POP`, `ALLOC`, `FREE`
- **Memory allocation strategies** — First-Fit, Best-Fit, Worst-Fit
- **Stack support** — grows downward, managed via SP/BP registers
- **Assembly parser** — reads `.DATA` and `.CODE` sections from a text file

## Project Structure

| File | Description |
|------|-------------|
| `bib.h` | Shared type definitions used across all modules |
| `hashmap.c/h` | Generic hash map (open addressing, linear probing, tombstone deletion) |
| `memory.c/h` | Segmented memory management with free-list and allocation strategies |
| `cpu.c/h` | CPU core: registers, segments, addressing mode resolution |
| `parser.c/h` | Assembly source parser — extracts `.DATA` and `.CODE` sections |
| `codereader.c/h` | Fetch-execute cycle and instruction handlers |
| `stacksegment.c/h` | Stack push/pop operations on the SS segment |
| `test.c` | Unit tests and integration tests |
| `Makefile` | Build system |
| `test.txt` | Sample assembly program |

## Build & Run

```bash
make
./test_program
```

Requires GCC and Make. No external dependencies.

## Sample Assembly Program

```asm
.DATA
x  DW 42
y  DB 10
arr DB 20,21,22,23

.CODE
start: MOV AX,x
loop:  ADD AX,y
       JMP loop
```

## Report

For a detailed description of the data structures, algorithms, and design decisions, see [REPORT.md](REPORT.md).
