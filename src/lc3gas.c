#include <stdarg.h>

#include "list.h"
#include "parser.h"
#include "token.h"
#include "util.h"
#include "lexer.h"
#include "tu.h"
#include "matcher.h"

int main(int argc, const char** argv) {


    if(argc < 2) {
        error("No input files provided!");
    }
    build_tries();





    for(int i = 1; i < argc; i++){
        timer_reset();
        const char* fname = argv[i];
        translation_unit_t tu;
        load_tu(fname, &tu);


        token_list_t* tokens = tokenize_buffer(&tu);
        printf("Parsed %d tokens from '%s' in %f seconds.\n", tokens->size, fname, timer_elapsed());
        
        //token_t t = list_get(tokens, 105);
        //error_token(tu, &t, "very bad error!");


        parse(&tu, tokens);
        
        free_list(tokens);
        free_tu(&tu);
    }


    free_tries();
    return 0;
}