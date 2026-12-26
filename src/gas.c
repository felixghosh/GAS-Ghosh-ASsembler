#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>
#include <gcl_treemap.h>
#include <gcl_mem.h>
#include <gcl_string.h>
#include <gcl_colors.h>

#include "gas.h"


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

uint8_t encode_register_operand(const char *op, uint16_t line_num) {
    if(op[0] != 'r') {
        fprintf(stderr, "(line: %u) %sERROR:%s operand '%s' must be a register!\n", line_num, GCL_RED, GCL_END, op);
        exit(EXIT_FAILURE);
    }

    int op_int = atoi(op+1);

    //check register has legal value
    if(op_int > 15) {
        fprintf(stderr, "(line: %u) %sERROR:%s operand '%s' larger than maximum register value of 15!\n", line_num, GCL_RED, GCL_END, op);
        exit(EXIT_FAILURE);
    }

    uint8_t ret = (uint8_t)op_int;
    return ret;
}

uint8_t encode_immediate_operand(const char *op, uint16_t line_num) {
    int op_int = atoi(op);

    if(op_int >= 256) {
        fprintf(stderr, "(line: %u) %sERROR:%s operand '%s' larger than maximum value of 255!\n", line_num, GCL_RED, GCL_END, op);
        exit(EXIT_FAILURE);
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
    uint8_t op3_encoded = encode_immediate_operand(op3, line->line_num);
    if(op3_encoded > 15) {
        fprintf(stderr, "(line: %u) %sERROR:%s operand '%u' larger than maximum immediate value of 15!\n", line->line_num, GCL_RED, GCL_END, op3_encoded);
        exit(EXIT_FAILURE);
    }

    bytes |= (uint16_t) ((opcode      << 12) & 0xF000);
    bytes |= (uint16_t) ((op1_encoded << 8)  & 0x0F00);
    bytes |= (uint16_t) ((op2_encoded << 4)  & 0x00F0);
    bytes |= (uint16_t) ( op3_encoded        & 0x000F);
    return bytes;
}

uint16_t encode_c_type_instruction(const line_t *line, uint8_t opcode, unsigned int opcode_offset) {
    uint16_t bytes = 0;
    char op1[MAX_OPERAND_LEN+1] = {0};
    char op2[MAX_OPERAND_LEN+1] = {0};

    
    read_two_operands(line->line, opcode_offset, op1, op2);
    uint8_t op1_encoded = encode_register_operand(op1, line->line_num);
    uint8_t op2_encoded = encode_immediate_operand(op2, line->line_num);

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
    printf("\n--------%sRUNNING PREPASS%s--------\n\n", GCL_CYAN, GCL_END);

    //--------PREPROCESSING--------
    printf("%sPREPROCESSING SOURCE FILE%s:\n", GCL_GREEN, GCL_END);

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

            printf("%u: %s\n", line_number, line);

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
            printf("%u: ONLY COMMENT ON LINE\n", line_number);
        } else {
           printf("%u: ONLY WHITESPACE ON LINE\n", line_number);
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

    printf("\n%sPRINTING PREPROCESSED TEXT%s:\n", GCL_GREEN, GCL_END);
    uint16_t addr = 0;
    for(unsigned int i = 0; i < num_lines; i++) {
        printf("%04X: line %4u: %s\n", addr, lines_arr[i].line_num, lines_arr[i].line);
        if(lines_arr[i].line[0] != ':')
            addr += 2;
    }
    printf("\n");

    //--------BUILD SYMBOL TABLE--------
    printf("\n%sBUILDING SYMBOL TABLE FROM LABELS%s:\n", GCL_GREEN, GCL_END);

    addr = 0;
    for(unsigned int i = 0; i < num_lines; i++) {
        //Label, add to symbol table
        if(lines_arr[i].line[0] == ':') {
            char label[MAX_LABEL_LEN+1] = {0};
            unsigned int j = 1;
            while(lines_arr[i].line[j] != ' ' && lines_arr[i].line[j] != '\t' && lines_arr[i].line[j] != '\n' && lines_arr[i].line[j] != '\0') {
                if(j == MAX_LABEL_LEN+1) {
                    //Label can be MAX_LABLE_LINE - 1 at most, since the last byte is needed for the null character
                    fprintf(stderr, "%sERROR%s: label too long to fit in label buffer at line %u!\n Max label length is %u!\n", GCL_RED, GCL_END, lines_arr[i].line_num, MAX_LABEL_LEN);
                    exit(EXIT_FAILURE);
                }
                label[j-1] = lines_arr[i].line[j];
                symb_table_arr[num_symb_table_arr_entries].label[j-1] = lines_arr[i].line[j];
                j++;
            }
            symb_table_arr[num_symb_table_arr_entries].label[j-1] = '\0';

            printf("Found label: '%s' at address: '%04X'! Adding to symb table\n", label, addr);
            symb_table_arr[num_symb_table_arr_entries].addr = addr;
            insert_tree_map(symb_table_map, 
                            (void *)(symb_table_arr[num_symb_table_arr_entries].label), 
                            (void*)&(symb_table_arr[num_symb_table_arr_entries].addr));
            num_symb_table_arr_entries++;

            // For debug: TODO Remove
            // print_tree_map(symb_table_map, "%s: %04X,");
            // printf("contains: %d\nget: %04X\n", 
            //         contains_tree_map(symb_table_map, symb_table_arr[num_symb_table_arr_entries-1].label), 
            //         *((uint16_t*)get_tree_map(symb_table_map, symb_table_arr[num_symb_table_arr_entries-1].label)));
            
            //Symb table array full, double the size
            if(num_symb_table_arr_entries == len_symb_table_arr) {
                printf("%sSymb Table Arr is full! Doubling from len %u to %u!%s\n", GCL_YELLOW, len_symb_table_arr, len_symb_table_arr*2, GCL_END);
                //Allocate new array of twice the length and a new symb table
                len_symb_table_arr *= 2;
                tree_map_t* new_symb_table_map = new_tree_map(NULL, NULL, &cmp);
                symb_table_entry_t *new_symb_table_arr = (symb_table_entry_t*) checked_malloc(sizeof (symb_table_entry_t) * len_symb_table_arr); 
                
                // //Loop over old array, copy each entry, and insert into new symb table
                for(j = 0; j < num_symb_table_arr_entries; j++) {
                    new_symb_table_arr[j] = symb_table_arr[j];
                    //printf("Old: {%s: %04X}    New: {%s: %04X}\n", symb_table_arr[j].label, symb_table_arr[j].addr, new_symb_table_arr[j].label, new_symb_table_arr[j].addr);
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
                // For debug: TODO Remove
                // printf("Map after realloc:\n");
                // print_tree_map(symb_table_map, "%s: %04X,");
                // printf("contains: %d\nget: %04X\n", 
                //         contains_tree_map(symb_table_map, symb_table_arr[num_symb_table_arr_entries-1].label), 
                //         *((uint16_t*)get_tree_map(symb_table_map, symb_table_arr[num_symb_table_arr_entries-1].label)));
            }
        } 
        
        //Not a label, instruction. Advance addr counter
        else {
            addr +=2;
        }
    }

    // Symbol table constructed. Print it :)
    printf("\n%sCONSTRUCTION COMPLETE%s:\n",  GCL_GREEN, GCL_END);
    printf("------ %sSYMBOL TABLE%s ------\n", GCL_GREEN, GCL_END);
    for(unsigned int i = 0; i < num_symb_table_arr_entries; i++) {
        printf("Symbol: '%s' | Addr: '%04X\n", symb_table_arr[i].label, *((uint16_t*)get_tree_map(symb_table_map, (void*)symb_table_arr[i].label)));
    }
    printf("\nInternal representation (pointers to the addr values):\n");
    print_tree_map(symb_table_map, "%s: %04X,");

    
    printf("\n%sPREPASS COMPLETED SUCCESSFULLY%s!\n--------------------------------\n\n", GCL_GREEN, GCL_END);
}

void run_mainpass() {
    printf("\n--------%sRUNNING MAINPASS%s--------\n\n",  GCL_CYAN, GCL_END);

    for(unsigned int i = 0; i < num_lines; i++) {
        
        //Don't decode label lines
        if(lines_arr[i].line[0] != ':') {
            //TODO Check operands for Label, and replace with addr

            //Indentify OPCODE
            char opcode[MAX_OPCODE_LEN+1] = {0};
            //char op3[MAX_OPERAND_LEN+1] = {0};
            unsigned int j = 0;
            size_t line_len = strlen(lines_arr[i].line);
            while(lines_arr[i].line[j] != ' ' && j < line_len) {
                opcode[j] = lines_arr[i].line[j];
                j++;
                if(j == MAX_OPCODE_LEN+1) {
                    fprintf(stderr, "%sERROR%s: OPCODE exceeds maximum length at line %u!\n",GCL_RED, GCL_END, lines_arr[i].line_num);
                    exit(EXIT_FAILURE);
                }
            }
            printf("OPCODE: %s%6s%s | ", GCL_CYAN, opcode, GCL_END);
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
                bytes = encode_c_type_instruction(lines_arr+i, 0x5, j);
            } else if(strcmp(opcode, "read") == 0) {
                bytes = encode_b_type_instruction(lines_arr+i, 0x6, j);
            } else if(strcmp(opcode, "write") == 0) {
                bytes = encode_b_type_instruction(lines_arr+i, 0x7, j);
            } else if(strcmp(opcode, "movl") == 0) {
                bytes = encode_c_type_instruction(lines_arr+i, 0x8, j);
            } else if(strcmp(opcode, "movu") == 0) {
                bytes = encode_c_type_instruction(lines_arr+i, 0x9, j);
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
            printf("bytes: %s%04X%s\n", GCL_GREEN, bytes, GCL_END);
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
    
    //Arg parsing
    if(argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: gas <src_file> <optional:output_file>\n");
        exit(EXIT_FAILURE);
    }
    src_filename = argv[1];
    if((src_file = fopen(src_filename, "r")) == NULL) {
        fprintf(stderr, "%sERROR%s: Could not read src file %s! %s\n", GCL_RED, GCL_END, src_filename, strerror(errno));
        exit(EXIT_FAILURE);
    }

    dst_filename = argc == 3 ? argv[2] : "out.bin";
    if((dst_file = fopen(dst_filename, "w+")) == NULL) {
        fprintf(stderr, "%sERROR%s: Could not open dst file %s! %s\n", GCL_RED, GCL_END, dst_filename, strerror(errno));
        exit(EXIT_FAILURE);
    }

    printf("\n%sGAS%s: %sG%shosh %sAS%ssembler Version 0.1\n\n", GCL_GREEN, GCL_END, GCL_BOLD, GCL_END, GCL_BOLD, GCL_END);
    
    initialize();

    run_prepass();

    run_mainpass();

    printf("\n--------%sPROGRAM ASSEMBLED SUCCESSFULLY%s--------\n\n",  GCL_CYAN, GCL_END);

    cleanup();

    return(EXIT_SUCCESS);
}
