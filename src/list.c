#include "list.h"
#include <stdlib.h>
#include "token.h"
#include "util.h"


// new capacity / old capacity
#define RESIZE_CONSTANT (2u)


token_list_t* create_list(int start_cap) {
    token_list_t* l = (token_list_t*) malloc(sizeof(token_list_t));
    if(!l) error("Failed to allocate memeory for token list");

    l->capacity = start_cap;
    l->size = 0;

    void* data = malloc(sizeof(token_t) * start_cap);
    if(!data) error("Failed to allocate memeory for token list");

    l->data = data;

    return l;
}

void free_list(token_list_t* l) {
    l->size = 0;
    l->capacity = 0;
    free(l->data);
    l->data = NULL;
    free(l);
}


void list_append(token_list_t* l, token_t t) {
    if(l->size >= l->capacity){
        int new_cap = l->capacity * RESIZE_CONSTANT;
        //printf("need resize %d. size: %d, cap: %d\n",new_cap,  l->size, l->capacity);


        void* new_data = realloc(l->data, new_cap * sizeof(token_t));
        if(!new_data) error("Failed to realloc token list.");

        l->data = new_data;
        l->capacity = new_cap;
        
        *(((token_t*)l->data) + l->size) = t;
        l->size ++;
    }else {
        //printf("no resize needed. size: %d, cap: %d\n", l->size, l->capacity);
        *(((token_t*)l->data) + l->size) = t;
        l->size ++;
    }
}

token_t list_get(token_list_t* l, int index) {
    if(index < 0 || index >= l->size) error("invalid index into token list. size: %d, got: %d", l->size, index);
    token_t* data = (token_t*)l->data;
    return *(data + index);
}

token_t* list_getp(token_list_t* l, int index) {
    if(index < 0 || index >= l->size) error("invalid index into token list. size: %d, got: %d", l->size, index);
    token_t* data = (token_t*)l->data;
    return data + index;
}