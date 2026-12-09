#include "hashmap.h"
#include "stdlib.h"
#include "util.h"
#include "string.h"

// DJB2 Hash function, wikipedia
hash_t hash_string(const char* str) {
    hash_t hash = 5381;
    while(*str != 0) {
        hash *= 33;
        hash += *str;
        str++;
    }
    return hash;
}

symbol_map_t* create_map() {
    symbol_map_t* map = (symbol_map_t*) malloc(sizeof(symbol_map_t));
    if(!map) error("Failed to allocate memory for symbol map");

    for(int i = 0; i < NUM_BUCKETS; i++){
        map->buckets[i].capacity = START_BUCKET_LENGTH;
        map->buckets[i].size = 0;
        map->buckets[i].data = (symbol_pair_t*) malloc(START_BUCKET_LENGTH * sizeof(symbol_pair_t));
        if(!map->buckets[i].data) error("Failed to allocate memory for symbol pair");
    }

    return map;
}

void free_map(symbol_map_t* map) {
    for(unsigned int i = 0; i < NUM_BUCKETS; i++) {
        free(map->buckets[i].data);
    }
    free(map);
}


void map_insert(symbol_map_t* map, const char* label, address_t address) {
    hash_t hash = hash_string(label);
    int ix = hash % NUM_BUCKETS;
    pair_list_t* bucket = &map->buckets[ix];

    //printf("inserting %lx      into %d\n", hash, ix);
    //printf("bucket null? %p\n", bucket);
    //printf("bucket null? %d\n", bucket->data == NULL);
    if(bucket->size >= bucket->capacity){
        int new_cap = bucket->capacity * BUCKET_SCALE_FACTOR;
        //printf("bucket %d needs resizing. old: %d new: %d\n", ix, bucket->capacity, new_cap);

        symbol_pair_t* new_data = (symbol_pair_t*)realloc(bucket->data, new_cap * sizeof(symbol_pair_t));

        if(!new_data) error("failed to relloc for symbol table.");

        bucket->capacity = new_cap;
        bucket->data = new_data;

        *(bucket->data + bucket->size) = (symbol_pair_t) { hash, label, address };
        bucket->size++;
    } else {
        //printf("bucket %d didnt need resizing.  cap: %d,  size : %d\n", ix, bucket->capacity,  bucket->size);
        *(bucket->data + bucket->size) = (symbol_pair_t) { hash, label, address };
        
        bucket->size++;
    }
}

address_t map_search(symbol_map_t* map, const char* label) {
    hash_t hash = hash_string(label);
    int ix = hash % NUM_BUCKETS;
    pair_list_t* bucket = &map->buckets[ix];

    //printf("checking bucket %d for '%s'\n", ix, label);
    //printf("bucket %d size: %d\n", ix, bucket->size);

    for(int i = 0; i < bucket->size; i++) {
        symbol_pair_t* p = bucket->data + i;
        //printf("comparing: %s, %s\n", label, p->label_str);
        if(p->label_hash != hash) continue;
        if(strcmp(label, p->label_str) != 0) continue;

        return p->address;
    }

    return ADDRESS_NONE;
}

bool map_present(symbol_map_t* map, const char* label) {
    hash_t hash = hash_string(label);
    int ix = hash % NUM_BUCKETS;
    pair_list_t* bucket = &map->buckets[ix];

    for(int i = 0; i < bucket->size; i++) {
        symbol_pair_t* p = bucket->data + i;
        if(p->label_hash != hash) continue;
        if(strcmp(label, p->label_str) != 0) continue;

        return true;
    }

    return false;
}