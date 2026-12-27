#include "operand_parse.h"

void read_one_operand(const char *line, unsigned int offset, char *op1) {
    unsigned int i = 0;
    while(line[++offset] != '\0')
        op1[i++] = line[offset];
}

void read_two_operands(const char *line, unsigned int offset, char *op1, char *op2) {
    unsigned int i = 0;
    while(line[++offset] != ' ')
        op1[i++] = line[offset];
    
    i = 0;
    while(line[++offset] != '\0')
        op2[i++] = line[offset];
}

void read_three_operands(const char *line, unsigned int offset, char *op1, char *op2, char *op3) {
    unsigned int i = 0;
    while(line[++offset] != ' ')
        op1[i++] = line[offset];
    i = 0;
    while(line[++offset] != ' ')
        op2[i++] = line[offset];
    i = 0;
    while(line[++offset] != '\0')
        op3[i++] = line[offset];
}