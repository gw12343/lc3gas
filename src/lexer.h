#pragma once
#include "token.h"
#include "tu.h"
#include "list.h"

token_list_t* tokenize_buffer(translation_unit_t* tu);

#define MAX_LABEL_LEN (50u)
