#include "parse_tools.h"
#include "util.h"
#include <stdarg.h>
#include <stdio.h>
#include "lexer.h"

void print_asm(asm_line_t* line) {
    const char* label_str = line->label == NULL ? "" :line->label->literal.string_value;

    const char* prefix = line->type == TYPE_DIRECTIVE ? "." : "";

    const char* dirname_or_opcode = line->type == TYPE_DIRECTIVE ? line->body.dir.directive->literal.string_value :
                                                                    token_names[line->body.op.opcode->type];

    
    printf("|%*s  :  %s%s", MAX_LABEL_LEN, label_str, prefix,dirname_or_opcode);

    if(line->type == TYPE_DIRECTIVE) {
        if(line->body.dir.literal->type == T_STRING_LITERAL) {
            printf(" \'%s\'", line->body.dir.literal->literal.string_value);
        }else {
            printf(" %d", line->body.dir.literal->literal.int_val);
        }
    }else {
        token_type_t opcode = line->body.op.opcode->type;
        bool use_immediate = line->body.op.use_immediate;
        
        switch (opcode) {
            case T_ADD:
            case T_AND:
                if(use_immediate) {
                    printf(" R%d, %d", 
                        line->body.op.dr->literal.int_val,
                        line->body.op.data2.immediate.imm5->literal.int_val);
                } else {
                    printf(" R%d, R%d, R%d", 
                        line->body.op.dr->literal.int_val,
                        line->body.op.sr1->literal.int_val,
                        line->body.op.data2.sr2->literal.int_val
                    );
                }
                break;
            

            default:
                error("Unexpected instruction!");
        }
    }

    printf("\n");
}

int token_index = 0;
int addr = 0;
token_list_t* program = NULL;
translation_unit_t* context = NULL;

token_t* consume(token_type_t type, const char* errmsg) {
    if(token_index >= program->size) {
        error("hit end of file! %s", errmsg);
    }

    token_t* next = list_getp(program, token_index++);

    if(next->type != type) {
        error_token(*context, next, errmsg);
    }

    return next;
}

token_t* consumenext() {
    if(token_index >= program->size) {
        error("hit end of file!");
    }

    token_t* next = list_getp(program, token_index++);
    return next;
}

token_type_t nexttype() {
    if(token_index >= program->size) {
       return T_INVALID;
    }
    return list_getp(program, token_index)->type;
}


bool match(token_type_t type) {
    if(token_index >= program->size) {
       return false;
    }
    return list_getp(program, token_index)->type == type;
}


bool matchany(int count, ...) {
    va_list list;
    va_start(list, count);

    for(int i = 0; i < count; i++) {
        token_type_t type = va_arg(list, token_type_t);
        if(match(type)) return true;
    }

    va_end(list);
    return false;
}