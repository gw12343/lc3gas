#include "parser.h"
#include "list.h"
#include "stdio.h"
#include "token.h"
#include "util.h"
#include <stdarg.h>
#include "parse_tools.h"
#include "string.h"
#include "hashmap.h"


typedef enum pass {
    PASS_GEN_ST, PASS_EMIT_OBJ
} pass_t;

static symbol_map_t* symt = NULL;


#define RAM_SIZE (65536u)

static int obj_index = 0;
unsigned char obj_out[RAM_SIZE];

void emit_word(int i) {
    obj_out[obj_index++] = (i >> 8) & 0b11111111;
    obj_out[obj_index++] = (i >> 0) & 0b11111111;
}


void parse_unexpected_instruction(token_t* mnemonic, pass_t pass) {
    error_token(*context, mnemonic, "Unexpected instruction! pass %d", (int)pass + 1);
}

void parse_add_and(token_t* mnemonic, pass_t pass) {
    token_t* dr = consume(T_REGISTER, "expected register");
    consume(T_COMMA, "expected comma");
    token_t* sr1 = consume(T_REGISTER, "expected register");
    consume(T_COMMA, "expected comma");
    
    token_t* sr2 = NULL;
    bool is_lit = false;
    if(match(T_REGISTER)){
        is_lit = false;
        sr2 = consumenext();
    }else if(match(T_NUMERIC_LITERAL)) {
        //TODO assure 5 bits
        is_lit = true;
        sr2 = consumenext();
    }else {
        error_token(*context, consumenext(), "expected register or immediate");
    }

    if(pass == PASS_EMIT_OBJ){
        unsigned int output = 0;
        
        int opcode = mnemonic->type == T_ADD ? 1 : 5;
        int dr_index = dr->literal.int_val;
        int sr1_index = sr1->literal.int_val;

        output |= (opcode << 12);
        output |= (dr_index) << 9;
        output |= (sr1_index << 6);

        if(is_lit) {
            output |= (sr2->literal.int_val & 0b11111);
            output |= 0b100000;
        }else {
            output |= (sr2->literal.int_val) & 0b111;
        }
        emit_word(output);
    }

    addr++;
}

void parse_not(token_t* mnemonic, pass_t pass) {
    (void)mnemonic; // silence unsued warning.
    token_t* dr = consume(T_REGISTER, "expected register");
    consume(T_COMMA, "expected comma");
    token_t* sr = consume(T_REGISTER, "expected register");
    
    if(pass == PASS_EMIT_OBJ){
        unsigned int output = 0;
        
        int opcode = 9;
        int dr_index = dr->literal.int_val;
        int sr_index = sr->literal.int_val;

        output |= (opcode << 12);
        output |= (dr_index) << 9;
        output |= (sr_index << 6);
        output |= 0b111111;

        emit_word(output);
    }

    addr++;
}

void parse_direct_or_indirect(token_t* mnemonic, pass_t pass) {
    token_t* reg1 = consume(T_REGISTER, "expected register");
    consume(T_COMMA, "expected comma");
    token_t* label = consume(T_IDENTIFIER, "expected label");
    
    if(pass == PASS_EMIT_OBJ){
        unsigned int output = 0;
        
        int opcode = 0;
        if(mnemonic->type == T_LD) {
            opcode = 2;
        } else if(mnemonic->type == T_LDI) {
            opcode = 10;
        } else if(mnemonic->type == T_LEA) {
            opcode = 14;
        } else if(mnemonic->type == T_ST) {
            opcode = 3;
        } else if(mnemonic->type == T_STI) {
            opcode = 11;
        } else {
            error_token(*context, mnemonic, "invalid type here");
        }

        int dr_sr_index = reg1->literal.int_val;
        address_t label_addr = map_search(symt, label->literal.string_value);
        if(label_addr == ADDRESS_NONE) error_token(*context, label, "Undefined label!");
        int offset = label_addr - addr;

        output |= (opcode << 12);
        output |= (dr_sr_index) << 9;
        output |= (offset & 0b111111111);

        emit_word(output);
    }

    addr++;
}

void parse_base_offset(token_t* mnemonic, pass_t pass) {
    token_t* reg = consume(T_REGISTER, "expected register");
    consume(T_COMMA, "expected comma");
    token_t* base = consume(T_REGISTER, "expected register");
    consume(T_COMMA, "expected comma");
    token_t* offset = consume(T_NUMERIC_LITERAL, "expected offset");
    
    if(pass == PASS_EMIT_OBJ){
        unsigned int output = 0;
        
        int opcode = 0;
        if(mnemonic->type == T_LDR) {
            opcode = 6;
        } else if(mnemonic->type == T_STR) {
            opcode = 7;
        }  else {
            error_token(*context, mnemonic, "invalid type here");
        }

        int dr_sr_index = reg->literal.int_val;
        int base_index = base->literal.int_val;
        int offset_val = offset->literal.int_val;

        output |= (opcode << 12);
        output |= (dr_sr_index) << 9;
        output |= (base_index) << 6;
        output |= (offset_val & 0b111111);

        emit_word(output);
    }


    addr++;
}

void parse_branch_or_jump(token_t* mnemonic, pass_t pass) {
    token_t* reg = NULL;
    token_t* label = NULL;
    if(mnemonic->type == T_JMP || mnemonic->type == T_JSRR){
        reg = consume(T_REGISTER, "expected register");
    }else {
        if(match(T_IDENTIFIER)){
            label = consume(T_IDENTIFIER, "expected label");
        }else {
            label = consume(T_NUMERIC_LITERAL, "expected pc offset");
        }
    }

    if(pass == PASS_EMIT_OBJ){
        unsigned int output = 0;
        
        int opcode = 0;
        if(mnemonic->type == T_BR) {
            opcode = 0;
        } else if(mnemonic->type == T_JMP) {
            opcode = 12;
        } else if(mnemonic->type == T_JSR) {
            opcode = 4;
        } else if(mnemonic->type == T_JSRR) {
            opcode = 4;
        } else {
            error_token(*context, mnemonic, "invalid type here");
        }

        
        output |= (opcode << 12);

        if(mnemonic->type == T_BR || mnemonic->type == T_JSR) {
            int offset = 0;

            if(label->type == T_IDENTIFIER){
                address_t label_addr = map_search(symt, label->literal.string_value);
                if(label_addr == ADDRESS_NONE) error_token(*context, label, "Undefined label!");
                offset = label_addr - addr; // verify fits in 9 or 11 bits accordingly
            }else {
                offset = label->literal.int_val;
            }

            if(mnemonic->type == T_BR){
                output |= offset &= 0b111111111;

                int br_conditions = mnemonic->literal.int_val;

                output |= ((br_conditions & BRANCH_N) != 0) << 11;
                output |= ((br_conditions & BRANCH_Z) != 0) << 10;
                output |= ((br_conditions & BRANCH_P) != 0) << 9;

            } else {
                output |= offset &= 0b11111111111;
                output |= 1 << 11;
            }
        } else if(mnemonic->type == T_JMP || mnemonic->type == T_JSRR){
            int base_index = reg->literal.int_val;

            output |= base_index << 6;
        }

        emit_word(output);
    }
    
    addr++;
}

void parse_implicit(token_t* mnemonic, pass_t pass) {
    if(pass == PASS_EMIT_OBJ) {
        int output = 0;

        int opc = 0;
        
        bool is_pseudo_op = false;
        int trap_code = 0;
        
        if(mnemonic->type == T_RET) {
            opc = 12; // jmp r7
        } else if (mnemonic->type == T_RTI) {
            opc = 8;
        } else if (mnemonic->type == T_GETC) {
            opc = 15;
            is_pseudo_op = true;
            trap_code = 0x20;
        } else if (mnemonic->type == T_OUT) {
            opc = 15;
            is_pseudo_op = true;
            trap_code = 0x21;
        } else if (mnemonic->type == T_PUTS) {
            opc = 15;
            is_pseudo_op = true;
            trap_code = 0x22;
        } else if (mnemonic->type == T_IN) {
            opc = 15;
            is_pseudo_op = true;
            trap_code = 0x23;
        } else if (mnemonic->type == T_PUTSP) {
            opc = 15;
            is_pseudo_op = true;
            trap_code = 0x24;
        } else if (mnemonic->type == T_HALT) {
            opc = 15;
            is_pseudo_op = true;
            trap_code = 0x25;
        }

        output |= (opc << 12);

        if(is_pseudo_op) {
            output |= trap_code & 0b11111111;
        }else if(mnemonic->type == T_RET) {
            int return_address_reg = 7;

            output |= return_address_reg << 6;
        }

        emit_word(output);
    }

    addr++;
}

void parse_trap(token_t* mnemonic, pass_t pass) {
    (void)mnemonic; // silence unsued warning.
    token_t* trap_index = consume(T_NUMERIC_LITERAL, "expect trap index");
    
    if(pass == PASS_EMIT_OBJ) {
        int output = 0;
        int opc = 15;
        int trap_code = trap_index->literal.int_val;

        output |= (opc << 12);
        output |= trap_code & 0b11111111;
        
        emit_word(output);
    }
    
    addr++;
}

void parse_directive(token_t* mnemonic, pass_t pass) {
    if(pass == PASS_GEN_ST) {
        if(mnemonic->type != T_END){
            token_t* operand = consumenext();
            if(mnemonic->type == T_ORIG) {
                addr = operand->literal.int_val;
            }else if (mnemonic->type == T_STRINGZ) {
                addr += strlen(operand->literal.string_value) + 1;
            }else if (mnemonic->type == T_BLKW) {
                addr += operand->literal.int_val;
            }else if (mnemonic->type == T_FILL) {
                addr++;
            }
        }
    } else {
        if(mnemonic->type != T_END){
            token_t* operand = consumenext();
            if(mnemonic->type == T_ORIG) {
                emit_word(operand->literal.int_val);
                addr = operand->literal.int_val + 1;
                //TODO insert padding
            }else if (mnemonic->type == T_STRINGZ) {
                int len = strlen(operand->literal.string_value) + 1;

                for(int i = 0; i < len; i++){
                    emit_word(operand->literal.string_value[i]);
                }
                addr += len;
            }else if (mnemonic->type == T_BLKW) {
                for(int i = 0; i < operand->literal.int_val; i++){
                    emit_word(0);
                }
                addr += operand->literal.int_val;
            }else if (mnemonic->type == T_FILL) {
                emit_word(operand->literal.int_val);
                addr++;
            }
        }
    }
}



typedef void (*parse_function_array_t[T_IDENTIFIER - T_INVALID])(token_t*, pass_t);

static parse_function_array_t parse_functions = {
    parse_unexpected_instruction,
    parse_unexpected_instruction,
    parse_unexpected_instruction,
    parse_unexpected_instruction,
    parse_add_and,
    parse_add_and,
    parse_branch_or_jump,
    parse_branch_or_jump,
    parse_branch_or_jump,
    parse_branch_or_jump,
    parse_direct_or_indirect,
    parse_direct_or_indirect,
    parse_base_offset,
    parse_direct_or_indirect,
    parse_not,
    parse_implicit,
    parse_implicit,
    parse_direct_or_indirect,
    parse_direct_or_indirect,
    parse_base_offset,
    parse_trap,
    parse_implicit,
    parse_implicit,
    parse_implicit,
    parse_implicit,
    parse_implicit,
    parse_implicit,
    parse_directive,
    parse_directive,
    parse_directive,
    parse_directive,
    parse_directive,
    parse_unexpected_instruction,
};



void pass1() {
    token_index = 0;
    addr = 0;
    while (token_index < program->size) {
        token_t* directive_or_opc = NULL;

        if(match(T_IDENTIFIER)) {
            token_t* label = consumenext();
            const char* label_name = label->literal.string_value;
            map_insert(symt, label_name, addr);
            // TODO output symtable if wanted
            //printf("label: %*s    %04x\n", 25, label_name, addr);
        }
        if(match(T_IDENTIFIER)) continue;

        if(nexttype() >= T_ADD && nexttype() <= T_END) {
            directive_or_opc = consumenext();
            parse_functions[directive_or_opc->type](directive_or_opc, PASS_GEN_ST);
        }else {
            error_token(*context, consumenext(), "Expected directive or instrution!");
        }
    }
}

void pass2() {
    token_index = 0;
    // now represents the location of the PC (one past the current instruction)
    addr = 1;

    while (token_index < program->size) {
        // Labels do not result in anything being emmited
        while(match(T_IDENTIFIER)) {
            consumenext();
        }

        if(nexttype() >= T_ADD && nexttype() <= T_END) {
            token_t* directive_or_opc = consumenext();
            parse_functions[directive_or_opc->type](directive_or_opc, PASS_EMIT_OBJ);
        }else {
            error_token(*context, consumenext(), "Expected directive or instrution!");
        }
    }
}


void parse(translation_unit_t* tu, token_list_t* tokens, const char* output_file) {
    context = tu;
    program = tokens;

    for(unsigned int i = 0; i < RAM_SIZE; i++){
        obj_out[i] = 0;
    }

    symt = create_map();

    pass1();

    obj_index = 0;
    pass2();

    FILE* output = fopen(output_file, "wb");
    if(output == NULL) error("failed to open output file");

    size_t bytes = fwrite(obj_out, sizeof(unsigned char), obj_index, output);
    if(bytes != (size_t)obj_index) error("Failed to write all bytes to file. Expected %d, got %d", obj_index, bytes);

    fclose(output);

    free_map(symt);
}