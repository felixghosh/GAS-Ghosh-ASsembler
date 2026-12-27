#ifndef GAS_H
#define GAS_H

#include <stdint.h>

#define MAX_LABEL_LEN 256
#define MAX_LINE_LEN 1024
#define MAX_OPCODE_LEN 10
#define MAX_OPERAND_LEN 6 // minus sign + 32768
#define MAX_LITERAL_WIDTH 5 //largest 16b number has 5 digits

typedef struct symb_table_entry {
    char        label[MAX_LABEL_LEN];
    uint16_t    addr;
} symb_table_entry_t;

typedef struct line {
    char line[MAX_LINE_LEN];
    uint16_t line_num;
} line_t;


#endif