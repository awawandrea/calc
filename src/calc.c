#include "calc.h"
#include "lexer.h"

#include <stdint.h>
#include <math.h>

static struct calc_result patch_lexer_token(struct calc_state* st) {
    if (st->lexer.token.kind == TOKEN_HISTORY) {
        size_t idx = st->lexer.token.index;
        if (idx == SIZE_MAX) {
            idx = st->history.len - 1;
        }
        if (idx >= st->history.len) {
            return (struct calc_result) {
                .kind = CALC_ERROR,
                .error_pos = st->lexer.token.start_pos,
                .error_msg = "history index out of range",
            };
        }
        st->lexer.token.kind = TOKEN_NUMBER;
        st->lexer.token.value = st->history.items[idx];
    } else if (st->lexer.token.kind == TOKEN_ERROR) {
        return (struct calc_result) {
            .kind = CALC_ERROR,
            .error_pos = st->lexer.token.start_pos,
            .error_msg = "could not parse token",
        };
    }
    return (struct calc_result) {
        .kind = CALC_OK,
    };
}

static struct calc_result calc_make_lexer(struct calc_state* st, const char* line) {
    st->lexer = make_lexer(line);
    return patch_lexer_token(st);
}

static struct calc_result calc_lexer_next(struct calc_state* st) {
    lexer_next(&st->lexer);
    return patch_lexer_token(st);
}

static struct calc_result parse_add_expr(struct calc_state* st);

static struct calc_result parse_num_expr(struct calc_state* st) {
    if (st->lexer.token.kind == TOKEN_NUMBER) {
        double x = st->lexer.token.value;

        struct calc_result r = calc_lexer_next(st);
        if (r.kind == CALC_ERROR) return r;

        return (struct calc_result) {
            .kind = CALC_OK,
            .value = x,
        };
    } else if (st->lexer.token.kind == TOKEN_OPEN_PAREN) {
        struct calc_result r = calc_lexer_next(st);
        if (r.kind == CALC_ERROR) return r;

        struct calc_result result = parse_add_expr(st);
        if (result.kind == CALC_ERROR) return result;
        if (st->lexer.token.kind != TOKEN_CLOSE_PAREN) {
            return (struct calc_result) {
                .kind = CALC_ERROR,
                .error_pos = st->lexer.token.start_pos,
                .error_msg = "expected operator or close parenthesis",
            };
        }

        r = calc_lexer_next(st);
        if (r.kind == CALC_ERROR) return r;

        return result;
    } else if (st->lexer.token.kind == TOKEN_FUNCTION) {
        fn_ptr fn = st->lexer.token.fn;

        struct calc_result r = calc_lexer_next(st);
        if (r.kind == CALC_ERROR) return r;

        if (st->lexer.token.kind != TOKEN_OPEN_PAREN) {
            return (struct calc_result) {
                    .kind = CALC_ERROR,
                    .error_pos = st->lexer.token.start_pos,
                    .error_msg = "expected open parenthesis",
                };
            }

            r = calc_lexer_next(st);
            if (r.kind == CALC_ERROR) return r;

            struct calc_result x = parse_add_expr(st);
            if (x.kind == CALC_ERROR) return x;
            if (st->lexer.token.kind != TOKEN_CLOSE_PAREN) {
                return (struct calc_result) {
                    .kind = CALC_ERROR,
                    .error_pos = st->lexer.token.start_pos,
                    .error_msg = "expected operator or close parenthesis",
                };
            }

            r = calc_lexer_next(st);
            if (r.kind == CALC_ERROR) return r;
            
            return (struct calc_result) {.kind = CALC_OK, .value = fn(x.value)};
        } else {
            return (struct calc_result) {
                .kind = CALC_ERROR,
                .error_pos = st->lexer.token.start_pos,
                .error_msg = "expected number, open parenthesis or function",
            };
        }
    }

    static struct calc_result parse_mult_op(struct calc_state* st) {
        if (st->lexer.token.kind == TOKEN_MULT) {
            struct calc_result r = calc_lexer_next(st);
            if (r.kind == CALC_ERROR) return r;

            return (struct calc_result) {
                .kind = CALC_OK,
                .mult_op = MULT_OP_MULT,
            };
        } else if (st->lexer.token.kind == TOKEN_DIV) {
            struct calc_result r = calc_lexer_next(st);
            if (r.kind == CALC_ERROR) return r;

            return (struct calc_result) {
                .kind = CALC_OK,
                .mult_op = MULT_OP_DIV,
            };
        } else {
            return (struct calc_result) {
                .kind = CALC_OK,
                .mult_op = MULT_OP_NONE,
            };
        }
    }

    static struct calc_result parse_exp_expr(struct calc_state* st) {
        struct calc_result x = parse_num_expr(st);
        if (x.kind == CALC_ERROR) return x;

        if (st->lexer.token.kind == TOKEN_EXP) {
            struct calc_result r = calc_lexer_next(st);
            if (r.kind == CALC_ERROR) return r;

            struct calc_result y = parse_exp_expr(st);
            if (y.kind == CALC_ERROR) return y;
            x.value = pow(x.value, y.value);
        }

        return x;
    }

    static struct calc_result parse_mult_expr(struct calc_state* st) {
        struct calc_result x = parse_exp_expr(st);

        while (true) {
            struct calc_result r = parse_mult_op(st);
            if (r.kind == CALC_ERROR) return r;

            if (r.mult_op == MULT_OP_NONE) break;

            struct calc_result y = parse_exp_expr(st);
            if (y.kind == CALC_ERROR) return y;
            x.value = (r.mult_op == MULT_OP_MULT) 
                ? x.value * y.value : x.value / y.value;
        }

        return x;
    }

    static struct calc_result parse_add_op(struct calc_state* st) {
        if (st->lexer.token.kind == TOKEN_PLUS) {
            struct calc_result r = calc_lexer_next(st);
            if (r.kind == CALC_ERROR) return r;

            return (struct calc_result) {
                .kind = CALC_OK,
                .add_op = ADD_OP_PLUS,
            };
        } else if (st->lexer.token.kind == TOKEN_MINUS) {
            struct calc_result r = calc_lexer_next(st);
            if (r.kind == CALC_ERROR) return r;

            return (struct calc_result) {
                .kind = CALC_OK,
                .add_op = ADD_OP_MINUS,
            };
        } else {
            return (struct calc_result) {
                .kind = CALC_OK,
                .add_op = ADD_OP_NONE,
            };
        }
    }

    static struct calc_result parse_sign(struct calc_state* st) {
        if (st->lexer.token.kind == TOKEN_MINUS) {
            struct calc_result r = calc_lexer_next(st);
            if (r.kind == CALC_ERROR) return r;

            return (struct calc_result) {
                .kind = CALC_OK,
                .sign = SIGN_MINUS,
            };
        } else {
            return (struct calc_result) {
                .kind = CALC_OK,
                .sign = SIGN_NONE,
            };
        }
    }

    static struct calc_result parse_add_expr(struct calc_state* st) {
        struct calc_result r = parse_sign(st);
        if (r.kind == CALC_ERROR) return r;

        struct calc_result x = parse_mult_expr(st);
        if (x.kind == CALC_ERROR) return x;

        if (r.sign == SIGN_MINUS) x.value = -x.value;

        while (true) {
            struct calc_result r = parse_add_op(st);
            if (r.kind == CALC_ERROR) return r;

            if (r.add_op == ADD_OP_NONE) break;

            struct calc_result y = parse_mult_expr(st);
            if (y.kind == CALC_ERROR) return y;

            x.value = (r.add_op == ADD_OP_PLUS)
                ? x.value + y.value : x.value - y.value;
        }

        return x;
    }

    struct calc_result calc(struct calc_state* st, const char* line) {
        struct calc_result r = calc_make_lexer(st, line);
        if (r.kind == CALC_ERROR) return r;

        struct calc_result result = parse_add_expr(st);
        if (result.kind == CALC_ERROR) return result;
        
        if (st->lexer.token.kind != TOKEN_END) {
            return (struct calc_result) {
                .kind = CALC_ERROR,
                .error_pos = st->lexer.token.start_pos,
                .error_msg = "expected operator or end of input",
            };
        }

        return result;
    }

