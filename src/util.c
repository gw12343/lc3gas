#include "util.h"
#include "token.h"
#include "tu.h"
#include <assert.h>
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "time.h"


static struct timespec time_begin;
static struct timespec time_curr;


void timer_reset() {
    timespec_get(&time_begin, TIME_UTC);
}

double timer_elapsed() {
    timespec_get(&time_curr, TIME_UTC);
    double diff = (double)(time_curr.tv_nsec - time_begin.tv_nsec) / 1e9;
    return diff;
}


void token_print(token_t t) {
    if(t.type == T_NUMERIC_LITERAL){
        printf("[type=\"%s\", line=%d, col=%d,  lit=  %d = x%x ]\n", token_names[t.type], t.line, t.col, t.literal.int_val, t.literal.int_val);
    }else if(t.type == T_STRING_LITERAL || t.type == T_IDENTIFIER){
        printf("[type=\"%s\", line=%d, col=%d,  lit=%s]\n", token_names[t.type], t.line, t.col, t.literal.string_value);
    }else if(t.type == T_REGISTER){
        printf("[type=\"%s\", line=%d, col=%d,  reg=R%d]\n", token_names[t.type], t.line, t.col, t.literal.int_val);
    }else if (t.type == T_BR) {
        printf("[type=\"%s\", line=%d, col=%d,           flags:  n=%d z=%d p=%d]\n", token_names[t.type], t.line, t.col, (t.literal.int_val & BRANCH_N) >> 2, (t.literal.int_val & BRANCH_Z) >> 1, t.literal.int_val & BRANCH_P);
    }else {
        printf("[type=\"%s\", line=%d, col=%d]\n", token_names[t.type], t.line, t.col);
    }
}


void verror(const char* errmsg, va_list args) {
    fprintf(stderr, "\n\nERROR: ");
    vfprintf(stderr, errmsg, args);
    fprintf(stderr, "\n");
    exit(EXIT_FAILURE);
}

void error(const char* errmsg, ...) {
    va_list vl;
    va_start(vl, errmsg);
    verror(errmsg, vl);
    va_end(vl);
}


void verror_token(translation_unit_t tu, token_t* t, const char* errmsg, va_list args) {
    fprintf(stderr, "\n\n%s:%d:%d: error: ", tu.fname, t->line, t->col + 1);
    vfprintf(stderr, errmsg, args);
    fprintf(stderr, "\n\n");

    if(t->line > 1)print_line(tu, t->line - 1);
    print_line(tu, t->line);
    fprintf(stderr, "%*s^^^\n", 6 + t->col, "");
    fprintf(stderr, "%*s^^^\n\n", 6 + t->col, "");
    exit(EXIT_FAILURE);
}

void error_token(translation_unit_t tu, token_t* t, const char* errmsg, ...) {
    va_list vl;
    va_start(vl, errmsg);
    verror_token(tu, t, errmsg, vl);
    va_end(vl);
}


void print_line(translation_unit_t tu, unsigned int line_) {
    unsigned int i = 0;
    unsigned int line = line_ - 1;

    while(i < tu.filesize && line > 0) {
        if(tu.buff[i] == '\n') line--;
        i++;
    }
    const char* start = tu.buff + i + 1; // first character of this line
    int line_len = 0;
    while(i + line_len < tu.filesize && tu.buff[i + line_len] != '\n' && tu.buff[i + line_len] != '\0'){
        line_len++;
    }
    
    
    printf("%3d | %.*s\n", line_, line_len, start - 1);
}

int digit_to_int(char c) {
    if(c >= '0' && c <= '9'){
        return c - '0';
    } else if(c >= 'a' && c <= 'f'){
        return c - 'a' + 10;
    } else if(c >= 'A' && c <= 'F'){
        return c - 'A' + 10;
    }
    return -1;
}

bool is_valid_digit(char c, int base) {
    c = tolower(c);
    if(base == 10) {
        return c >= '0' && c <= '9';
    } else if(base == 16){
        return (c >= '0' && c <= '9') || (c >= 'a' && c <=  'z');
    }

    return false;
}

bool is_identifier_char(char c, bool is_first) {
    if(isalpha(c) || c == '_') return true;
    return isdigit(c) && !is_first;
}