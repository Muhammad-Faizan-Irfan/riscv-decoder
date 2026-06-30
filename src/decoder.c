#include "decoder.h"
#include <stdio.h>
#include <string.h>

static uint16_t get_opcode(uint16_t instruction) {
    return instruction & OPCODE_MASK;
}

static int16_t get_imm_i(uint16_t instruction) {
    int16_t imm = EXTRACT_BITS(instruction, 20, 31);
    if (imm & 0x800) { // Check if the sign bit is set
        imm |= 0xFFFFF000; // Sign-extend to 32 bits   
    }
    return imm;
}

static int16_t get_imm_s(uint16_t instruction) {
    int16_t imm = (EXTRACT_BITS(instruction, 7, 11) | (EXTRACT_BITS(instruction, 25, 31) << 5));
    if (imm & 0x800) { // Check if the sign bit is set
        imm |= 0xFFFFF000; // Sign-extend to 32 bits
    }
    return imm;
}

static int16_t get_imm_b(uint16_t instruction) {
    int16_t imm = (EXTRACT_BITS(instruction, 8, 11) << 1) |
                  (EXTRACT_BITS(instruction, 25, 30) << 5) |
                  (EXTRACT_BITS(instruction, 7, 7) << 11) |
                  (EXTRACT_BITS(instruction, 31, 31) << 12);
    if (imm & 0x1000) { // Check if the sign bit is set
        imm |= 0xFFFFE000; // Sign-extend to 32 bits
    }
    return imm;
}

static int16_t get_imm_u(uint16_t instruction) {
    return (int16_t)(EXTRACT_BITS(instruction, 12, 31) << 12);
}

static int16_t get_imm_j(uint16_t instruction) {
    int16_t imm = (EXTRACT_BITS(instruction, 21, 30) << 1) |
                  (EXTRACT_BITS(instruction, 20, 20) << 11) |
                  (EXTRACT_BITS(instruction, 12, 19) << 12) |
                  (EXTRACT_BITS(instruction, 31, 31) << 20);
    if (imm & 0x100000) { // Check if the sign bit is set
        imm |= 0xFFE00000; // Sign-extend to 32 bits
    }
    return imm;
}