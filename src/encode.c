#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <gcl_colors.h>

#include "encode.h"
#include "operand_parse.h"

uint8_t encode_register_operand(const char *op, uint16_t line_num) {
    if(op[0] != 'r') {
        fprintf(stderr, "(line: %u) %sERROR%s: operand '%s' must be a register!\n", line_num, GCL_RED, GCL_END, op);
        exit(EXIT_FAILURE);
    }

    int op_int = atoi(op+1);

    //check register has legal value
    if(op_int > 15) {
        fprintf(stderr, "(line: %u) %sERROR%s: operand '%s' larger than maximum register value of 15!\n", line_num, GCL_RED, GCL_END, op);
        exit(EXIT_FAILURE);
    }

    uint8_t ret = (uint8_t)op_int;
    return ret;
}

uint8_t encode_immediate_operand(const char *op, uint16_t line_num, bool is_4bit, bool is_signed) {
    int op_int = atoi(op);

    if(        is_4bit &&  is_signed) {
        if(op_int > 7) {
            fprintf(stderr, "(line: %u) %sERROR%s: operand '%s' is larger than the maximum value of 7 for a signed 4-bit value!\n", line_num, GCL_RED, GCL_END, op);
            exit(EXIT_FAILURE);
        } else if(op_int < -8) {
            fprintf(stderr, "(line: %u) %sERROR%s: operand '%s' is smaller than the minimum value of -8 for a signed 4-bit value!\n", line_num, GCL_RED, GCL_END, op);
            exit(EXIT_FAILURE);
        }
    } else if(!is_4bit &&  is_signed) {
        if(op_int > 127) {
            fprintf(stderr, "(line: %u) %sERROR%s: operand '%s' is larger than the maximum value of 127 for a signed 8-bit value!\n", line_num, GCL_RED, GCL_END, op);
            exit(EXIT_FAILURE);
        } else if(op_int < -128) {
            fprintf(stderr, "(line: %u) %sERROR%s: operand '%s' is smaller than the minimum value of -128 for a signed 4-bit value!\n", line_num, GCL_RED, GCL_END, op);
            exit(EXIT_FAILURE);
        }
    } else if( is_4bit && !is_signed) {
        if(op_int > 15) {
            fprintf(stderr, "(line: %u) %sERROR%s: operand '%s' is larger than the maximum value of 15 for an unsigned 8-bit value!\n", line_num, GCL_RED, GCL_END, op);
            exit(EXIT_FAILURE);
        } else if(op_int < 0) {
            fprintf(stderr, "(line: %u) %sERROR%s: operand '%s' is smaller than the minimum value of 0 for an unsigned 4-bit value!\n", line_num, GCL_RED, GCL_END, op);
            exit(EXIT_FAILURE);
        }
    } else if(!is_4bit && !is_signed) {
        if(op_int > 255) {
            fprintf(stderr, "(line: %u) %sERROR%s: operand '%s' is larger than the maximum value of 255 for an unsigned 8-bit value!\n", line_num, GCL_RED, GCL_END, op);
            exit(EXIT_FAILURE);
        } else if(op_int < 0) {
            fprintf(stderr, "(line: %u) %sERROR%s: operand '%s' is smaller than the minimum value of 0 for an unsigned 4-bit value!\n", line_num, GCL_RED, GCL_END, op);
            exit(EXIT_FAILURE);
        }
    }

    uint8_t ret = (uint8_t)op_int;
    return ret;
}

uint16_t encode_a_type_instruction(const line_t *line, uint8_t opcode, unsigned int opcode_offset) {
    uint16_t bytes = 0;
    char op1[MAX_OPERAND_LEN+1] = {0};
    char op2[MAX_OPERAND_LEN+1] = {0};
    char op3[MAX_OPERAND_LEN+1] = {0};

    
    read_three_operands(line->line, opcode_offset, op1, op2, op3);
    uint8_t op1_encoded = encode_register_operand(op1, line->line_num);
    uint8_t op2_encoded = encode_register_operand(op2, line->line_num);
    uint8_t op3_encoded = encode_register_operand(op3, line->line_num);

    bytes |= (uint16_t) ((opcode      << 12) & 0xF000);
    bytes |= (uint16_t) ((op1_encoded << 8)  & 0x0F00);
    bytes |= (uint16_t) ((op2_encoded << 4)  & 0x00F0);
    bytes |= (uint16_t) ( op3_encoded        & 0x000F);
    return bytes;
}

uint16_t encode_b_type_instruction(const line_t *line, uint8_t opcode, unsigned int opcode_offset) {
    uint16_t bytes = 0;
    char op1[MAX_OPERAND_LEN+1] = {0};
    char op2[MAX_OPERAND_LEN+1] = {0};
    char op3[MAX_OPERAND_LEN+1] = {0};

    
    read_three_operands(line->line, opcode_offset, op1, op2, op3);
    uint8_t op1_encoded = encode_register_operand(op1, line->line_num);
    uint8_t op2_encoded = encode_register_operand(op2, line->line_num);
    uint8_t op3_encoded = encode_immediate_operand(op3, line->line_num, true, false);
    if(op3_encoded > 15) {
        fprintf(stderr, "(line: %u) %sERROR%s: operand '%u' larger than maximum immediate value of 15!\n", line->line_num, GCL_RED, GCL_END, op3_encoded);
        exit(EXIT_FAILURE);
    }

    bytes |= (uint16_t) ((opcode      << 12) & 0xF000);
    bytes |= (uint16_t) ((op1_encoded << 8)  & 0x0F00);
    bytes |= (uint16_t) ((op2_encoded << 4)  & 0x00F0);
    bytes |= (uint16_t) ( op3_encoded        & 0x000F);
    return bytes;
}

uint16_t encode_c_type_instruction(const line_t *line, uint8_t opcode, unsigned int opcode_offset, bool signed_immediate) {
    uint16_t bytes = 0;
    char op1[MAX_OPERAND_LEN+1] = {0};
    char op2[MAX_OPERAND_LEN+1] = {0};

    
    read_two_operands(line->line, opcode_offset, op1, op2);
    uint8_t op1_encoded = encode_register_operand(op1, line->line_num);
    uint8_t op2_encoded = encode_immediate_operand(op2, line->line_num, false, signed_immediate);

    bytes |= (uint16_t) ((opcode      << 12) & 0xF000);
    bytes |= (uint16_t) ((op1_encoded << 8)  & 0x0F00);
    bytes |= (uint16_t)  (op2_encoded        & 0x00FF);
    return bytes;
}

uint16_t encode_d_type_instruction(const line_t *line, uint8_t opcode, unsigned int opcode_offset) {
    uint16_t bytes = 0;
    char op1[MAX_OPERAND_LEN+1] = {0};

    
    read_one_operand(line->line, opcode_offset, op1);
    uint8_t op1_encoded = encode_register_operand(op1, line->line_num);

    bytes |= (uint16_t) ((opcode      << 12) & 0xF000);
    bytes |= (uint16_t) ((op1_encoded << 8)  & 0x0F00);
    return bytes;
}

uint16_t encode_e_type_instruction(uint8_t opcode) {
    uint16_t bytes = 0;

    bytes |= (uint16_t) ((opcode      << 12) & 0xF000);
    return bytes;
}
