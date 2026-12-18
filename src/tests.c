#include "tests.h"
#include "lexer.h"
#include "list.h"
#include "util.h"
#include "parser.h"

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define BUFFER_SIZE (128u)
#define MAX_TESTS (32u)
#define COMPARE_BLOCK_SIZE (65536u)

typedef struct test_info {
    double time;
    unsigned int num_tokens;
    bool passed;
} test_info_t;

bool compare_files(const char* file1, const char* file2) {
    FILE* fp1 = fopen(file1, "rb");
    FILE* fp2 = fopen(file2, "rb");
    if(!fp1 || !fp2) error("Failed to open file.");

    fseek(fp1, 0, SEEK_END);
    fseek(fp2, 0, SEEK_END);
    size_t size1 = ftell(fp1) + 1;
    size_t size2 = ftell(fp2) + 1;    
    if(size1 != size2) return false;
    fseek(fp1, 0, SEEK_SET);
    fseek(fp2, 0, SEEK_SET);

    char buff1[COMPARE_BLOCK_SIZE];
    char buff2[COMPARE_BLOCK_SIZE];

    int l1 = 0;
    int l2 = 0;

    while   (((l1 = fread(buff1, 1, sizeof(buff1), fp1)) > 0) &&
            ((l2 = fread(buff2, 1, sizeof(buff2), fp2)) > 0)) {
                if(l1 != l2) error("read different # of bytes, file1: %d, file2: %d", l1, l2);
                if(memcmp(buff1, buff2, l1) != 0) return false;
    }
    
    

    fclose(fp1);
    fclose(fp2);
    return true;
}


void run_tests(const char* test_list) {
    FILE* fp = fopen(test_list, "r");
    if(!fp) error("failed to open test list: %s", test_list);

    int i = 0;
    bool in = true;

    char inputs [MAX_TESTS][BUFFER_SIZE];
    char output_assembled [MAX_TESTS][BUFFER_SIZE];
    char output_golden [MAX_TESTS][BUFFER_SIZE];
    test_info_t infos[MAX_TESTS];
    
    while(fgets(in ? (char*)inputs[i] : (char*)output_golden[i], BUFFER_SIZE, fp) != NULL){
        char* curr = (in ? (char*)inputs[i] : (char*)output_golden[i]);
        curr[(int)strcspn(curr, "\n")] = '\0';
        if(!in) {
            strcpy(output_assembled[i], output_golden[i]);
            size_t len = strlen(output_assembled[i]);
            if(BUFFER_SIZE - len < 3) error("filename too long: %d", output_assembled[i]);
            output_assembled[i][len] = '.';
            output_assembled[i][len+1] = 'g';
            output_assembled[i][len+2] = '\0';
        }
        in = !in;
        if(in) i++;
    }

    printf("Loaded %d tests from %s\n", i, test_list);

    int failed = 0;
    for(int j = 0; j < i; j ++) {
        //printf(" %s  ---->  %s\n", inputs[j], output_assembled[j]);
        timer_reset();
        translation_unit_t tu;
        load_tu(inputs[j], &tu);

        token_list_t* tokens = tokenize_buffer(&tu);
        
        parse(&tu, tokens, output_assembled[j]);
        infos[j].num_tokens = tokens->size;
        infos[j].passed = compare_files(output_assembled[j], output_golden[j]);
        if(!infos[j].passed) failed++;

        free_list(tokens);
        free_tu(&tu);


        infos[j].time = timer_elapsed();
    }

    printf("===================================================================\n");
    if (failed == 0){
        printf("\033[0;32m              Ran %.2d tests: ALL PASSED       \033[0m\n", i);
    } else {
        printf("              Ran %.2d tests:  \033[0;31m%.2d/%.2d passed\033[0m       \n", i, i - failed, i);

    }
    printf("===================================================================\n");

    for(int j = 0; j < i; j++) {
        printf("%25s | %s | %4d tok in %dms\n", inputs[j], infos[j].passed ? "\033[0;32mPASS\033[0m" : "\033[0;31mFAIL\033[0m", infos[j].num_tokens, (int)round(infos[j].time*1000.0));
    }

    printf("===================================================================\n");


    fclose(fp);
}