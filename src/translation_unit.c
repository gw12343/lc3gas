#include "tu.h"
#include "stdlib.h"
#include "util.h"


void load_tu(const char *file, translation_unit_t *out){
    FILE* fp;
    fp = fopen(file, "r");
    if(!fp) {
        error ("Failed to open file: %s", file);
    }
    out->fname = file;

    // seek end to find size of buffer
    fseek(fp, 0, SEEK_END);
    out->filesize = ftell(fp) + 1;
    // move back to start of file 
    fseek(fp, 0, SEEK_SET);

    out->buff = (char*)calloc(out->filesize, sizeof(char));
    if(!out->buff) {
        error("Failed to allocate memory for \"%s\". fsize: %d", file, out->filesize);
    }

    fread((void*)out->buff, out->filesize, 1, fp);
    fclose(fp);

    printf("Read %d bytes from \"%s\".\n", out->filesize, file);
}

void free_tu(translation_unit_t* tu) {
    free((void*)tu->buff);
}