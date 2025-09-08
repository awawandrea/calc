#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>

enum token_kind {
    TOKEN_NUMBER,
    TOKEN_EQUAL,
    TOKEN_IDENT,
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MULT,
    TOKEN_DIV,
    TOKEN_MOD,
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
        struct { const char* str; size_t n; };
        int index;
    };
};

struct lexer {
    const char* line;
    size_t pos;
    struct token token;
};

bool make_lexer(struct lexer* lexer, const char* line);

bool lexer_next(struct lexer* lexer);

#endif // #ifndef LEXER_H
