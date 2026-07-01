# RISC-V RV32I Instruction Decoder

A command-line tool that reads a hex file containing RISC-V RV32I machine code, decodes each instruction, and prints human-readable assembly. Built as part of MEDS Module 2 — C Language for Hardware Engineers, Summer Training Programme 2026.

---

## Project Structure

```
riscv-decoder/
├── Makefile
├── README.md
├── include/
│   ├── common.h       # Shared macros, types, constants
│   ├── decoder.h      # Decoder structs, enums, function prototype
│   └── memory.h       # Memory loader function prototype
├── src/
│   ├── main.c         # Entry point, CLI parsing, output formatting
│   ├── decoder.c      # Instruction decode logic
│   └── memory.c       # Hex file loading
└── test/
    └── programs/
        ├── r_type.hex     # R-type instruction test cases
        ├── i_type.hex     # I-type instruction test cases
        ├── branch.hex     # Branch instruction test cases
        └── mixed.hex      # Mixed program 
```

---

## Prerequisites

- GCC (gcc) with C11 support
- GNU Make
- Linux / WSL / macOS terminal
- Valgrind (optional, for memory checking)

---

## Build Instructions

### Standard build
```bash
make
```
Compiles all source files with `-Wall -Wextra -std=c11 -g`. Output binary is placed at `bin/riscv-decoder`.

### Debug build
```bash
make debug
```
Adds `-DDEBUG -O0`. Enables any `#ifdef DEBUG` logging in the code.

### Release build
```bash
make release
```
Adds `-O2 -DNDEBUG` for an optimized production binary.

### Clean build artifacts
```bash
make clean
```
Removes the `build/` and `bin/` directories entirely.

---

## Usage

```bash
./bin/riscv-decoder <hex_file>
```

### Example
```bash
./bin/riscv-decoder test/programs/mixed.hex
```

The hex file must contain one 32-bit instruction per line, written as 8 hex digits (no `0x` prefix).

### Example
```hex
004000EF
FE209CE3
0000A103
```

### Quick test with Make
```bash
make test
```
Runs the decoder against `test/programs/mixed.hex` automatically.

### Memory leak check
```bash
make valgrind
```
Runs the decoder under Valgrind with full leak checking.

### Show help
```bash
make help
```
Show all the targets of make

---

## Sample Output

```
RISC-V RV32I Instruction Decoder
================================
Loaded 8 instructions from test/programs/mixed.hex

Addr         Hex        Assembly
---------- ---------- -------------------------
0x00000000 00500113   ADDI     x2, x0, 5
0x00000004 00A00193   ADDI     x3, x0, 10
0x00000008 003100B3   ADD      x1, x2, x3
0x0000000C 40310133   SUB      x2, x2, x3
0x00000010 0020A023   SW       x1, x2, 0
0x00000014 0000A103   LW       x2, x1, 0
0x00000018 FE209CE3   BNE      x1, x2, -8
0x0000001C 004000EF   JAL      x1, 4

Decoded 8 instructions (8 valid, 0 unknown)
```

---

## Supported Instructions

| Type   | Instructions |
|--------|-------------|
| R-type | ADD, SUB, AND, OR, XOR, SLL, SRL, SRA, SLT, SLTU |
| I-type (arithmetic) | ADDI, ANDI, ORI, XORI, SLTI, SLTIU, SLLI, SRLI, SRAI |
| I-type (load) | LB, LH, LW, LBU, LHU |
| S-type (store) | SB, SH, SW |
| B-type (branch) | BEQ, BNE, BLT, BGE, BLTU, BGEU |
| U-type | LUI, AUIPC |
| J-type | JAL |
| I-type (jump) | JALR |

Unknown or malformed instructions print `UNKNOWN` and do not crash the decoder.

---
