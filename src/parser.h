#pragma once
#include "list.h"
#include "token.h"
#include "stdbool.h"
#include "tu.h"

typedef struct opcode_info {
    token_t* opcode;
    token_t* dr;
    token_t* sr1;

    union {
        token_t* sr2;

        union {
            token_t* imm5;
            token_t* offset6;
            token_t* trapvec8;
            token_t* pcoffset9;
        } immediate;
    } data2;

    bool use_immediate;

} opcode_info_t;


typedef struct directive_info {
    token_t* directive;
    token_t* literal;

} directive_info_t;


typedef enum body_type {
    TYPE_DIRECTIVE, TYPE_OPERATION
} body_type_t;

typedef struct asm_line {
    token_t* label;
    body_type_t type;

    union {
        opcode_info_t op;
        directive_info_t dir;
    } body;
    
} asm_line_t;


void print_asm(asm_line_t* line);

void parse(translation_unit_t* tu, token_list_t* tokens, const char* output_file);