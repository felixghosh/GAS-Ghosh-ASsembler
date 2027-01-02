#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>
#include <gcl_treemap.h>
#include <gcl_mem.h>
#include <gcl_string.h>
#include <gcl_colors.h>
#include <gcl_debug.h>

#include "gas.h"
#include "encode.h"

//Pass persistant variables
tree_map_t* symb_table_map;                                 //Set for mapping symbol strings to addresses 
symb_table_entry_t *symb_table_arr;                         //Array for holding symb_table entries
unsigned int len_symb_table_arr, num_symb_table_arr_entries;    //Max and current length of array of symb_table entries
unsigned int len_lines_arr, num_lines;    //Max and current length of array of symb_table entries
line_t* lines_arr;

char *src_filename, *dst_filename;
FILE *src_file, *dst_file;

static int cmp(void* a, void* b) {
    return strcmp((char*)a, (char*)b);
}


void initialize() {
    symb_table_map = new_tree_map(NULL, NULL, &cmp);
    len_symb_table_arr = 256;
    num_symb_table_arr_entries = 0;
    symb_table_arr = (symb_table_entry_t*) checked_malloc(sizeof (symb_table_entry_t) * len_symb_table_arr);
    len_lines_arr = 256;
    num_lines = 0;
    lines_arr = (line_t*) checked_calloc(len_lines_arr, sizeof (line_t));
}

void run_prepass() {
    debug_printf(2,  "\n--------%sRUNNING PREPASS%s--------\n\n", GCL_CYAN, GCL_END);

    //--------PREPROCESSING--------
    debug_printf(2,  "%sPREPROCESSING SOURCE FILE%s:\n", GCL_GREEN, GCL_END);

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

            debug_printf(2,  "%u: %s\n", line_number, line);

            //remove initial whitespace
            char* trimmed_line = str_trim_initial_whitespace(line);
            snprintf(line, strlen(trimmed_line)+1, "%s", trimmed_line);
            free(trimmed_line);

            //remove trailing whitespace
            trimmed_line = str_trim_trailing_whitespace(line);
            snprintf(line, strlen(trimmed_line)+1, "%s", trimmed_line);
            free(trimmed_line);
            
            //remove extra whitespace between operands
            trimmed_line = str_normalize_whitespace(line);
            
            //add line to lines array
            snprintf(lines_arr[num_lines].line, MAX_LINE_LEN, "%s", trimmed_line);
            free(trimmed_line);
            lines_arr[num_lines++].line_num = line_number;

        } else if(entire_line_is_comment) {
            debug_printf(2,  "%u: ONLY COMMENT ON LINE\n", line_number);
        } else {
           debug_printf(2,  "%u: ONLY WHITESPACE ON LINE\n", line_number);
        }

        if(num_lines == len_lines_arr) {
            //Double the size of the buffer to fit more lines
            len_lines_arr *= 2;
            if((lines_arr = realloc(lines_arr, len_lines_arr * sizeof (line_t))) == NULL) {
                fprintf(stderr, "%sERROR%s: Unable to reallocate line array to fit %u lines! %s\n", GCL_RED, GCL_END, len_lines_arr, strerror(errno));
                exit(EXIT_FAILURE);
            }
        }
    }

    if(ferror(src_file)) {
        fprintf(stderr, "%sERROR%s: An error was encountered when reading from src_file: %s! %s\n", GCL_RED, GCL_END, src_filename, strerror(errno));
    }

    debug_printf(2,  "\n%sPRINTING PREPROCESSED TEXT%s:\n", GCL_GREEN, GCL_END);
    uint16_t addr = 0;
    for(unsigned int i = 0; i < num_lines; i++) {
        debug_printf(2,  "%04X: line %4u: %s\n", addr, lines_arr[i].line_num, lines_arr[i].line);
        if(lines_arr[i].line[0] != ':')
            addr += 2;
    }
    debug_printf(2,  "\n");

    //--------BUILD SYMBOL TABLE--------
    debug_printf(2,  "\n%sBUILDING SYMBOL TABLE FROM LABELS%s:\n", GCL_GREEN, GCL_END);

    addr = 0;
    for(unsigned int i = 0; i < num_lines; i++) {
        //Label, add to symbol table
        if(lines_arr[i].line[0] == ':') {
            char label[MAX_LABEL_LEN+1] = {0};
            unsigned int j = 1;
            while(lines_arr[i].line[j] != ' ' && lines_arr[i].line[j] != '\t' && lines_arr[i].line[j] != '\n' && lines_arr[i].line[j] != '\0') {
                if(j == MAX_LABEL_LEN+1) {
                    //Label can be MAX_LABEL_LINE - 1 at most, since the last byte is needed for the null character
                    fprintf(stderr, "%sERROR%s: label too long to fit in label buffer at line %u!\n Max label length is %u!\n", GCL_RED, GCL_END, lines_arr[i].line_num, MAX_LABEL_LEN);
                    exit(EXIT_FAILURE);
                }
                label[j-1] = lines_arr[i].line[j];
                symb_table_arr[num_symb_table_arr_entries].label[j-1] = lines_arr[i].line[j];
                j++;
            }
            symb_table_arr[num_symb_table_arr_entries].label[j-1] = '\0';

            debug_printf(2,  "Found label: '%s' at address: '%04X'! Adding to symb table\n", label, addr);
            symb_table_arr[num_symb_table_arr_entries].addr = addr;
            insert_tree_map(symb_table_map, 
                            (void *)(symb_table_arr[num_symb_table_arr_entries].label), 
                            (void*)&(symb_table_arr[num_symb_table_arr_entries].addr));
            num_symb_table_arr_entries++;
            
            //Symb table array full, double the size
            if(num_symb_table_arr_entries == len_symb_table_arr) {
                debug_printf(3,  "%sSymb Table Arr is full! Doubling from len %u to %u!%s\n", GCL_YELLOW, len_symb_table_arr, len_symb_table_arr*2, GCL_END);
                //Allocate new array of twice the length and a new symb table
                len_symb_table_arr *= 2;
                tree_map_t* new_symb_table_map = new_tree_map(NULL, NULL, &cmp);
                symb_table_entry_t *new_symb_table_arr = (symb_table_entry_t*) checked_malloc(sizeof (symb_table_entry_t) * len_symb_table_arr); 
                
                // //Loop over old array, copy each entry, and insert into new symb table
                for(j = 0; j < num_symb_table_arr_entries; j++) {
                    new_symb_table_arr[j] = symb_table_arr[j];
                    insert_tree_map(new_symb_table_map, 
                                    (void *)(new_symb_table_arr[j].label), 
                                    (void*)&(new_symb_table_arr[j].addr));
                }
                // //Free old array and symb table
                tree_map_t*         old_symb_table_map = symb_table_map;
                symb_table_entry_t* old_symb_table_arr = symb_table_arr;
                symb_table_map = new_symb_table_map;
                symb_table_arr = new_symb_table_arr;
                free_tree_map(old_symb_table_map);
                checked_free(old_symb_table_arr);
            }
        } 
        
        //Not a label, instruction. Advance addr counter
        else {
            addr +=2;
        }
    }

    // Symbol table constructed. Print it :)
    debug_printf(2,  "\n%sCONSTRUCTION COMPLETE%s:\n",  GCL_GREEN, GCL_END);
    debug_printf(2,  "------ %sSYMBOL TABLE%s ------\n", GCL_GREEN, GCL_END);
    for(unsigned int i = 0; i < num_symb_table_arr_entries; i++) {
        debug_printf(2,  "Symbol: '%s' | Addr: '%04X\n", symb_table_arr[i].label, *((uint16_t*)get_tree_map(symb_table_map, (void*)symb_table_arr[i].label)));
    }
    debug_printf(3,  "\nInternal representation (pointers to the addr values):\n");
    if(gcl_program_verbosity_level >= 2)
        print_tree_map(symb_table_map, "%s: %04X,");

    
    debug_printf(2,  "\n%sPREPASS COMPLETED SUCCESSFULLY%s!\n--------------------------------\n\n", GCL_GREEN, GCL_END);
}

void run_mainpass() {
    debug_printf(2,  "\n--------%sRUNNING MAINPASS%s--------\n\n",  GCL_CYAN, GCL_END);

    for(unsigned int i = 0; i < num_lines; i++) {
        
        //Don't decode label lines
        if(lines_arr[i].line[0] != ':') {
            //Check operands for Label, and replace with addr. Max 1 label per line
            unsigned int label_index = 0;
            size_t line_len = strlen(lines_arr[i].line);
            bool contains_label = false;
            while(label_index < line_len) {
                if(lines_arr[i].line[label_index] == ':') {
                    contains_label = true;
                    break;
                }
                label_index++;
            }

            if(contains_label) {
                char label[MAX_LABEL_LEN] = {0};
                unsigned int label_buf_index = 0;
                unsigned int label_line_index = label_index;
                label_index++;
                //Labels can replace immediates which currently always come last in the instruction.
                //Future instructions might allow immediates in the middle, so might as well check for space as well.
                while(lines_arr[i].line[label_index] != '\0' && lines_arr[i].line[label_index] != ' ')
                    label[label_buf_index++] = lines_arr[i].line[label_index++];

                debug_printf(3,  "In line %u: '%s', extracted label: %s%s%s\n", lines_arr[i].line_num, lines_arr[i].line, GCL_YELLOW, label, GCL_END);

                //check if the label exists
                if(!contains_tree_map(symb_table_map, (void*)label)) {
                    fprintf(stderr, "%sERROR%s: label '%s%s%s' on line %u does not match any label from source file!\n", GCL_RED, GCL_END, GCL_BOLD, label, GCL_END, lines_arr[i].line_num);
                    exit(EXIT_FAILURE);
                }
                    
                uint16_t label_address = *((uint16_t*)(get_tree_map(symb_table_map, (void*)label)));
                debug_printf(3,  "Label '%s%s%s' mapped to addr %s%04X%s\n", GCL_BOLD, label, GCL_END, GCL_BOLD, label_address, GCL_END);
                char label_address_string[MAX_LITERAL_WIDTH+1] = {0};
                snprintf(label_address_string, MAX_LITERAL_WIDTH, "%hu", label_address);
                size_t label_address_string_len = strlen(label_address_string);
                unsigned int j;
                for(j = 0; j <= label_address_string_len; j++)
                    lines_arr[i].line[label_line_index+j] = label_address_string[j]; //Include null byte to terminate the line string. Will need to be updated if I want to support labels in the middle of instructions.
            }

            //Indentify OPCODE
            char opcode[MAX_OPCODE_LEN+1] = {0};
            unsigned int j = 0;
            
            while(lines_arr[i].line[j] != ' ' && j < line_len) {
                opcode[j] = lines_arr[i].line[j];
                j++;
                if(j == MAX_OPCODE_LEN+1) {
                    fprintf(stderr, "%sERROR%s: OPCODE exceeds maximum length at line %u!\n",GCL_RED, GCL_END, lines_arr[i].line_num);
                    exit(EXIT_FAILURE);
                }
            }
            debug_printf(2,  "OPCODE: %s%6s%s | ", GCL_CYAN, opcode, GCL_END);
            uint16_t bytes;
            if(strcmp(opcode, "add") == 0) {
                bytes = encode_a_type_instruction(lines_arr+i, 0x0, j);
            } else if(strcmp(opcode, "addi") == 0) {
                bytes = encode_b_type_instruction(lines_arr+i, 0x1, j);
            } else if(strcmp(opcode, "sub") == 0) {
                bytes = encode_a_type_instruction(lines_arr+i, 0x2, j);
            } else if(strcmp(opcode, "and") == 0) {
                bytes = encode_a_type_instruction(lines_arr+i, 0x3, j);
            } else if(strcmp(opcode, "or") == 0) {
                bytes = encode_a_type_instruction(lines_arr+i, 0x4, j);
            } else if(strcmp(opcode, "lsft") == 0) {
                bytes = encode_c_type_instruction(lines_arr+i, 0x5, j, false);
            } else if(strcmp(opcode, "read") == 0) {
                bytes = encode_b_type_instruction(lines_arr+i, 0x6, j);
            } else if(strcmp(opcode, "write") == 0) {
                bytes = encode_b_type_instruction(lines_arr+i, 0x7, j);
            } else if(strcmp(opcode, "movl") == 0) {
                bytes = encode_c_type_instruction(lines_arr+i, 0x8, j, true);
            } else if(strcmp(opcode, "movu") == 0) {
                bytes = encode_c_type_instruction(lines_arr+i, 0x9, j, false);
            } else if(strcmp(opcode, "jmpz") == 0) {
                //TODO - handle labels
                bytes = encode_d_type_instruction(lines_arr+i, 0xA, j);
            } else if(strcmp(opcode, "jmpnz") == 0) {
                //TODO - handle labels
                bytes = encode_d_type_instruction(lines_arr+i, 0xB, j);
            } else if(strcmp(opcode, "output") == 0) {
                bytes = encode_d_type_instruction(lines_arr+i, 0xC, j);
            } else if(strcmp(opcode, "input") == 0) {
                bytes = encode_d_type_instruction(lines_arr+i, 0xD, j);
            } else if(strcmp(opcode, "halt") == 0) {
                bytes = encode_e_type_instruction(0xE);
            } else {
                fprintf(stderr, "%sERROR%s: Unrecognized opcode %s on line %u!\n", GCL_RED, GCL_END, opcode, lines_arr[i].line_num);
                exit(EXIT_FAILURE);
            }
            debug_printf(2,  "bytes: %s%04X%s\n", GCL_GREEN, bytes, GCL_END);
            fwrite(&bytes, sizeof (uint16_t), 1, dst_file);
        }
    }
}

void cleanup() {
    free_tree_map(symb_table_map);
    checked_free(symb_table_arr);
    checked_free(lines_arr);
    check_allocations();
}

int main(int argc, char *argv[]) {
    //Force stdout to be line buffered for more readable logfiles
    setvbuf(stdout, NULL, _IOLBF, 0);
    
    //Arg parsing
    if(argc < 2 || argc > 5) {
        fprintf(stderr, "Usage: gas <src_file> <optional:output_file> <optional: -v <verbosity level [1:3]>>\n");
        exit(EXIT_FAILURE);
    }
    src_filename = argv[1];
    if((src_file = fopen(src_filename, "r")) == NULL) {
        fprintf(stderr, "%sERROR%s: Could not read src file %s! %s\n", GCL_RED, GCL_END, src_filename, strerror(errno));
        exit(EXIT_FAILURE);
    }

    dst_filename = "out.bin";
    if(argc >= 3 && argv[2][0] != '-') {
        dst_filename = argv[2];
    }

    if((dst_file = fopen(dst_filename, "w+")) == NULL) {
        fprintf(stderr, "%sERROR%s: Could not open dst file %s! %s\n", GCL_RED, GCL_END, dst_filename, strerror(errno));
        exit(EXIT_FAILURE);
    }

    gcl_program_verbosity_level = 0;
    if(argc >= 3) {
        for(int i = 0; i < argc; i++) {
            if(argv[i][0] == '-') {
                if(strcmp(argv[i], "-v") != 0) {
                    fprintf(stderr, "%sERROR%s: Unrecognize option %s!\n", GCL_RED, GCL_END, argv[i]);
                    fprintf(stderr, "Usage: gas <src_file> <optional:output_file> <optional: -v <verbosity level [1:3]>>\n");
                    exit(EXIT_FAILURE);
                }
                int arg_verbosity_level = atoi(argv[i+1]);
                if(arg_verbosity_level == 0) {
                    fprintf(stderr, "%sERROR%s: Failed to parse verbosity level %s!\n", GCL_RED, GCL_END, argv[i+1]);
                    fprintf(stderr, "Usage: gas <src_file> <optional:output_file> <optional: -v <verbosity level [1:3]>>\n");
                    exit(EXIT_FAILURE);
                }
                gcl_program_verbosity_level = (unsigned int)arg_verbosity_level;
            }
        }
    }

    debug_printf(1, "\n%sGAS%s: %sG%shosh %sAS%ssembler Version 0.1\n\n", GCL_GREEN, GCL_END, GCL_BOLD, GCL_END, GCL_BOLD, GCL_END);
    
    initialize();

    run_prepass();

    run_mainpass();

    debug_printf(1, "\n%sPROGRAM ASSEMBLED SUCCESSFULLY%s\n\n",  GCL_CYAN, GCL_END);

    cleanup();

    return(EXIT_SUCCESS);
}
