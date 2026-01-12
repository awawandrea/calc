#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>

enum calc_token_kind {
    CALC_TOKEN_NUMBER,
    CALC_TOKEN_EQUAL,
    CALC_TOKEN_IDENT,
    CALC_TOKEN_PLUS,
    CALC_TOKEN_MINUS,
    CALC_TOKEN_MULT,
    CALC_TOKEN_DIV,
    CALC_TOKEN_MOD,
    CALC_TOKEN_EXP,
    CALC_TOKEN_OPAREN,
    CALC_TOKEN_CPAREN,
    CALC_TOKEN_HISTORY,
    CALC_TOKEN_END,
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
    const char *msg;
};

bool calc_make_lexer(
    struct calc_lexer *lexer, struct calc_error *error,
    const char *line
);

bool calc_lexer_next(struct calc_lexer *lexer, struct calc_error *error);

#endif // #ifndef LEXER_H
