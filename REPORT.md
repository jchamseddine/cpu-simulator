# Project Report — CPU Simulator

## 1. Introduction

This project is a CPU simulator with core functionalities, designed to execute programs written in a simplified assembly language. The simulator manages memory through segments, executes instructions sequentially, supports multiple data access modes, and uses registers to store intermediate values.

The simulator covers the following key features:

- Segmented memory management using hash maps
- Parsing and interpreting code written in simplified assembly
- Sequential instruction execution
- Multiple data addressing modes
- Registers for storing temporary values
- Branching instructions to alter control flow
- A stack for storing and retrieving data

**Current limitations:** The instruction set remains basic. In particular, full support for loops within complex assembly programs is not yet complete, as some parsing edge cases remain unhandled.

---

## 2. Data Structures

### 2.1 HashMap

The `HashMap` is an array of key-value pairs. It is used to store CPU registers, constants, memory segments, and program labels.

```c
typedef struct hashentry {
    char  *key;
    void  *value;
} HashEntry;

typedef struct hashmap {
    int        size;
    HashEntry *table;
} HashMap;
```

The hash table uses **open addressing** with **linear probing**: when a collision occurs, the next available slot is used (offset +1). When an entry is deleted, a **tombstone** marker is left in its place so that subsequent lookups are not broken.

---

### 2.2 Memory Management

Memory is managed through two structures:

```c
typedef struct segment {
    int             start;
    int             size;
    struct segment *next;
} Segment;

typedef struct memoryHandler {
    void     **memory;
    int        total_size;
    Segment   *free_list;
    HashMap   *allocated;
} MemoryHandler;
```

- `Segment` represents a contiguous block of memory with a start address, a size, and a pointer to the next free segment.
- `MemoryHandler` manages the entire memory space: a pointer array, the total size, a linked list of free segments, and a hash map of allocated segments.

---

### 2.3 CPU Structure

The `CPU` struct is the core of the simulator — it can be thought of as the brain of the program:

```c
typedef struct {
    MemoryHandler *memory_handler;
    HashMap       *context;
    HashMap       *constant_pool;
} CPU;
```

- `memory_handler` manages all memory segments.
- `context` stores CPU registers and state (AX, BX, CX, DX, IP, ZF, SF, SP, BP, ES).
- `constant_pool` holds constant values used during execution.

---

### 2.4 Instruction Representation

Instructions are represented as:

```c
typedef struct {
    char *mnemonic;
    char *operand1;
    char *operand2;
} Instruction;
```

This structure holds the instruction name (e.g., `MOV`, `ADD`, `JMP`) and up to two operands.

---

### 2.5 Parser Result

Parsing an assembly source file produces:

```c
typedef struct {
    Instruction **data_instructions;   // List of data declarations
    int           data_count;
    Instruction **code_instructions;   // List of executable instructions
    int           code_count;
    HashMap      *labels;              // Label-to-line mapping
    HashMap      *memory_locations;    // Variable-to-address mapping
} ParserResult;
```

It contains both the data and code instructions, as well as the label and memory location tables built during parsing.

---

## 3. Code Organization

### 3.1 File Layout

The code is split into focused modules, each with a header (`.h`) and an implementation (`.c`) file:

| File | Description |
|------|-------------|
| `bib.h` | Shared definitions used across all modules |
| `hashmap.c/h` | Hash map implementation |
| `memory.c/h` | Segmented memory management |
| `cpu.c/h` | CPU structure and register management |
| `parser.c/h` | Assembly source file parser |
| `codereader.c/h` | Instruction fetch and execution |
| `stacksegment.c/h` | Stack push/pop operations |
| `test.c` | Unit tests and integration tests |
| `Makefile` | Build system |

### 3.2 Module Dependencies

The modules are layered as follows:

1. `bib.h` — used by all modules
2. `memory.h` — uses `bib.h`
3. `parser.h` — uses `bib.h` and `memory.h`
4. `cpu.h` — uses `bib.h`, `memory.h`, and `parser.h`
5. `codereader.h` — uses `bib.h`, `memory.h`, and `cpu.h`
6. `stacksegment.h` — uses `bib.h`, `memory.h`, `parser.h`, and `cpu.h`

### 3.3 Execution Flow

The main execution flow of the simulator follows these steps:

1. Create the CPU with a given total memory size
2. Parse the assembly source file
3. Allocate memory segments for data and code
4. Execute instructions one by one until the end of the program or a `HALT` instruction
5. Free all allocated memory

---

## 4. Key Algorithms

### 4.1 Memory Allocation Strategies

The core of the memory subsystem is the free-list management. Three strategies are implemented for choosing where to place new data:

1. **First-Fit (strategy 0):** Returns the first free segment large enough to hold the requested size.
2. **Best-Fit (strategy 1):** Returns the smallest free segment that is large enough, minimizing wasted space.
3. **Worst-Fit (strategy 2):** Returns the largest available free segment.

These are implemented in `find_free_address_strategy`:

```c
int find_free_address_strategy(MemoryHandler *handler, int size, int strategy) {
    /* ... */
}
```

---

### 4.2 Addressing Mode Resolution

The simulator supports five ways to access data:

1. **Immediate:** A literal numeric value (e.g., `42`)
2. **Register:** A CPU register (e.g., `AX`)
3. **Direct memory:** A fixed memory address (e.g., `[10]`)
4. **Register indirect:** The address stored in a register (e.g., `[AX]`)
5. **Segment override:** An explicit segment prefix (e.g., `[DS:AX]`)

The `resolve_addressing` function tries each mode in order:

```c
void *resolve_addressing(CPU *cpu, const char *operand) {
    void *v = immediate_addressing(cpu, operand);
    if (v != NULL) return v;

    v = register_addressing(cpu, operand);
    if (v != NULL) return v;

    v = memory_direct_addressing(cpu, operand);
    if (v != NULL) return v;

    v = register_indirect_addressing(cpu, operand);
    if (v != NULL) return v;

    v = segment_override_addressing(cpu, operand);
    if (v != NULL) return v;

    return NULL;
}
```

---

### 4.3 Instruction Dispatch

The `handle_instruction` function dispatches to the appropriate handler based on the instruction mnemonic:

```c
int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest) {
    if      (strcmp(instr->mnemonic, "MOV")   == 0) handle_MOV(cpu, src, dest);
    else if (strcmp(instr->mnemonic, "ADD")   == 0) handle_add(src, dest);
    else if (strcmp(instr->mnemonic, "CMP")   == 0) handle_cmp(cpu, src, dest);
    else if (strcmp(instr->mnemonic, "JMP")   == 0) handle_jmp(cpu, src);
    else if (strcmp(instr->mnemonic, "JZ")    == 0) handle_jz(cpu, src);
    else if (strcmp(instr->mnemonic, "JNZ")   == 0) handle_jnz(cpu, src);
    else if (strcmp(instr->mnemonic, "HALT")  == 0) handle_halt(cpu);
    else if (strcmp(instr->mnemonic, "PUSH")  == 0) handle_push(cpu, src);
    else if (strcmp(instr->mnemonic, "POP")   == 0) handle_pop(cpu, dest);
    else if (strcmp(instr->mnemonic, "ALLOC") == 0) handle_alloc(cpu);
    else if (strcmp(instr->mnemonic, "FREE")  == 0) handle_free(cpu);
    else {
        printf("Unrecognized instruction: %s\n", instr->mnemonic);
        return 0;
    }
    return 1;
}
```

---

### 4.4 Stack Management

The stack is a dedicated `SS` segment created at CPU startup. It grows downward (toward lower addresses), managed via the SP (stack pointer) register.

```c
int push_value(CPU *cpu, int value) {
    /* ... */
    int offset = *sp - ss->start;
    ((int *)cpu->memory_handler->memory)[offset] = value;
    (*sp)--;
    return 0;
}

int pop_value(CPU *cpu, int *dest) {
    /* ... */
    (*sp)++;
    int offset = *sp - ss->start;
    *dest = ((int *)cpu->memory_handler->memory)[offset];
    return 0;
}
```

---

## 5. Tests & Validation

### 5.1 Unit Tests

`test.c` contains dedicated test functions for each subsystem:

1. `test_hashmap()` — tests creation, insertion, lookup, and deletion (including collision handling)
2. `test_memory()` — tests segment creation, the three allocation strategies, and data storage/retrieval
3. `test_cpu()` — tests CPU initialization and basic register operations
4. `test_addressing()` — tests all five addressing modes

### 5.2 Integration Tests

`test_integration()` verifies that all components work correctly together:

1. CPU creation with a given memory size
2. Register read/write operations
3. ES segment allocation and use
4. Data storage and retrieval across segments

### 5.3 Stack Tests

Stack-specific tests are included in `test_addressing()`:

1. Verification of SP and BP register initialization
2. Modification of stack pointer registers
3. Simulation of PUSH and POP operations

### 5.4 Sample Assembly Program

`test.txt` contains a minimal program that loads a value into a register, adds another value, and loops:

```asm
.DATA
x   DW 42
arr DB 20,21,22,23
y   DB 10

.CODE
start: MOV AX,x
loop:  ADD AX,y
       JMP loop
```

This exercises parsing, segment allocation, and instruction execution end-to-end.

---

## 6. Performance Analysis

### 6.1 Memory Allocation Strategies

Each strategy involves trade-offs:

- **First-Fit:** Fast (stops at the first match), but can produce many small unusable gaps over time.
- **Best-Fit:** Minimizes wasted space, but requires scanning the entire free list, making it slower.
- **Worst-Fit:** Leaves larger remaining free blocks after allocation, which may benefit future large allocations — but can also fragment memory in different ways.

### 6.2 Areas for Improvement

Several parts of the simulator could be optimized or extended:

1. **Hash map:** The current linear probing approach can degrade with many collisions. Chaining (linked lists per bucket) or a better hash function could improve performance.
2. **Memory management:** The free list is a simple linked list; a more efficient structure (e.g., a sorted tree or buddy system) could speed up allocation searches.
3. **Instruction dispatch:** String comparison for every instruction is inefficient. Mapping mnemonics to enums or using a lookup table/switch statement would be faster.
4. **Parser:** The current parser is straightforward and functional, but could be extended to support more complex assembly constructs (nested expressions, more data types, etc.).

---

## 7. Conclusion

### 7.1 Features Implemented

The CPU simulator successfully implements:

1. Segmented memory management with three allocation strategies
2. A core instruction set: `MOV`, `ADD`, `CMP`, `JMP`, `JZ`, `JNZ`, `HALT`, `PUSH`, `POP`, `ALLOC`, `FREE`
3. Five addressing modes
4. General-purpose registers (AX, BX, CX, DX) and control registers (IP, ZF, SF, SP, BP, ES)
5. A stack segment growing downward
6. An assembly parser for `.DATA` / `.CODE` programs

### 7.2 Current Limitations

Despite its breadth, the simulator has some limitations:

1. The instruction set is small compared to a real CPU
2. Data types are limited to integers; no support for floats or strings
3. Error handling is minimal — the parser does not report helpful diagnostics
4. The interface is command-line only, with no interactive debugger

### 7.3 Possible Improvements

Future work could include:

1. Additional instructions (bitwise operations, multiplication, division, modulo)
2. Broader data type support (floating-point, characters)
3. A more robust parser capable of handling complex programs
4. A graphical interface to visualize CPU and memory state during execution
5. A step-by-step debugger
6. Interrupt support to simulate operating system interactions

Overall, this CPU simulator provides a solid educational foundation for understanding how a processor works: memory segmentation, the fetch-execute cycle, addressing modes, and memory allocation algorithms are all demonstrated in a working system.
