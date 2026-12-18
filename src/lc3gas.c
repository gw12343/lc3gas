#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "list.h"
#include "parser.h"
#include "tests.h"
#include "util.h"
#include "lexer.h"
#include "tu.h"
#include "matcher.h"

int main(int argc, const char** argv) {


    if(argc < 2) {
        error("No input files provided!");
    }
    build_tries();


    for(int i = 0; i < argc; ++i) {
        if(argv[i][0] != '-') continue;

        if(strcmp(argv[i], "-tests") == 0) {
            printf("Running tests\n");
            run_tests("tests/tests");
            
            return 0;
        }else {
            error("Invalid flag passed: %s.", argv[i]);
        }
    }



    for(int i = 1; i < argc; ++i){
        if(argv[i][0] == '-') continue;
        timer_reset();
        const char* fname = argv[i];
        translation_unit_t tu;
        load_tu(fname, &tu);


        token_list_t* tokens = tokenize_buffer(&tu);
        printf("Parsed %d tokens from '%s' in %f seconds.\n", tokens->size, fname, timer_elapsed());

        parse(&tu, tokens, "./test.obj");
        
        free_list(tokens);
        free_tu(&tu);
    }


    free_tries();
    return 0;
}