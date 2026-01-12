#ifndef CALC_H
#define CALC_H

#include <stddef.h>

#include "lexer.h"
#include "defs.h"

struct calc_history {
    double *items;
    size_t len;
    size_t cap;
};

struct calc_state {
    struct calc_history history;
    struct calc_defs defs;
};

bool calc(
    double *result, struct calc_error *error,
    struct calc_state *state, const char *line
);

void calc_state_init(struct calc_state *state);

void calc_state_free(struct calc_state *state);

#endif // #ifndef CALC_H
