#include "lexer.h"
#include "matcher.h"
#include "token.h"
#include <ctype.h>
#include "tu.h"
#include "util.h"
#include "stdlib.h"
#include "string.h"
#include "list.h"

static int line = 1;
static int col = 0;


void consume_whitespace(const char* buff, unsigned int* index){
    // consume normal whitespace, keeping track of column and newlines
    while((
        buff[*index] == ' ' ||
        buff[*index] == '\n' ||
        buff[*index] == '\t' ||
        buff[*index] == '\v' ||
        buff[*index] == '\f' ||
        buff[*index] == '\r') && buff[*index] != '\0'
    ){
        if(buff[*index] == '\n'){
            ++line;
            col = 0;
        }else{
            col ++;
        }
        (*index)++;
    }
    // parse any comements
    if(buff[*index] == ';'){
        while(
            buff[*index] != '\n' &&
            buff[*index] != '\0'
        ){
            if(buff[*index] == '\n'){
                ++line;
                col = 0;
            }else {
                col ++;
            }

            (*index)++;
        }
        // now there may be more space after that comment, recurse
        consume_whitespace(buff, index);
    }
}

char look_ahead(const char* buff, int file_len, int file_index, int n){
    if(file_index + n >= file_len) return '\0';
    return buff[file_index + n];
}


#define ADVANCE(n) do { file_index += n; col += n; } while(false);
#define LOOKAHEAD(n) (look_ahead(tu->buff, tu->filesize, file_index, n))
#define EMIT_TOKEN(type) list_append(out, (token_t) {line, token_begin_col, type, .literal.int_val=0})
#define EMIT_TOKEN_NUM(type, num) list_append(out, (token_t) {line, token_begin_col, type, .literal.int_val = num})
#define EMIT_TOKEN_STR(type, str) list_append(out, (token_t) {line, token_begin_col, type, .literal.string_value = str})



void parse_escape_characters(char* buff, int start_len) {
    int i = 0;
    int j = 0;

    while(i < start_len && buff[i] != '\0') {
        if(buff[i] == '\\' && buff[i+1] == 'n'){
            //printf("newline detected!");
            buff[j] = '\n';
            i+=2;
            j++;
        }else if(buff[i] == '\\' && buff[i+1] == 'r'){
            buff[j] = '\r';
            i+=2;
            j++;
        }else if(buff[i] == '\\' && buff[i+1] == 't'){
            buff[j] = '\t';
            i+=2;
            j++;
        }else if(buff[i] == '\\' && buff[i+1] == 'b'){
            buff[j] = '\b';
            i+=2;
            j++;
        }else if(buff[i] == '\\' && buff[i+1] == '\\'){
            buff[j] = '\\';
            i+=2;
            j++;
        } else {
            buff[j] = buff[i];
            i++;
            j++;
        }

    }

    buff[j] = '\0';

}


token_list_t* tokenize_buffer(translation_unit_t* tu){
    token_list_t* out = create_list(50);
    
    unsigned int file_index = 0;
    
    while(file_index < tu->filesize) {
        consume_whitespace(tu->buff, &file_index);
        unsigned int token_begin_col = col;
        if(LOOKAHEAD(0) == '.'){
            ADVANCE(1);

            int dir_start = file_index;
            if(!isalpha(LOOKAHEAD(0))) error("Expected directive name");

            while(isalpha(LOOKAHEAD(0))){
                ADVANCE(1);
            }
            int dir_len = file_index - dir_start;

            char* lexeme = (char*) malloc(sizeof(char) * (dir_len + 1));
            if(!lexeme) error("Failed to allocate memeory for directive");
            memcpy(lexeme, tu->buff + dir_start, dir_len);
            lexeme[dir_len] = '\0';

            token_type_t type = check_directive(lexeme);

            if(type == T_INVALID) error("Invalid directive! got: %s", lexeme);

            EMIT_TOKEN_STR(type, lexeme);
            continue;


        } else if(LOOKAHEAD(0) == ',') {
            ADVANCE(1);
            EMIT_TOKEN(T_COMMA);
            continue;
        } else if(tolower(LOOKAHEAD(0)) == 'r' && isdigit(LOOKAHEAD(1))){
            int register_num = LOOKAHEAD(1) - '0';
            if(register_num > 7) error("Invalid register! expected R0-R7 got R%d", register_num);

            EMIT_TOKEN_NUM(T_REGISTER, register_num);            
            ADVANCE(2);
            continue;
        } else if(LOOKAHEAD(0) == '#' || LOOKAHEAD(0) == 'x' || LOOKAHEAD(0) == 'X' || LOOKAHEAD(0) == '-' || LOOKAHEAD(0) == '+' || isdigit(LOOKAHEAD(0))){
            unsigned int base = 10;
            int sign = 1;

            if(LOOKAHEAD(0) == '#' || LOOKAHEAD(0) == 'x' || LOOKAHEAD(0) == 'X'){
                base = LOOKAHEAD(0) == '#' ? 10 : 16;
                ADVANCE(1);
            }
            if(LOOKAHEAD(0) == '-' || LOOKAHEAD(0) == '+'){
                sign = LOOKAHEAD(0) == '-' ? -1 : 1;
                ADVANCE(1)
            }

            if(!is_valid_digit(LOOKAHEAD(0), base)) error("expected number!");

            int val = 0;
            while(is_valid_digit(LOOKAHEAD(0), base)){
                int n = digit_to_int(LOOKAHEAD(0));
                val *= base;
                val += n;
                ADVANCE(1);
            }
            val *= sign;

            EMIT_TOKEN_NUM(T_NUMERIC_LITERAL, val);

            continue;
        } else if(is_identifier_char(LOOKAHEAD(0), true)){
            int ident_start = file_index;
            ADVANCE(1);
            while(is_identifier_char(LOOKAHEAD(0), false)){
                // can't be an instruction if its this long.
                if(file_index - ident_start > MAX_LABEL_LEN) {
                    error("Label too long! over MAX_LABEL_LEN (%d) characters. L:%d" , MAX_LABEL_LEN, line);
                }
                ADVANCE(1);
            }
            int ident_len = file_index - ident_start;
            
            char* lexeme = (char*) malloc(sizeof(char) * (ident_len + 1));
            if(!lexeme) error("Failed to allocate memeory for identifier");
            memcpy(lexeme, tu->buff + ident_start, ident_len);
            lexeme[ident_len] = '\0';

            // figure out if this is a label or instruction
            token_type_t type = check_mnemonic(lexeme);

            if(type == T_INVALID) {
                EMIT_TOKEN_STR(T_IDENTIFIER, lexeme);
            }else {
                if(type != T_BR){
                    EMIT_TOKEN(type);
                } else {
                    // BR is unconditional, same as BRnzp, so init all to 1
                    int n = ident_len == 2;
                    int z = ident_len == 2;
                    int p = ident_len == 2;

                    for(int i = 2; i < ident_len; i++) {
                        char flag = tolower(lexeme[i]);
                        if(flag == 'n') n = 1;
                        else if(flag == 'z') z = 1;
                        else if(flag == 'p') p = 1;
                    }

                    int br_flags = n * BRANCH_N + z * BRANCH_Z + p * BRANCH_P;
                    EMIT_TOKEN_NUM(T_BR, br_flags);
                }
            }
            
            continue;
        } else if(LOOKAHEAD(0) == '\"') {
            ADVANCE(1);
            int str_start = file_index;
            while(LOOKAHEAD(0) != '\0' && LOOKAHEAD(0) != '\n' && LOOKAHEAD(0) != '\"'){
                ADVANCE(1);
            }

            if(LOOKAHEAD(0) != '\"') error("Expected closing double quote. got: '%c'", LOOKAHEAD(0));

            int str_len = file_index - str_start;
            ADVANCE(1);

            char* lexeme = (char*) malloc(sizeof(char) * (str_len + 1));
            if(!lexeme) error("Failed to allocate memeory for string");
            memcpy(lexeme, tu->buff + str_start, str_len);
            lexeme[str_len] = '\0';

            parse_escape_characters(lexeme, str_len);

            EMIT_TOKEN_STR(T_STRING_LITERAL, lexeme);
            continue;
        } if (LOOKAHEAD(0) == '\0'){
            break;
        }

        printf("ERROR: invalid: v\n");
        error("invalid: %c%c%c", LOOKAHEAD(0), LOOKAHEAD(1), LOOKAHEAD(2));
    }

    return out;
}