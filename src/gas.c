#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <gcl_treemap.h>
#include <gcl_mem.h>
#include <stdbool.h>

#include "gas.h"


//Pass persistant variables
tree_map_t* symb_table_map;                                 //Set for mapping symbol strings to addresses 
symb_table_entry_t *symb_table_arr;                         //Array for holding symb_table entries
unsigned int len_symb_table_arr, num_symb_table_arr_entries;    //Max and current length of array of symb_table entries
unsigned int len_lines_arr, num_lines;    //Max and current length of array of symb_table entries
line_t* lines_arr;

char* src_filename;
FILE* src_file;

void initialize() {
    symb_table_map = new_tree_map(NULL, NULL, (int(*)(void*, void*))(&strcmp));
    len_symb_table_arr = 1;
    num_symb_table_arr_entries = 0;
    symb_table_arr = (symb_table_entry_t*) checked_malloc(sizeof (symb_table_entry_t) * len_symb_table_arr);
    len_lines_arr = 1;
    num_lines = 0;
    lines_arr = (line_t*) checked_calloc(len_lines_arr, sizeof (line_t));
}
void run_prepass() {

    //--------PREPROCESSING--------

    // Get all lines, record line number,
    uint16_t line_number = 0;
    char line[MAX_LINE_LEN] = {0};
    while((fgets(line, MAX_LINE_LEN-1, src_file)) != NULL) {
        line_number++; //Line number in original source file

        //check for and skip empty lines and comments
        bool only_whitespace = true;
        bool entire_line_is_comment = false;
        for(unsigned int line_pos = 0; line_pos < strlen(line); line_pos++) {
            char c = line[line_pos];
            if(only_whitespace && c == '#') {
                entire_line_is_comment = true;
                only_whitespace = false;
                break;
            }
            only_whitespace = only_whitespace && (c == ' ' || c == '\t' || c == '\n');
            
            //detect and trim comments later in the line
            if(c == '#') {
                line[line_pos] = '\0';
                break;
            }
        }

        if(!only_whitespace && !entire_line_is_comment) {
            //remove trailing newline char
            size_t last_index = strlen(line) - 1;
            if(line[last_index] == '\n')
                line[last_index] = '\0';

            //add line to lines array
            snprintf(lines_arr[num_lines].line, MAX_LINE_LEN, "%s", line);
            lines_arr[num_lines].line_num = line_number;

            printf("%u: %s\n", line_number, lines_arr[num_lines].line);
            num_lines++;
        } else if(entire_line_is_comment) {
            printf("%u: ONLY COMMENT ON LINE\n", line_number);
        } else {
           printf("%u: ONLY WHITESPACE ON LINE\n", line_number);
        }

        if(num_lines == len_lines_arr) {
            //Double the size of the buffer to fit more lines
            len_lines_arr *= 2;
            if((lines_arr = realloc(lines_arr, len_lines_arr * sizeof (line_t))) == NULL) {
                fprintf(stderr, "ERROR: Unable to reallocate line array to fit %u lines! %s\n", len_lines_arr, strerror(errno));
                exit(EXIT_FAILURE);
            }
        }
    }

    if(ferror(src_file)){
        fprintf(stderr, "ERROR: An error was encountered when reading from src_file: %s! %s\n", src_filename, strerror(errno));
    }

    printf("\nPrinting prepocessed text:\n");   

    //--------BUILD SYMBOL TABLE--------
    for(unsigned int i = 0; i < num_lines; i++){
        printf("%u: %s\n", lines_arr[i].line_num, lines_arr[i].line);
        
        // Check if there is a label
        // Remove later comments 
    }
    
}
void run_mainpass() {
    
}
void cleanup() {
    free_tree_map(symb_table_map);
    checked_free(symb_table_arr);
    checked_free(lines_arr);
    check_allocations();
}

int main(int argc, char *argv[]) {
    
    //Arg parsing
    if(argc != 2) {
        fprintf(stderr, "Usage: gas <filename>\n");
        exit(EXIT_FAILURE);
    }
    src_filename = argv[1];
    if((src_file = fopen(src_filename, "r")) == NULL) {
        fprintf(stderr, "ERROR: Could not read src file %s! %s\n", src_filename, strerror(errno));
        exit(EXIT_FAILURE);
    }
    
    initialize();

    run_prepass();

    run_mainpass();

    cleanup();

    return(EXIT_SUCCESS);
}
