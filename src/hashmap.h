#pragma once
#include "limits.h"
#include "stdbool.h"

#define NUM_BUCKETS (64u)
#define START_BUCKET_LENGTH (2u)
#define BUCKET_SCALE_FACTOR (2)

#define ADDRESS_NONE ((address_t)ULONG_MAX)

typedef unsigned long hash_t;
typedef unsigned long address_t;


typedef struct symbol_pair {
    // store hash to prevent comparing all whole strings
    hash_t label_hash;
    const char* label_str;

    address_t address;
} symbol_pair_t;

typedef struct pair_list{
    int size;
    int capacity;

    symbol_pair_t* data;
} pair_list_t;

typedef struct symbol_map {
    pair_list_t buckets[NUM_BUCKETS];
} symbol_map_t;



hash_t hash_string(const char* str);


symbol_map_t* create_map();

void free_map(symbol_map_t* map);

void map_insert(symbol_map_t* map, const char* label, address_t address);

address_t map_search(symbol_map_t* map, const char* label);

bool map_present(symbol_map_t* map, const char* label);