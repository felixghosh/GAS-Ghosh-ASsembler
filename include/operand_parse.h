#ifndef OP_PARSE_H
#define OP_PARSE_H


void read_one_operand(const char *line, unsigned int offset, char *op1);
void read_two_operands(const char *line, unsigned int offset, char *op1, char *op2);
void read_three_operands(const char *line, unsigned int offset, char *op1, char *op2, char *op3);

#endif