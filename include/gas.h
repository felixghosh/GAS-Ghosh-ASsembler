#ifndef GAS_H
#define GAS_H

#include <stdint.h>

#define MAX_LABLE_LEN 256

typedef struct symb_table_entry {
    char        label[MAX_LABLE_LEN];
    uint16_t    addr;
} symb_table_entry_t;


#endif