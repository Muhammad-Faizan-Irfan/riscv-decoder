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

decoded_instr_t decode_instruction(uint16_t instruction){
    decoded_instr_t decoded;
    memset(&decoded, 0, sizeof(decoded_instr_t));
    decoded.instr = instruction;
    decoded.opcode = get_opcode(instruction);

    decoded.rd = EXTRACT_BITS(instruction, 7, 11);
    decoded.funct3 = EXTRACT_BITS(instruction, 12, 14);
    decoded.rs1 = EXTRACT_BITS(instruction, 15, 19);
    decoded.rs2 = EXTRACT_BITS(instruction, 20, 24);
    decoded.funct7 = EXTRACT_BITS(instruction, 25, 31);

    switch ((opcode_t)decoded.opcode){
        case OP_R_TYPE:
            decoded.imm = 0; // R-type instructions do not have an immediate value
            switch(decoded.funct3){
                case 0x0:
                    if(decoded.funct7 == 0x00){
                        strncpy(decoded.mnemonic, "add", MAX_MNEMONIC_LEN - 1);
                    } else if(decoded.funct7 == 0x20){
                        strncpy(decoded.mnemonic, "sub", MAX_MNEMONIC_LEN - 1);
                    }
                    break;
                case 0x1:
                    strncpy(decoded.mnemonic, "sll", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x2:
                    strncpy(decoded.mnemonic, "slt", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x3:
                    strncpy(decoded.mnemonic, "sltu", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x4:
                    strncpy(decoded.mnemonic, "xor", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x5:
                    if(decoded.funct7 == 0x00){
                        strncpy(decoded.mnemonic, "srl", MAX_MNEMONIC_LEN - 1);
                    } else if(decoded.funct7 == 0x20){
                        strncpy(decoded.mnemonic, "sra", MAX_MNEMONIC_LEN - 1);
                    }
                    break;
                case 0x6:
                    strncpy(decoded.mnemonic, "or", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x7:
                    strncpy(decoded.mnemonic, "and", MAX_MNEMONIC_LEN - 1);
                    break;
                default:
                    strncpy(decoded.mnemonic, "UNKNOWN", MAX_MNEMONIC_LEN - 1);
                    break;
            }
            break;
            
        case OP_I_ARI_TYPE:
            decoded.imm = get_imm_i(instruction);
            switch(decoded.funct3){
                case 0x0:
                    strncpy(decoded.mnemonic, "addi", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x1:
                    strncpy(decoded.mnemonic, "slli", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x2:
                    strncpy(decoded.mnemonic, "slti", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x3:
                    strncpy(decoded.mnemonic, "sltiu", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x4:
                    strncpy(decoded.mnemonic, "xori", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x5:
                    if(decoded.funct7 == 0x00){
                        strncpy(decoded.mnemonic, "srli", MAX_MNEMONIC_LEN - 1);
                    } else if(decoded.funct7 == 0x20){
                        strncpy(decoded.mnemonic, "srai", MAX_MNEMONIC_LEN - 1);
                    }
                    break;
                case 0x6:
                    strncpy(decoded.mnemonic, "ori", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x7:
                    strncpy(decoded.mnemonic, "andi", MAX_MNEMONIC_LEN - 1);
                    break;
                default:
                    strncpy(decoded.mnemonic, "UNKNOWN", MAX_MNEMONIC_LEN - 1);
                    break;
            }
            break;
        case OP_I_LOAD_TYPE:
            decoded.imm = get_imm_i(instruction);
            switch(decoded.funct3){
                case 0x0:
                    strncpy(decoded.mnemonic, "lb", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x1:
                    strncpy(decoded.mnemonic, "lh", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x2:
                    strncpy(decoded.mnemonic, "lw", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x4:
                    strncpy(decoded.mnemonic, "lbu", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x5:
                    strncpy(decoded.mnemonic, "lhu", MAX_MNEMONIC_LEN - 1);
                    break;
                default:
                    strncpy(decoded.mnemonic, "UNKNOWN", MAX_MNEMONIC_LEN - 1);
                    break;
            }
            break;

         case OP_S_TYPE:
            decoded.imm = get_imm_s(instruction);
            switch(decoded.funct3){
                case 0x0:
                    strncpy(decoded.mnemonic, "sb", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x1:
                    strncpy(decoded.mnemonic, "sh", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x2:
                    strncpy(decoded.mnemonic, "sw", MAX_MNEMONIC_LEN - 1);
                    break;
                default:
                    strncpy(decoded.mnemonic, "UNKNOWN", MAX_MNEMONIC_LEN - 1);
                    break;
            }
            break;
        case OP_B_TYPE:
            decoded.imm = get_imm_b(instruction);
            switch(decoded.funct3){
                case 0x0:
                    strncpy(decoded.mnemonic, "beq", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x1:
                    strncpy(decoded.mnemonic, "bne", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x4:
                    strncpy(decoded.mnemonic, "blt", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x5:
                    strncpy(decoded.mnemonic, "bge", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x6:
                    strncpy(decoded.mnemonic, "bltu", MAX_MNEMONIC_LEN - 1);
                    break;
                case 0x7:
                    strncpy(decoded.mnemonic, "bgeu", MAX_MNEMONIC_LEN - 1);
                    break;
                default:
                    strncpy(decoded.mnemonic, "UNKNOWN", MAX_MNEMONIC_LEN - 1);
                    break;
            }
            break;

        case OP_U_LUI_TYPE:
            decoded.imm = get_imm_u(instruction);
            strncpy(decoded.mnemonic, "lui", MAX_MNEMONIC_LEN - 1);
            break;
        case OP_U_AUIPC_TYPE:
            decoded.imm = get_imm_u(instruction);
            strncpy(decoded.mnemonic, "auipc", MAX_MNEMONIC_LEN - 1);
            break;
        case OP_J_JAL_TYPE:
            decoded.imm = get_imm_j(instruction);
            strncpy(decoded.mnemonic, "jal", MAX_MNEMONIC_LEN - 1);
            break;
        case OP_I_JALR_TYPE:
            decoded.imm = get_imm_i(instruction);
            strncpy(decoded.mnemonic, "jalr", MAX_MNEMONIC_LEN - 1);
            break;
        default:
            strncpy(decoded.mnemonic, "UNKNOWN", MAX_MNEMONIC_LEN - 1);
            break;    
    }

    return decoded;
}
