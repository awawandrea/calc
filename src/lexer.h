#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>

#include "identifiers.h"

struct lexer {
    const char* line;
    size_t pos;
};

struct lexer make_lexer(const char* line);

enum token_kind {
    TOKEN_NUMBER,
    TOKEN_FUNCTION,
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MULT,
    TOKEN_DIV,
    TOKEN_EXP,
    TOKEN_OPEN_PAREN,
    TOKEN_CLOSE_PAREN,
    TOKEN_HISTORY,
    TOKEN_END,
};

struct token {
    size_t start_pos;
    enum token_kind kind;
    union {
        double value;
        fn_ptr fn;
        size_t index;
    };
};

bool next_token(struct token* result, struct lexer* lexer);

void print_token(struct token* token, FILE* out);

const char* token_to_string(enum token_kind kind); 

#endif // #ifndef LEXER_H
