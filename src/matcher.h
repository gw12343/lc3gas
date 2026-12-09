#pragma once
#include "token.h"

token_type_t check_mnemonic(const char* str);
token_type_t check_directive(const char* str);


void build_tries(void);
void free_tries(void);