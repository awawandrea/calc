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

struct calc_sign {
    bool ok;
    union {
        enum sign sign;
        struct calc_error error;
    };
};

struct calc_add_op {
    bool ok;
    union {
        enum add_op add_op;
        struct calc_error error;
    };
};

struct calc_mult_op {
    bool ok;
    union {
        enum mult_op mult_op;
        struct calc_error error;
    };
};

struct calc_patch {
    bool ok;
    union {
        struct calc_error error;
    };
};

static inline struct calc_error error(size_t pos, const char* msg) {
    return (struct calc_error) { .pos = pos, .msg = msg };
}

static inline struct calc_number number_ok(double value) {
    return (struct calc_number) { .ok = true, .value = value };
}

static inline struct calc_number number_error(struct calc_error error) {
    return (struct calc_number) { .ok = false, .error = error };
}

static inline struct calc_add_op add_op_ok(enum add_op add_op) {
    return (struct calc_add_op) { .ok = true, .add_op = add_op };
}

static inline struct calc_add_op add_op_error(struct calc_error error) {
    return (struct calc_add_op) { .ok = false, .error = error };
}

static inline struct calc_sign sign_ok(enum sign sign) {
    return (struct calc_sign) { .ok = true, .sign = sign };
}

static inline struct calc_sign sign_error(struct calc_error error) {
    return (struct calc_sign) { .ok = false, .error = error };
}

static inline struct calc_mult_op mult_op_ok(enum mult_op mult_op) {
    return (struct calc_mult_op) { .ok = true, .mult_op = mult_op };
}

static inline struct calc_mult_op mult_op_error(struct calc_error error) {
    return (struct calc_mult_op) { .ok = false, .error = error };
}

static inline struct calc_error lexer_error(size_t pos) {
    return (struct calc_error) {.pos = pos, .msg = "could not parse token"};
}

void calc_state_init(struct calc_state *state) {
    *state = (struct calc_state) {0};
    defs_add_defaults(&state->defs);
}

void calc_state_free(struct calc_state *state) {
    defs_free(&state->defs);
    da_free(&state->history);
}

static struct calc_number parse_add_expr(struct calc_state* state, struct lexer* lexer);

static struct calc_number parse_num_expr(struct calc_state* state, struct lexer* lexer) {
    if (lexer->token.kind == TOKEN_HISTORY) {
        int idx = lexer->token.index;
        if (idx < 0) {
            idx = (int) state->history.len + idx;
        }
        if (idx < 0 || idx >= (int) state->history.len) {
            return number_error(error(lexer->token.start_pos, "history index out of range"));
        }
        double result = state->history.items[idx];

        if (!lexer_next(lexer)) return number_error(lexer_error(lexer->pos));

        return number_ok(result);
    } else if (lexer->token.kind == TOKEN_NUMBER) {
        double x = lexer->token.value;

        if (!lexer_next(lexer)) return number_error(lexer_error(lexer->pos));

        return number_ok(x);
    } else if (lexer->token.kind == TOKEN_OPEN_PAREN) {
        if (!lexer_next(lexer)) return number_error(lexer_error(lexer->pos));

        struct calc_number result = parse_add_expr(state, lexer);
        if (!result.ok) return result;

        if (lexer->token.kind != TOKEN_CLOSE_PAREN) {
            return number_error(error(
                lexer->token.start_pos,
                "expected operator or close parenthesis"
            ));
        }

        if (!lexer_next(lexer)) return number_error(lexer_error(lexer->pos));

        return result;
    } else if (lexer->token.kind == TOKEN_IDENT) {

        struct def_value def_value = defs_get(&state->defs, lexer->token.str, lexer->token.n);

        if (def_value.kind == DEF_NONE) {
            return number_error(error(lexer->token.start_pos, "undefined variable"));
        }

        if (def_value.kind == DEF_NUM) {
            double x = def_value.number;

            if (!lexer_next(lexer)) return number_error(lexer_error(lexer->pos));

            return number_ok(x);
        } else {
            fn_ptr fn = def_value.fn;

            if (!lexer_next(lexer)) return number_error(lexer_error(lexer->pos));

            if (lexer->token.kind != TOKEN_OPEN_PAREN) {
                return number_error(error(lexer->token.start_pos, "expected open parenthesis"));
            }

            if (!lexer_next(lexer)) return number_error(lexer_error(lexer->pos));

            struct calc_number x = parse_add_expr(state, lexer);
            if (!x.ok) return x;

            if (lexer->token.kind != TOKEN_CLOSE_PAREN) {
                return number_error(error(
                    lexer->token.start_pos,
                    "expected operator or close parenthesis"
                ));
            }

            if (!lexer_next(lexer)) return number_error(lexer_error(lexer->pos));
            
            return number_ok(fn(x.value));
        }

    } else {
        return number_error(error(
            lexer->token.start_pos,
            "expected number, open parenthesis or function"
        ));
    }
}

static struct calc_mult_op parse_mult_op(struct lexer* lexer) {
    if (lexer->token.kind == TOKEN_MULT) {
        if (!lexer_next(lexer)) return mult_op_error(lexer_error(lexer->pos));

        return mult_op_ok(MULT_OP_MULT);
    } else if (lexer->token.kind == TOKEN_DIV) {
        if (!lexer_next(lexer)) return mult_op_error(lexer_error(lexer->pos));

        return mult_op_ok(MULT_OP_DIV);
    } else if (lexer->token.kind == TOKEN_MOD) {
        if (!lexer_next(lexer)) return mult_op_error(lexer_error(lexer->pos));

        return mult_op_ok(MULT_OP_MOD);
    } else {
        return mult_op_ok(MULT_OP_NONE);
    }
}

static struct calc_number parse_exp_expr(struct calc_state* state, struct lexer* lexer) {
    struct calc_number x = parse_num_expr(state, lexer);
    if (!x.ok) return x;

    if (lexer->token.kind == TOKEN_EXP) {
        if (!lexer_next(lexer)) return number_error(lexer_error(lexer->pos));

        struct calc_number y = parse_exp_expr(state, lexer);
        if (!y.ok) return y;

        x.value = pow(x.value, y.value);
    }

    return x;
}

static struct calc_number parse_mult_expr(struct calc_state* state, struct lexer* lexer) {
    struct calc_number x = parse_exp_expr(state, lexer);
    if (!x.ok) return x;

    while (true) {
        struct calc_mult_op op = parse_mult_op(lexer);
        if (!op.ok) return number_error(op.error);

        if (op.mult_op == MULT_OP_NONE) break;

        struct calc_number y = parse_exp_expr(state, lexer);
        if (!y.ok) return y;

        switch (op.mult_op) {
            case MULT_OP_MULT: x.value *= y.value; break;
            case MULT_OP_DIV: x.value /= y.value; break;
            case MULT_OP_MOD: x.value = fmod(x.value, y.value); break;
            default: assert(!"unreachable"); abort();
        }
    }

    return x;
}

static struct calc_add_op parse_add_op(struct lexer* lexer) {
    if (lexer->token.kind == TOKEN_PLUS) {
        if (!lexer_next(lexer)) return add_op_error(lexer_error(lexer->pos));
        return add_op_ok(ADD_OP_PLUS);
    } else if (lexer->token.kind == TOKEN_MINUS) {
        if (!lexer_next(lexer)) return add_op_error(lexer_error(lexer->pos));
        return add_op_ok(ADD_OP_MINUS);
    } else {
        return add_op_ok(ADD_OP_NONE);
    }
}

static struct calc_sign parse_sign(struct lexer* lexer) {
    if (lexer->token.kind == TOKEN_MINUS) {
        if (!lexer_next(lexer)) return sign_error(lexer_error(lexer->pos));
        return sign_ok(SIGN_MINUS);
    } else {
        return sign_ok(SIGN_NONE);
    }
}

static struct calc_number parse_add_expr(struct calc_state* state, struct lexer* lexer) {
    struct calc_sign s = parse_sign(lexer);
    if (!s.ok) return number_error(s.error);

    struct calc_number x = parse_mult_expr(state, lexer);
    if (!x.ok) return x;

    if (s.sign == SIGN_MINUS) x.value = -x.value;

    while (true) {
        struct calc_add_op op = parse_add_op(lexer);
        if (!op.ok) return number_error(op.error);

        if (op.add_op == ADD_OP_NONE) break;

        struct calc_number y = parse_mult_expr(state, lexer);
        if (!y.ok) return y;

        x.value = (op.add_op == ADD_OP_PLUS)
            ? x.value + y.value : x.value - y.value;
    }

    return x;
}

struct calc_number calc(struct calc_state* state, const char* line) {
    struct lexer lexer;
    if (!make_lexer(&lexer, line)) return number_error(lexer_error(lexer.pos));

    bool def = false;
    const char* str; size_t n;

    if (lexer.token.kind == TOKEN_IDENT) {
        struct lexer lexer_copy = lexer;

        str = lexer.token.str;
        n = lexer.token.n;

        if (!lexer_next(&lexer)) return number_error(lexer_error(lexer.pos));
        if (lexer.token.kind == TOKEN_EQUAL) {
            def = true;
            if (!lexer_next(&lexer)) return number_error(lexer_error(lexer.pos));
        } else {
            lexer = lexer_copy;
        }
    }

    struct calc_number result = parse_add_expr(state, &lexer);
    if (!result.ok) return result;

    if (lexer.token.kind != TOKEN_END) {
        return number_error(error(
            lexer.token.start_pos,
            "expected operator or end of input"
        ));
    }

    da_append(&state->history, result.value);

    if (def) {
        struct def_value def_value = { .kind = DEF_NUM, .number = result.value };
        defs_set(&state->defs, str, n, def_value);
    }

    return result;
}

