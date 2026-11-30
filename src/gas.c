#include <stdio.h>
#include <stdlib.h>
#include <gcl_treeset.h>

#include "gas.h"

int main(int argc, char *argv[]) {
    printf("Hello, GAS!\n");
    tree_set_t* symb_table_set = new_tree_set(NULL, NULL);
    print_tree_set(symb_table_set, "%s");

    return(EXIT_SUCCESS);
}
