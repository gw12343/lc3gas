#pragma once
#include "token.h"

typedef struct token_list {
    int size;
    int capacity;
    void* data;
} token_list_t;


token_list_t* create_list(int start_cap);

void free_list(token_list_t* l);

void list_append(token_list_t* l, token_t t);

token_t list_get(token_list_t* l, int index);

token_t* list_getp(token_list_t* l, int index);