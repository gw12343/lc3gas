#include "matcher.h"
#include "stdlib.h"
#include "string.h"
#include "token.h"
#include "util.h"
#include <ctype.h>
#include <stdio.h>

// stores mnemonics or directives
// as lowercase characters
// from 0 to 25
typedef struct trie {
    // this node's character
    char c;
    // children (next characters)
    struct trie* children[26];
    // is this the end of an inserted string?
    bool is_full;
    // only meaningful if is_full is tree
    token_type_t type;
} trie_t;


// Returns true if the character is alphabetical,
// since our trie indexes 26 characters
bool valid_index(char c) {
    c = tolower(c);
    return !(c > 'z' || c < 'a');
}

// Maps characters to an index into a
// trie node's children array
int to_index(char c) {
    c = tolower(c);
    if(c > 'z' || c < 'a') error("invalid param given");
    return c - 'a';
}


static trie_t* root_mnemonics;
static trie_t* root_directives;


void add_string(trie_t* root, const char* str, token_type_t type) {
    int len = strlen(str);
    trie_t* curr = root;
    for(int i = 0; i < len; i ++) {
        char c = str[i];
        if(curr->children[to_index(c)] == NULL){
            trie_t* next = (trie_t*)calloc(1, sizeof(trie_t));
            if(!next) error("Failed to allocate memory for trie node");
            next->c = c;
            next->is_full = false;

            curr->children[to_index(c)] = next;
            curr = next;
        }else{
            curr = curr->children[to_index(c)];
        }
    }

    if(curr->is_full) error("Overwriting with string: %s", str);
    curr->is_full = true;
    curr->type = type;
}

// Checks whether a certain string is present
// in the trie. If it is, it returns the corresponding
// token type, otherwise T_INVALID if it is not present.
token_type_t check_string(trie_t* root, const char* str) {
    int len = strlen(str);
    trie_t* curr = root;

    for(int i = 0; i < len; i ++) {
        char c = str[i];

        if(!valid_index(c)) return T_INVALID;
        if(curr->children[to_index(c)] == NULL){
           return T_INVALID;
        }else{
            curr = curr->children[to_index(c)];
        }
    }

    return curr->is_full ? curr->type : T_INVALID;
}

token_type_t check_mnemonic(const char* str){
    return check_string(root_mnemonics, str);
}

token_type_t check_directive(const char* str){
    return check_string(root_directives, str);
}


void build_tries() {
    root_mnemonics = (trie_t*)calloc(1, sizeof(trie_t));
    root_directives = (trie_t*)calloc(1, sizeof(trie_t));
    if(!root_mnemonics || !root_directives) error("Failed to allocate memory for trie node");

    add_string(root_mnemonics, "ADD", T_ADD);
    add_string(root_mnemonics, "AND", T_AND);
    add_string(root_mnemonics, "NOT", T_NOT);
    add_string(root_mnemonics, "LD", T_LD);
    add_string(root_mnemonics, "LDI", T_LDI);
    add_string(root_mnemonics, "LDR", T_LDR);
    add_string(root_mnemonics, "LEA", T_LEA);
    add_string(root_mnemonics, "ST", T_ST);
    add_string(root_mnemonics, "STI", T_STI);
    add_string(root_mnemonics, "STR", T_STR);
    add_string(root_mnemonics, "BR", T_BR);

    add_string(root_mnemonics, "BRn", T_BR);
    add_string(root_mnemonics, "BRz", T_BR);
    add_string(root_mnemonics, "BRp", T_BR);
    add_string(root_mnemonics, "BRnz", T_BR);
    add_string(root_mnemonics, "BRnp", T_BR);
    add_string(root_mnemonics, "BRzp", T_BR);
    add_string(root_mnemonics, "BRnzp", T_BR);

    add_string(root_mnemonics, "JMP", T_JMP);
    add_string(root_mnemonics, "RET", T_RET);
    add_string(root_mnemonics, "JSR", T_JSR);
    add_string(root_mnemonics, "JSRR", T_JSRR);
    add_string(root_mnemonics, "TRAP", T_TRAP);
    add_string(root_mnemonics, "RTI", T_RTI);
    add_string(root_mnemonics, "GETC", T_GETC);
    add_string(root_mnemonics, "OUT", T_OUT);
    add_string(root_mnemonics, "PUTS", T_PUTS);
    add_string(root_mnemonics, "IN", T_IN);
    add_string(root_mnemonics, "PUTSP", T_PUTSP);
    add_string(root_mnemonics, "HALT", T_HALT);

    add_string(root_directives, "FILL", T_FILL);
    add_string(root_directives, "BLKW", T_BLKW);
    add_string(root_directives, "STRINGZ", T_STRINGZ);
    add_string(root_directives, "ORIG", T_ORIG);
    add_string(root_directives, "END", T_END);
}


// destroy all children then itself
void mtfree(trie_t* tree) {
    for(int i = 0; i < 26; ++i) {
        if(tree->children[i] == NULL) continue;
        mtfree(tree->children[i]);
    }
    free(tree);
}

// free all dynamically allocated parts of the trie, from the root
void free_tries() {
    mtfree(root_mnemonics);
}