#include "calc.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>

#include "defs.h"
#include "lexer.h"
#include "da.h"

enum add_op { ADD_OP_NONE, ADD_OP_PLUS, ADD_OP_MINUS };
enum sign { SIGN_NONE, SIGN_MINUS };
enum mult_op { MULT_OP_NONE, MULT_OP_MULT, MULT_OP_DIV, MULT_OP_MOD };

void calc_state_init(struct calc_state *state) {
    *state = (struct calc_state) {0};
    calc_defs_add_defaults(&state->defs);
}

void calc_state_free(struct calc_state *state) {
    calc_defs_free(&state->defs);
    da_free(&state->history);
}

static inline struct calc_error make_error(size_t pos, const char *msg) {
    return (struct calc_error) { .pos = pos, .msg = msg };
}

static bool parse_add_expr(
    double *result, struct calc_error *error,
    struct calc_state *state, struct calc_lexer *lexer
);

static bool parse_num_expr(
    double *result, struct calc_error *error,
    struct calc_state *state, struct calc_lexer *lexer
) {
    if (lexer->token.kind == CALC_TOKEN_HISTORY) {
        int idx = lexer->token.index;
        if (idx < 0) {
            idx = (int) state->history.len + idx;
        }
        if (idx < 0 || idx >= (int) state->history.len) {
            *error = make_error(lexer->token.start_pos, "history index out of range");
            return false;
        }
        *result = state->history.items[idx];

        if (!calc_lexer_next(lexer, error)) return false;

        return true;
    } else if (lexer->token.kind == CALC_TOKEN_NUMBER) {
        *result = lexer->token.value;

        if (!calc_lexer_next(lexer, error)) return false;

        return true;
    } else if (lexer->token.kind == CALC_TOKEN_OPAREN) {
        if (!calc_lexer_next(lexer, error)) return false;

        if (!parse_add_expr(result, error, state, lexer)) return false;

        if (lexer->token.kind != CALC_TOKEN_CPAREN) {
            *error = make_error(
                lexer->token.start_pos,
                "expected operator or close parenthesis"
            );
            return false;
        }

        if (!calc_lexer_next(lexer, error)) return false;

        return true;
    } else if (lexer->token.kind == CALC_TOKEN_IDENT) {

        struct calc_def def = calc_defs_get(&state->defs, lexer->token.str, lexer->token.n);

        if (def.kind == CALC_DEF_NONE) {
            *error = make_error(lexer->token.start_pos, "undefined variable");
            return false;
        }

        if (def.kind == CALC_DEF_NUM) {
            *result = def.number;

            if (!calc_lexer_next(lexer, error)) return false;

            return true;
        } else {
            fn_ptr fn = def.fn;

            if (!calc_lexer_next(lexer, error)) return false;

            if (lexer->token.kind != CALC_TOKEN_OPAREN) {
                *error = make_error(lexer->token.start_pos, "expected open parenthesis");
                return false;
            }

            if (!calc_lexer_next(lexer, error)) return false;

            double x;
            if (!parse_add_expr(&x, error, state, lexer)) return false;

            if (lexer->token.kind != CALC_TOKEN_CPAREN) {
                *error = make_error(
                    lexer->token.start_pos,
                    "expected operator or close parenthesis"
                );
                return false;
            }

            if (!calc_lexer_next(lexer, error)) return false;
            
            *result = fn(x);
            return true;
        }
    } else {
        *error = make_error(
            lexer->token.start_pos,
            "expected number, open parenthesis or function"
        );
        return false;
    }
}

static bool parse_mult_op(
    enum mult_op *result, struct calc_error *error,
    struct calc_lexer *lexer
) {
    if (lexer->token.kind == CALC_TOKEN_MULT) {
        if (!calc_lexer_next(lexer, error)) return false;

        *result = MULT_OP_MULT;
        return true;
    } else if (lexer->token.kind == CALC_TOKEN_DIV) {
        if (!calc_lexer_next(lexer, error)) return false;

        *result = MULT_OP_DIV;
        return true;
    } else if (lexer->token.kind == CALC_TOKEN_MOD) {
        if (!calc_lexer_next(lexer, error)) return false;

        *result = MULT_OP_MOD;
        return true;
    } else {
        *result = MULT_OP_NONE;
        return true;
    }
}

static bool parse_exp_expr(
    double *result, struct calc_error *error,
    struct calc_state *state, struct calc_lexer *lexer
) {
    double x;
    if (!parse_num_expr(&x,error, state, lexer)) return false;

    if (lexer->token.kind == CALC_TOKEN_EXP) {
        if (!calc_lexer_next(lexer, error)) return false;

        double y;
        if (!parse_exp_expr(&y, error, state, lexer)) return false;

        x = pow(x, y);
    }

    *result = x;
    return true;
}

static bool parse_mult_expr(
    double *result, struct calc_error *error,
    struct calc_state *state, struct calc_lexer *lexer
) {
    double x;
    if (!parse_exp_expr(&x, error, state, lexer)) return false;

    while (true) {
        enum mult_op op;
        if (!parse_mult_op(&op, error, lexer)) return false;

        if (op == MULT_OP_NONE) break;

        double y;
        if (!parse_exp_expr(&y, error, state, lexer)) return false;

        switch (op) {
            case MULT_OP_MULT: x *= y; break;
            case MULT_OP_DIV: x /= y; break;
            case MULT_OP_MOD: x = fmod(x, y); break;
            default:
                fprintf(stderr, "%s:%d: unreachable: mult_op\n", __FILE__, __LINE__);
                abort();
        }
    }

    *result = x;
    return true;
}

static bool parse_add_op(
    enum add_op *result, struct calc_error *error,
    struct calc_lexer *lexer
) {
    if (lexer->token.kind == CALC_TOKEN_PLUS) {
        if (!calc_lexer_next(lexer, error)) return false;
        *result = ADD_OP_PLUS;
        return true;
    } else if (lexer->token.kind == CALC_TOKEN_MINUS) {
        if (!calc_lexer_next(lexer, error)) return false;
        *result = ADD_OP_MINUS;
        return true;
    } else {
        *result = ADD_OP_NONE;
        return true;
    }
}

static bool parse_sign(
    enum sign *result, struct calc_error *error,
    struct calc_lexer *lexer
) {
    if (lexer->token.kind == CALC_TOKEN_MINUS) {
        if (!calc_lexer_next(lexer, error)) return false;
        *result = SIGN_MINUS;
        return true;
    } else {
        *result = SIGN_NONE;
        return true;
    }
}

static bool parse_add_expr(
    double *result, struct calc_error *error,
    struct calc_state *state, struct calc_lexer *lexer
) {
    enum sign sign;
    if (!parse_sign(&sign, error, lexer)) return false;

    double x;
    if (!parse_mult_expr(&x, error, state, lexer)) return false;

    if (sign == SIGN_MINUS) x = -x;

    while (true) {
        enum add_op op;
        if (!parse_add_op(&op, error, lexer)) return false;

        if (op == ADD_OP_NONE) break;

        double y;
        if (!parse_mult_expr(&y, error, state, lexer)) return false;

        x = (op == ADD_OP_PLUS) ? x + y : x - y;
    }

    *result = x;
    return true;
}

bool calc(
    double *result, struct calc_error *error,
    struct calc_state *state, const char *line
) {
    struct calc_lexer lexer;
    if (!calc_make_lexer(&lexer, error, line)) return false;

    bool def = false;
    const char *str; size_t n;

    if (lexer.token.kind == CALC_TOKEN_IDENT) {
        struct calc_lexer lexer_copy = lexer;

        str = lexer.token.str;
        n = lexer.token.n;

        if (!calc_lexer_next(&lexer, error)) return false;

        if (lexer.token.kind == CALC_TOKEN_EQUAL) {
            def = true;
            if (!calc_lexer_next(&lexer, error)) return false;
        } else {
            lexer = lexer_copy;
        }
    }

    if (!parse_add_expr(result, error, state, &lexer)) return false;

    if (lexer.token.kind != CALC_TOKEN_END) {
        *error = make_error(
            lexer.token.start_pos,
            "expected operator or end of input"
        );
        return false;
    }

    da_append(&state->history, *result);

    if (def) {
        struct calc_def def = { .kind = CALC_DEF_NUM, .number = *result };
        calc_defs_set(&state->defs, str, n, def);
    }

    return true;
}

