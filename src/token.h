#pragma once

#define BRANCH_N (1u << 2u)
#define BRANCH_Z (1u << 1u)
#define BRANCH_P (1u << 0u)


typedef enum token_type {
    T_INVALID,
        
    T_COMMA,
    T_NUMERIC_LITERAL,
    T_STRING_LITERAL,

    T_ADD,
    T_AND,
    T_BR,
    T_JMP,
    T_JSR,
    T_JSRR,
    T_LD,
    T_LDI,
    T_LDR,
    T_LEA,
    T_NOT,
    T_RET,
    T_RTI,
    T_ST,
    T_STI,
    T_STR,
    T_TRAP,
    T_GETC,
    T_OUT,
    T_PUTS,
    T_IN,
    T_PUTSP,
    T_HALT,
    
    T_FILL,
    T_BLKW,
    T_STRINGZ,
    T_ORIG,
    T_END,

    T_REGISTER,

    T_IDENTIFIER
} token_type_t;

extern const char* token_names[T_IDENTIFIER + 1];


typedef struct token {
    int line;
    int col;
    
    token_type_t type;

    union {
        int   int_val;
        const char* string_value;
    } literal;
} token_t;
