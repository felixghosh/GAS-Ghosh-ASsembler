#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>
#include <gcl_colors.h>


#define NUM_TESTS        2
#define MAX_COMMAND_LEN  512
#define MAX_FILENAME 256
#define MAX_BYTES 65536

// Valid assembly: Running ./gas input_test.gas returns exit code 0 and produces the exact bytes I expect.
// Invalid assembly (syntax errors): Running ./gas bad.gas returns a non-zero exit code without crashing (no segfaults).

unsigned int gcl_program_verbosity_level = 0;

int run_test(unsigned int testnum) {
    printf("Running test %-3u Status: ", testnum);

    //Create test log file
    FILE *testlog;
    char testlog_filename[MAX_FILENAME+1] = {0};
    sprintf(testlog_filename, "test/test_outputs/logs/positive/test%u.log", testnum);
    if((testlog = fopen(testlog_filename, "w+")) == NULL) {
        fprintf(stderr, "%sERROR%s: Unable to create/open test logfile at %s!\n", GCL_RED, GCL_END, testlog_filename);
        exit(EXIT_FAILURE);
    }

    fprintf(testlog, "Initiating log for test: %u\n%s----------------Beginning of program output----------------%s\n\n", testnum, GCL_YELLOW, GCL_END);
    fclose(testlog);

    //Create test command, redirects stdout and stderr to logfile
    char test_command[MAX_COMMAND_LEN+1] = {0};
    snprintf(test_command, MAX_COMMAND_LEN, 
    "./gas test/test_programs/positive/test%u.gas test/test_outputs/binaries/positive/test%u.bin -v 3 >> %s 2>&1 ", 
    testnum, testnum, testlog_filename);
    
    //Reopen logfile and possibly print error information
    if((testlog = fopen(testlog_filename, "a")) == NULL) {
        fprintf(stderr, "%sERROR%s: Unable to create/open test logfile at %s!\n", GCL_RED, GCL_END, testlog_filename);
        exit(EXIT_FAILURE);
    }

    fprintf(testlog, "%s----------------End of program output----------------%s\n\n", GCL_YELLOW, GCL_END);
    

    //Run the assembler to create the output binary
    int status;
    if((status = system(test_command)) == -1) {
        fprintf(testlog, "%sERROR%s: test %u returned -1 as program status!\n", GCL_RED, GCL_END, testnum);
        fclose(testlog);
        printf("%sFAILURE%s (log: %s)\n", GCL_RED, GCL_END, testlog_filename);
        return -1;
    }

    //Check program return value
    if(WIFEXITED(status)) {
        int exit_code = WEXITSTATUS(status);
        if(exit_code != 0) {
            fprintf(testlog, "%sERROR%s: test %u exited with code %s%d%s!\n", GCL_RED, GCL_END, testnum, GCL_BOLD, exit_code, GCL_END);
            fclose(testlog);
            printf("%sFAILURE%s (log: %s)\n", GCL_RED, GCL_END, testlog_filename);
            return -1;
        }
    } else if (WIFSIGNALED(status)) {
        int signal_num = WTERMSIG(status);
        fprintf(testlog, "%sERROR%s: test %u killed by signal %s%d%s\n", GCL_RED, GCL_END, testnum, GCL_BOLD, signal_num, GCL_END);
        fclose(testlog);
        printf("%sFAILURE%s (log: %s)\n", GCL_RED, GCL_END, testlog_filename);
        return -1;
    }

    //Open output binary file
    FILE *output_binary;
    char output_binary_filename[MAX_FILENAME+1] = {0};
    sprintf(output_binary_filename, "test/test_outputs/binaries/positive/test%u.bin", testnum);
    if((output_binary = fopen(output_binary_filename, "r")) == NULL) {
        fprintf(stderr, "%sERROR%s: Unable to open test binary output file at %s!\n", GCL_RED, GCL_END, output_binary_filename);
        fclose(testlog);
        exit(EXIT_FAILURE);
    }

    //Open expected output text file
    FILE *expected_output;
    char expected_output_filename[MAX_FILENAME+1] = {0};
    sprintf(expected_output_filename, "test/expected_test_outputs/positive/test%u.txt", testnum);
    if((expected_output = fopen(expected_output_filename, "r")) == NULL) {
        fprintf(stderr, "%sERROR%s: Unable to open test binary output file at %s!\n", GCL_RED, GCL_END, expected_output_filename);
        fclose(testlog);
        fclose(output_binary);
        exit(EXIT_FAILURE);
    }

    //Read files and compare the lengths of the two
    size_t num_bytes          = 0;
    char output_bytes[MAX_BYTES]   = {0};
    num_bytes = fread(output_bytes, 1, MAX_BYTES, output_binary);

    size_t num_bytes_expected = 0;
    char expected_bytes[MAX_BYTES] = {0};
    while(fgets((expected_bytes + (num_bytes_expected*2)), 6, expected_output) != NULL) { //4 chars + \n + 
        num_bytes_expected += 2;
    }
    if(ferror(expected_output)) {
        fprintf(stderr, "%sERROR%s: An error was encountered when reading from the expected output file for test %u! %s\n", GCL_RED, GCL_END, testnum, strerror(errno));
        goto label_fail;
    }

    if(num_bytes != num_bytes_expected) {
        fprintf(testlog, "%sERROR%s: test %u: number of bytes in output file (%s%lu%s) does not match expected number of bytes (%s%lu%s)!\n", 
            GCL_RED, GCL_END, testnum, GCL_BOLD, num_bytes, GCL_END, GCL_BOLD, num_bytes_expected, GCL_END);
        goto label_fail;
    }

    unsigned int num_words = (unsigned int)(num_bytes/2);
    
    //Compare each 16b word
    for(unsigned int i = 0; i < num_words; i++) {
        char bytes[5] = {0};
        memcpy(bytes, (expected_bytes + i*4), 4);
        uint16_t expected_word = (uint16_t)(strtoul(bytes, NULL, 16));
        uint16_t output_word = *(uint16_t*)(output_bytes+i*2);
        if(output_word != expected_word) {
            fprintf(testlog, "%sERROR%s: test %u: Word missmatch detected for word number %s%d%s!\nOutput binary: %s%04X%s\nExpected word: %s%04X%s\n", 
            GCL_RED, GCL_END, testnum, GCL_BOLD, i+1, GCL_END, GCL_YELLOW, output_word, GCL_END, GCL_YELLOW, expected_word, GCL_END);
        goto label_fail;
        }
    }


    //All words matched. Test successful!
    printf("%sOK%s\n", GCL_GREEN, GCL_END);
    fclose(testlog);
    fclose(output_binary);
    fclose(expected_output);
    return 0;
    
    label_fail:
    printf("%sFAILURE%s (log: %s)\n", GCL_RED, GCL_END, testlog_filename);
    fclose(testlog);
    fclose(output_binary);
    fclose(expected_output);
    return -1;
}

int main() {
    printf("Initiating testing of %sGAS%s!\n\n", GCL_GREEN, GCL_END);

    int num_successes = 0;
    int num_failures = 0;
    
    for(unsigned int i = 0; i < NUM_TESTS; i++) {
        int ret = run_test(i);

        if     (ret == 0)  num_successes++;
        else if(ret == -1) num_failures++;
        else {
            fprintf(stderr, "%sERROR%s: Test %d returned unrecognized status %s%d%s!\n", GCL_RED, GCL_END, i, GCL_BOLD, ret, GCL_END);
            exit(EXIT_FAILURE);
        }
    }

    system("rm test/test_gas");

    if(num_failures == 0) {
        printf("\n%sSUCCESS%s! All tests completed!\n", GCL_GREEN, GCL_END);
        return(EXIT_SUCCESS);
    } else {
        printf("\n%sFAILURE%s! %d/%d tests did not complete successfully!\n", GCL_RED, GCL_END, num_failures, num_failures+num_successes);
        return(EXIT_FAILURE);
    }
}