# DESIGN.md — RISC-V RV32I Instruction Decoder

Design decisions, architecture overview, and key implementation notes for the MEDS Module 2 Grand Assignment.

---

## Architecture Overview

The project is split into three independent modules, each with its own `.c` and `.h` file, plus a shared constants header:

```
common.h   →  shared macros, constants, fixed-width types
memory.c   →  loads a hex file into a byte array 
decoder.c  →  decodes a single uint16_t instruction into decoded_instr_t
main.c     →  ties everything together: CLI, loop, formatted output
```

This separation means the decoder can be tested independently of the file loader, and the file loader can be reused by a future simulator without touching decode logic.

---

## Key Data Structures

### `decoded_instr_t` (decoder.h)

```c
typedef struct {
    uint16_t instr;               // Original raw 32-bit instruction
    uint16_t opcode;              // Bits [6:0]
    uint16_t rd;                  // Bits [11:7]
    uint16_t funct3;              // Bits [14:12]
    uint16_t rs1;                 // Bits [19:15]
    uint16_t rs2;                 // Bits [24:20]
    uint16_t funct7;              // Bits [31:25]
    int16_t  imm;                 // Sign-extended immediate (type-specific)
    char     mnemonic[16];        // Human-readable name e.g. "addi"
} decoded_instr_t;
```

All fields are populated on every call to `decode_instruction()`. Fields that do not apply to a given instruction type (e.g. `rs2` for I-type, `imm` for R-type) are set to 0 by the initial `memset`. This avoids garbage values and makes the struct safe to inspect in a debugger at any point.

The `instr` field stores the original raw word so `main.c` can print the hex encoding without needing a separate variable.

### `opcode_t` (decoder.h)

```c
typedef enum {
    OP_R_TYPE       = 0x33,
    OP_I_ARI_TYPE   = 0x13,
    OP_I_LOAD_TYPE  = 0x03,
    OP_S_TYPE       = 0x23,
    OP_B_TYPE       = 0x63,
    OP_U_LUI_TYPE   = 0x37,
    OP_U_AUIPC_TYPE = 0x17,
    OP_J_JAL_TYPE   = 0x6F,
    OP_I_JALR_TYPE  = 0x67,
} opcode_t;
```

Using an enum instead of raw hex literals in `switch` statements makes the decode logic self-documenting. The compiler also warns if a new enum value is added but not handled.

---

## Bit Extraction

All field extraction goes through the `EXTRACT_BITS` macro defined in `common.h`:

```c
#define EXTRACT_BITS(value, start, end) \
    (((value) >> (start)) & ((1 << ((end) - (start) + 1)) - 1))
```

Arguments are `(value, start_bit, end_bit)` inclusive on both ends, matching the RISC-V spec notation `[end:start]`. For example, extracting the opcode (bits [6:0]):

```c
// Verilog:  opcode = instruction[6:0]
// C macro:  EXTRACT_BITS(instruction, 0, 6)
```

This one macro replaces all manual shift-and-mask patterns throughout the code and makes the intent immediately clear.

---

## Immediate Decoding — One Function Per Format

Each RISC-V immediate format scrambles bits differently. Rather than inlining the bit manipulation inside the main switch, five dedicated static helper functions handle this:

| Function       | Format  | Bit sources |
|----------------|---------|-------------|
| `get_imm_i()`  | I-type  | `[31:20]` → imm[11:0] |
| `get_imm_s()`  | S-type  | `[31:25]` → imm[11:5], `[11:7]` → imm[4:0] |
| `get_imm_b()`  | B-type  | `[31]` → imm[12], `[7]` → imm[11], `[30:25]` → imm[10:5], `[11:8]` → imm[4:1] |
| `get_imm_u()`  | U-type  | `[31:12]` → imm[31:12], lower 12 bits always zero |
| `get_imm_j()`  | J-type  | `[31]` → imm[20], `[19:12]` → imm[19:12], `[20]` → imm[11], `[30:21]` → imm[10:1] |

All five functions sign-extend their result to 32 bits by checking the sign bit and OR-ing in the upper mask if set. The result type is `int16_t` so the sign is preserved correctly when printed with `%d`.

Example — B-type immediate, which has the most scattered encoding:

```c
static int16_t get_imm_b(uint16_t instruction) {
    int16_t imm = (EXTRACT_BITS(instruction,  8, 11) << 1)   // imm[4:1]
                | (EXTRACT_BITS(instruction, 25, 30) << 5)   // imm[10:5]
                | (EXTRACT_BITS(instruction,  7,  7) << 11)  // imm[11]
                | (EXTRACT_BITS(instruction, 31, 31) << 12); // imm[12]
    if (imm & 0x1000)
        imm |= 0xFFFFE000;  // sign-extend from bit 12
    return imm;
}
```

Note that B-type and J-type immediates always have bit 0 = 0 (instructions are 4-byte aligned), which is why those bits are never stored in the encoding.

---

## Decode Flow

`decode_instruction()` in `decoder.c` follows this sequence on every call:

1. `memset` the output struct to zero — no stale fields.
2. Extract all common fields: `opcode`, `rd`, `funct3`, `rs1`, `rs2`, `funct7`.
3. `switch` on `opcode` → selects the instruction type.
4. Call the appropriate `get_imm_*()` helper for the immediate.
5. Inner `switch` on `funct3` (and `funct7` where needed) → writes the mnemonic string.
6. `default` in every switch writes `"UNKNOWN"` — the decoder never crashes on bad input.

The function returns `decoded_instr_t` by value. The struct is small (44 bytes) so the copy cost is negligible, and it avoids requiring the caller to manage an output pointer.

---

## Memory Loading (memory.c)

`load_hex_file()` reads the hex file line by line with `fgets`. Each line is parsed as a base-16 unsigned 32-bit integer with `strtoul(..., NULL, 16)`.

The word is stored in little-endian byte order — lowest byte at the lowest address — which matches the RISC-V convention and how `main.c`:

```c
// Store (memory.c)
memory[addr + 0] = (word >>  0) & 0xFF;
memory[addr + 1] = (word >>  8) & 0xFF;
memory[addr + 2] = (word >> 16) & 0xFF;
memory[addr + 3] = (word >> 24) & 0xFF;

```

Memory is allocated with `calloc` in `main.c` (zero-initialised) and freed before exit. Valgrind confirms zero leaks.

---

## Output Formatting (main.c)

`print_instruction()` switches on `d->opcode` to select the correct assembly syntax for each type:

| Type    | Format printed |
|---------|----------------|
| R-type  | `MNEMONIC xRD, xRS1, xRS2` |
| I-type arithmetic | `MNEMONIC xRD, xRS1, imm` |
| I-type load | `MNEMONIC xRD, imm(xRS1)` |
| S-type  | `MNEMONIC xRS2, imm(xRS1)` |
| B-type  | `MNEMONIC xRS1, xRS2, imm` |
| U-type  | `MNEMONIC xRD, imm` |
| J-type  | `MNEMONIC xRD, imm` |
| JALR    | `JALR xRD, xRS1, imm` |
| UNKNOWN | `UNKNOWN` |

---

## Constants 

All project-wide constants are defined in `common.h`:

| Constant | Value | Purpose |
|----------|-------|---------|
| `NUM_REGS` | 32 | Number of RISC-V general-purpose registers |
| `MEM_SIZE` | 65536 | Simulated memory size (64 KB) |
| `PC_START` | 0x00000000 | Default program counter start address |
| `OPCODE_MASK` | 0x7F | Mask for extracting bits [6:0] |
| `MAX_MNEMONIC_LEN` | 16 | Buffer size for mnemonic strings in the struct |

---

## Known Limitations

- SLLI/SRLI/SRAI immediates include the full 12-bit field (which contains the shift amount in [4:0] and the funct7 equivalent in [11:5]). The printed immediate is the full field, not just the shift amount.
- Only the base RV32I ISA is supported. No M, F, C, or Zicsr extensions.
- The decoder is stateless — it has no knowledge of PC value, so branch and JAL targets are printed as raw signed offsets, not resolved absolute addresses.


