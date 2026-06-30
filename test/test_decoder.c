// test/test_decoder.c
#include "decoder.h"
#include <stdio.h>
#include <assert.h>

static int pass = 0, fail = 0;

#define CHECK(cond, msg) \
    do { if (cond) { printf("PASS: %s\n", msg); pass++; } \
         else      { printf("FAIL: %s\n", msg); fail++; } } while(0)

int main(void) {
    decoded_instr_t d;

    // Test ADD x4, x5, x10 (0x00A28233)
    d = decode_instruction(0x00A28233);
    CHECK(d.opcode == 0x33,  "R-type opcode");
    CHECK(d.rd     == 4,     "ADD rd=x4");
    CHECK(d.rs1    == 5,     "ADD rs1=x5");
    CHECK(d.rs2    == 10,    "ADD rs2=x10");
    CHECK(d.funct3 == 0,     "ADD funct3");
    CHECK(d.funct7 == 0,     "ADD funct7");

    // Test ADDI x2, x0, 5 (0x00500113)
    d = decode_instruction(0x00500113);
    CHECK(d.opcode == 0x13,  "I-type opcode");
    CHECK(d.rd     == 2,     "ADDI rd=x2");
    CHECK(d.imm    == 5,     "ADDI imm=5");

    // Test sign extension: ADDI x3, x1, -1 (0xFFF08193)
    d = decode_instruction(0xFFF08193);
    CHECK(d.imm    == -1,    "Sign-extend imm=-1");

    // Test unknown instruction
    d = decode_instruction(0xDEADBEEF);
    CHECK(d.opcode == 0,     "Unknown → opcode cleared");

    printf("\nResults: %d passed, %d failed\n", pass, fail);
    return (fail == 0) ? 0 : 1;
}
