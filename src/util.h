#pragma once

#include <stdbool.h>
#include <stdio.h>
#include "tu.h"
#include "token.h"


extern const char* token_names[];

void timer_reset();

double timer_elapsed();


void token_print(token_t t);

void error(const char* errmsg, ...);

void error_token(translation_unit_t tu, token_t* t, const char* errmsg, ...);

void print_line(translation_unit_t tu, unsigned int line_);

int digit_to_int(char c);

bool is_identifier_char(char c, bool is_first);

bool is_valid_digit(char c, int base);