#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>

enum calc_token_kind {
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

struct calc_token {
    size_t start_pos;
    enum calc_token_kind kind;
    union {
        double value;
        struct { const char *str; size_t n; };
        int index;
    };
};

struct calc_lexer {
    const char *line;
    size_t pos;
    struct calc_token token;
};

struct calc_error {
    size_t pos;
    const char* msg;
};

bool calc_make_lexer(
    struct calc_lexer *lexer, struct calc_error *error,
    const char *line
);

bool calc_lexer_next(struct calc_lexer *lexer, struct calc_error *error);

#endif // #ifndef LEXER_H
