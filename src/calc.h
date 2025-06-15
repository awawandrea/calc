#ifndef CALC_H
#define CALC_H

#include <stddef.h>

#include "lexer.h"

struct history {
    double* items;
    size_t len;
    size_t cap;
};

struct calc_state {
    struct lexer lexer;
    struct history history;
};

enum add_op { ADD_OP_NONE, ADD_OP_PLUS, ADD_OP_MINUS };
enum sign { SIGN_NONE, SIGN_MINUS };
enum mult_op { MULT_OP_NONE, MULT_OP_MULT, MULT_OP_DIV };

struct calc_result {
    enum {
        CALC_OK,
        CALC_ERROR,
    } kind;
    union {
        double value;
        enum mult_op mult_op;
        enum add_op add_op;
        enum sign sign;
        struct {
            size_t error_pos;
            const char* error_msg;
        };
    };
};

struct calc_result calc(struct calc_state* st, const char* line);

#endif // #ifndef CALC_H
