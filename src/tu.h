#pragma once

#include "stdbool.h"

typedef struct translation_unit {
    const char* buff;
    unsigned int filesize;
    const char* fname;
} translation_unit_t;

void  load_tu(const char* file, translation_unit_t* out);
void  free_tu(translation_unit_t* tu);