#include "common.h"
#include "decoder.h"
#include "memory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_instruction(uint16_t addr, decoded_instr_t *d);

int main(int argc, char *argv[]) {
    if (argc < 2){
        fprintf(stderr, "Usage: %s <Hex_file>\n", argv[0]);
        return 1;
    }

    uint8_t *memory = calloc(MEM_SIZE, sizeof(uint8_t));
    if (!memory) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }

    int count = load_hex_file(argv[1], memory, MEM_SIZE);
    if (count < 0) {
        fprintf(stderr, "Failed to load hex file\n");
        free(memory);
        return 1;
    }

    printf("RISC-V RV32I Instruction Decoder\n");
    printf("================================\n");
    printf("Loaded %d instructions from %s\n\n", count, argv[1]);
    printf("%-10s %-10s %s\n", "Addr", "Hex", "Assembly");
    printf("---------- ---------- -------------------------\n");

    int unknown = 0;
    for (int i = 0; i < count; i++) {
        uint16_t addr = i * 4;
        uint16_t word = memory[addr] | (memory[addr + 1] << 8) | (memory[addr + 2] << 16) | (memory[addr + 3] << 24);
        decoded_instr_t d = decode_instruction(word);
        if (strcmp(d.mnemonic, "UNKNOWN") == 0) unknown++;
        print_instruction(addr, &d);
    }

    printf("\nDecoded %d instructions (%d valid, %d unknown)\n",
           count, count - unknown, unknown);

    free(memory);
    memory = NULL;
    return 0;
}

static void print_instruction(uint16_t addr, decoded_instr_t *d){
    switch (d->opcode)
    {
  
    }
}
