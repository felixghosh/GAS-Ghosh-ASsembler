#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <gcl_treeset.h>
#include <gcl_mem.h>

#include "gas.h"

void initialize(tree_set_t** symb_table_set, symb_table_entry_t** symb_table_arr, uint64_t* len_symb_table_arr, uint64_t* num_symb_table_arr_entries) {
    *symb_table_set = new_tree_set(NULL, NULL);
    print_tree_set(*symb_table_set, "%s");
    
    *len_symb_table_arr = 100;
    *num_symb_table_arr_entries = 0;
    *symb_table_arr = (symb_table_entry_t*) checked_malloc(sizeof (symb_table_entry_t) * *len_symb_table_arr);
}
void run_prepass() {

}
void run_mainpass() {
    
}
void cleanup(tree_set_t* symb_table_set, symb_table_entry_t* symb_table_arr) {
    free_tree_set(symb_table_set);
    checked_free(symb_table_arr);
    check_allocations();
}

int main(int argc, char *argv[]) {
    
    //Arg parsing
    if(argc != 2) {
        fprintf(stderr, "Usage: gas <filename>\n");
        exit(EXIT_FAILURE);
    }

    char* src_filename = argv[1];
    FILE* src_file;
    if((src_file = fopen(src_filename, "r")) == NULL) {
        fprintf(stderr, "ERROR: Could not read src file %s! %s\n", src_filename, strerror(errno));
        exit(EXIT_FAILURE);
    }
    
    //Pass persistant variables
    tree_set_t* symb_table_set;                                 //Set for mapping symbol strings to addresses 
    symb_table_entry_t *symb_table_arr;                         //Array for holding symb_table entries
    uint64_t len_symb_table_arr, num_symb_table_arr_entries;    //Max and current length of array of symb_table entries

    initialize(&symb_table_set, &symb_table_arr, &len_symb_table_arr, &num_symb_table_arr_entries);

    run_prepass();

    run_mainpass();

    cleanup(symb_table_set, symb_table_arr);

    return(EXIT_SUCCESS);
}
