#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>
#include <gcl_colors.h>


#define NUM_POS_TESTS    3
#define NUM_NEG_TESTS    7
#define MAX_COMMAND_LEN  1024
#define MAX_FILENAME     256
#define MAX_BYTES        65536


unsigned int gcl_program_verbosity_level = 0;

//Positive tests run programs with no errors. The output is checked to ensure it matches the expected encoded output bytes.
int run_positive_test(unsigned int testnum) {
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

    //Run the assembler to create the output binary
    int status = system(test_command);

    //Reopen logfile and possibly print error information
    if((testlog = fopen(testlog_filename, "a")) == NULL) {
        fprintf(stderr, "%sERROR%s: Unable to create/open test logfile at %s!\n", GCL_RED, GCL_END, testlog_filename);
        exit(EXIT_FAILURE);
    }
    fprintf(testlog, "%s----------------End of program output----------------%s\n\n", GCL_YELLOW, GCL_END);
    
    //Check program return value
    if(status == -1) {
        fprintf(testlog, "%sERROR%s: test %u returned -1 as program status!\n", GCL_RED, GCL_END, testnum);
        goto label_positive_fail_only_testlog;
    }
    if(WIFEXITED(status)) {
        int exit_code = WEXITSTATUS(status);
        if(exit_code != 0) {
            fprintf(testlog, "%sERROR%s: test %u exited with code %s%d%s!\n", GCL_RED, GCL_END, testnum, GCL_BOLD, exit_code, GCL_END);
            goto label_positive_fail_only_testlog;
        }
    } else if (WIFSIGNALED(status)) {
        int signal_num = WTERMSIG(status);
        fprintf(testlog, "%sERROR%s: test %u killed by signal %s%d%s\n", GCL_RED, GCL_END, testnum, GCL_BOLD, signal_num, GCL_END);
        goto label_positive_fail_only_testlog;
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
        fprintf(stderr, "%sERROR%s: Unable to open expected test output file at %s!\n", GCL_RED, GCL_END, expected_output_filename);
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
        goto label_positive_fail;
    }

    if(num_bytes != num_bytes_expected) {
        fprintf(testlog, "%sERROR%s: test %u: number of bytes in output file (%s%lu%s) does not match expected number of bytes (%s%lu%s)!\n", 
            GCL_RED, GCL_END, testnum, GCL_BOLD, num_bytes, GCL_END, GCL_BOLD, num_bytes_expected, GCL_END);
        goto label_positive_fail;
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
        goto label_positive_fail;
        }
    }


    //All words matched. Test successful!
    printf("%sOK%s\n", GCL_GREEN, GCL_END);
    fclose(testlog);
    fclose(output_binary);
    fclose(expected_output);
    return 0;
    
    label_positive_fail:
    fclose(output_binary);
    fclose(expected_output);
    label_positive_fail_only_testlog:
    printf("%sFAILURE%s (log: %s)\n", GCL_RED, GCL_END, testlog_filename);
    fclose(testlog);
    return -1;
}

//Negative tests run programs with syntax errors or other issues. The return code and error message is checked to ensure it matches the expected values.
int run_negative_test(unsigned int testnum) {
    printf("Running test %-3u Status: ", testnum);

    //Create test log file
    FILE *testlog;//, *testerrorlog;
    char testlog_filename[MAX_FILENAME+1] = {0};
    char testlogerror_filename[MAX_FILENAME+1] = {0};
    sprintf(testlog_filename, "test/test_outputs/logs/negative/test%u.log", testnum);
    sprintf(testlogerror_filename, "test/test_outputs/logs/negative/test%u_error.log", testnum);
    if((testlog = fopen(testlog_filename, "w+")) == NULL) {
        fprintf(stderr, "%sERROR%s: Unable to create/open test logfile at %s!\n", GCL_RED, GCL_END, testlog_filename);
        exit(EXIT_FAILURE);
    }

    fprintf(testlog, "Initiating log for test: %u\n%s----------------Beginning of program output----------------%s\n\n", testnum, GCL_YELLOW, GCL_END);
    fclose(testlog);

    //Create test command, redirects stdout and stderr to logfile
    char test_command[MAX_COMMAND_LEN+1] = {0};
    snprintf(test_command, MAX_COMMAND_LEN, 
    "./gas test/test_programs/negative/test%u.gas test/test_outputs/binaries/negative/test%u.bin -v 3 >> %s 2> %s", 
    testnum, testnum, testlog_filename, testlogerror_filename);

    //Run the assembler on the faulty program
    int status;
    status = system(test_command);

    //Reopen logfile and possibly print error information
    if((testlog = fopen(testlog_filename, "a")) == NULL) {
        fprintf(stderr, "%sERROR%s: Unable to create/open test logfile at %s!\n", GCL_RED, GCL_END, testlog_filename);
        exit(EXIT_FAILURE);
    }
     fprintf(testlog, "%s----------------End of program output----------------%s\n\n", GCL_YELLOW, GCL_END);


    //Check that the program had a non-zero exit due to detected issue in test program
    if(WIFEXITED(status)) {
        int exit_code = WEXITSTATUS(status);
        if(exit_code == 0) {
            fprintf(testlog, "%sERROR%s: test %u returned failed to find error in progam and returned %s%d%s instead of -1!\n", GCL_RED, GCL_END, testnum, GCL_BOLD, status, GCL_END);
            goto label_negative_fail_only_testlog;
        }
    } else if (WIFSIGNALED(status)) {
        int signal_num = WTERMSIG(status);
        fprintf(testlog, "%sERROR%s: test %u killed by signal %s%d%s\n", GCL_RED, GCL_END, testnum, GCL_BOLD, signal_num, GCL_END);
        goto label_negative_fail_only_testlog;
    }

    //Open error output
    FILE *error_output;
    char error_output_filename[MAX_FILENAME+1] = {0};
    sprintf(error_output_filename, "test/test_outputs/logs/negative/test%u_error.log", testnum);
    if((error_output = fopen(error_output_filename, "r")) == NULL) {
        fprintf(stderr, "%sERROR%s: Unable to open test error output file at %s!\n", GCL_RED, GCL_END, error_output_filename);
        fclose(testlog);
        exit(EXIT_FAILURE);
    }

    //Open expected error output
    FILE *expected_error_output;
    char expected_error_output_filename[MAX_FILENAME+1] = {0};
    sprintf(expected_error_output_filename, "test/expected_test_outputs/negative/test%u.txt", testnum);
    if((expected_error_output = fopen(expected_error_output_filename, "r")) == NULL) {
        fprintf(stderr, "%sERROR%s: Unable to open expected test error output file at %s!\n", GCL_RED, GCL_END, expected_error_output_filename);
        fclose(testlog);
        fclose(error_output);
        exit(EXIT_FAILURE);
    }
    
    //Check that the error output matches the expected value
    char error_output_buf[BUFSIZ] = {0};
    char expected_error_output_buf[BUFSIZ] = {0};
    fgets(error_output_buf, BUFSIZ-1, error_output);
    fgets(expected_error_output_buf, BUFSIZ-1, expected_error_output);
    if(memcmp(error_output_buf, expected_error_output_buf, BUFSIZ) != 0) {
        fprintf(testlog, "%sERROR%s: Error signature for test %u does not match expected output!\nActual:   %s\nExpected: %s",
            GCL_RED, GCL_END, testnum, error_output_buf, expected_error_output_buf);
        goto label_negative_fail;
    }


    fclose(error_output);
    fclose(expected_error_output);
    fclose(testlog);
    printf("%sOK%s\n", GCL_GREEN, GCL_END);
    return 0;

    label_negative_fail:
    fclose(error_output);
    fclose(expected_error_output);
    label_negative_fail_only_testlog:
    fclose(testlog);
    printf("%sFAILURE%s (log: %s log_error: %s)\n", GCL_RED, GCL_END, testlog_filename, testlogerror_filename);
    return -1;
}

int main() {
    printf("Initiating testing of %sGAS%s!\n\n", GCL_GREEN, GCL_END);

    int num_successes = 0;
    int num_failures = 0;

    
    printf("---- Running %sPOSITIVE%s testlist ----\n\n", GCL_YELLOW, GCL_END);
    for(unsigned int i = 0; i < NUM_POS_TESTS; i++) {
        int ret = run_positive_test(i);

        if     (ret == 0)  num_successes++;
        else if(ret == -1) num_failures++;
        else {
            fprintf(stderr, "%sERROR%s: Test %d returned unrecognized status %s%d%s!\n", GCL_RED, GCL_END, i, GCL_BOLD, ret, GCL_END);
            exit(EXIT_FAILURE);
        }
    }
    printf("\n---- %sPOSITIVE%s testlist completed ----\n\n", GCL_YELLOW, GCL_END);

    printf("---- Running %sNEGATIVE%s testlist ----\n\n", GCL_YELLOW, GCL_END);
    for(unsigned int i = 0; i < NUM_NEG_TESTS; i++) {
        int ret = run_negative_test(i);

        if     (ret == 0)  num_successes++;
        else if(ret == -1) num_failures++;
        else {
            fprintf(stderr, "%sERROR%s: Test %d returned unrecognized status %s%d%s!\n", GCL_RED, GCL_END, i, GCL_BOLD, ret, GCL_END);
            exit(EXIT_FAILURE);
        }
    }
    printf("\n---- %sNEGATIVE%s testlist completed ----\n", GCL_YELLOW, GCL_END);

    system("rm test/test_gas");

    if(num_failures == 0) {
        printf("\n%sSUCCESS%s! All tests completed!\n", GCL_GREEN, GCL_END);
        return(EXIT_SUCCESS);
    } else {
        printf("\n%sFAILURE%s! %d/%d tests did not complete successfully!\n", GCL_RED, GCL_END, num_failures, num_failures+num_successes);
        return(EXIT_FAILURE);
    }
}