#pragma once

#include "token.h"
#include "parser.h"


extern int token_index;
extern int addr;
extern token_list_t* program;
extern translation_unit_t* context;

void print_asm(asm_line_t* line);

token_t* consume(token_type_t type, const char* errmsg);

token_t* consumenext();

token_type_t nexttype();

bool match(token_type_t type);

bool matchany(int count, ...);