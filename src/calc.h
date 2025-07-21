#ifndef CALC_H
#define CALC_H

#include <stddef.h>

#include "lexer.h"
#include "defs.h"

struct calc_history {
    double* items;
    size_t len;
    size_t cap;
};

struct calc_state {
    struct calc_history history;
    struct defs defs;
};

struct calc_error {
    size_t pos;
    const char* msg;
};

struct calc_number {
    bool ok;
    union {
        double value;
        struct calc_error error;
    };
};

struct calc_number calc(struct calc_state* state, const char* line);

void calc_state_init(struct calc_state* state);

void calc_state_free(struct calc_state* state);

#endif // #ifndef CALC_H
