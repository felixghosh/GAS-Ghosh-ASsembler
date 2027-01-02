#ifndef ENCODE_H
#define ENCODE_H

#include <stdint.h>
#include <stdbool.h>

#include "gas.h"

uint8_t encode_register_operand(const char *op, uint16_t line_num);
uint8_t encode_immediate_operand(const char *op, uint16_t line_num,  bool is_4bit, bool is_signed);

uint16_t encode_a_type_instruction(const line_t *line, uint8_t opcode, unsigned int opcode_offset);
uint16_t encode_b_type_instruction(const line_t *line, uint8_t opcode, unsigned int opcode_offset);
uint16_t encode_c_type_instruction(const line_t *line, uint8_t opcode, unsigned int opcode_offset, bool signed_immediate);
uint16_t encode_d_type_instruction(const line_t *line, uint8_t opcode, unsigned int opcode_offset);
uint16_t encode_e_type_instruction(                    uint8_t opcode                            );

#endif