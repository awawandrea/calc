#include "calc.h"

#include <stdint.h>
#include <math.h>

#include "lexer.h"

enum add_op { ADD_OP_NONE, ADD_OP_PLUS, ADD_OP_MINUS };
enum sign { SIGN_NONE, SIGN_MINUS };
enum mult_op { MULT_OP_NONE, MULT_OP_MULT, MULT_OP_DIV };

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

static struct calc_patch patch_lexer_token(struct lexer* lexer, struct calc_history* history) {
    if (lexer->token.kind == TOKEN_HISTORY) {
        int idx = lexer->token.index;
        if (idx < 0) {
            idx = (int) history->len + idx;
        }
        if (idx < 0 || idx >= (int) history->len) {
            return (struct calc_patch) {
                .ok = false,
                .error = {
                    .pos = lexer->token.start_pos,
                    .msg = "history index out of range",
                },
            };
        }
        lexer->token.kind = TOKEN_NUMBER;
        lexer->token.value = history->items[idx];
    } else if (lexer->token.kind == TOKEN_ERROR) {
        return (struct calc_patch) {
            .ok = false,
            .error = {
                .pos = lexer->token.start_pos,
                .msg = "could not parse token",
            },
        };
    }
    return (struct calc_patch) { .ok = true };
}

static struct calc_patch calc_make_lexer(
    struct lexer* lexer, const char* line, struct calc_history* history
) {
    *lexer = make_lexer(line);
    return patch_lexer_token(lexer, history);
}

static struct calc_patch calc_lexer_next(struct lexer* lexer, struct calc_history* history) {
    lexer_next(lexer);
    return patch_lexer_token(lexer, history);
}

static struct calc_number parse_add_expr(struct lexer* lexer, struct calc_history* history);

static struct calc_number parse_num_expr(struct lexer* lexer, struct calc_history* history) {
    if (lexer->token.kind == TOKEN_NUMBER) {
        double x = lexer->token.value;

        struct calc_patch p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_number) { .ok = false, .error = p.error };

        return (struct calc_number) { .ok = true, .value = x };
    } else if (lexer->token.kind == TOKEN_OPEN_PAREN) {
        struct calc_patch p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_number) { .ok = false, .error = p.error };

        struct calc_number result = parse_add_expr(lexer, history);
        if (!result.ok) return result;

        if (lexer->token.kind != TOKEN_CLOSE_PAREN) {
            return (struct calc_number) {
                .ok = false,
                .error = {
                    .pos = lexer->token.start_pos,
                    .msg = "expected operator or close parenthesis",
                },
            };
        }

        p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_number) { .ok = false, .error = p.error };

        return result;
    } else if (lexer->token.kind == TOKEN_FUNCTION) {
        fn_ptr fn = lexer->token.fn;

        struct calc_patch p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_number) { .ok = false, .error = p.error };

        if (lexer->token.kind != TOKEN_OPEN_PAREN) {
            return (struct calc_number) {
                .ok = false,
                .error = {
                    .pos = lexer->token.start_pos,
                    .msg = "expected open parenthesis",
                },
            };
        }

        p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_number) { .ok = false, .error = p.error };

        struct calc_number x = parse_add_expr(lexer, history);
        if (!x.ok) return x;

        if (lexer->token.kind != TOKEN_CLOSE_PAREN) {
            return (struct calc_number) {
                .ok = false,
                .error = {
                    .pos = lexer->token.start_pos,
                    .msg = "expected operator or close parenthesis",
                },
            };
        }

        p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_number) { .ok = false, .error = p.error };
        
        return (struct calc_number) {.ok = true, .value = fn(x.value)};
    } else {
        return (struct calc_number) {
            .ok = false,
            .error = {
                .pos = lexer->token.start_pos,
                .msg = "expected number, open parenthesis or function",
            },
        };
    }
}

static struct calc_mult_op parse_mult_op(struct lexer* lexer, struct calc_history* history) {
    if (lexer->token.kind == TOKEN_MULT) {
        struct calc_patch p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_mult_op) { .ok = false, .error = p.error };

        return (struct calc_mult_op) { .ok = true, .mult_op = MULT_OP_MULT };
    } else if (lexer->token.kind == TOKEN_DIV) {
        struct calc_patch p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_mult_op) { .ok = false, .error = p.error };

        return (struct calc_mult_op) { .ok = true, .mult_op = MULT_OP_DIV };
    } else {
        return (struct calc_mult_op) { .ok = true, .mult_op = MULT_OP_NONE };
    }
}

static struct calc_number parse_exp_expr(struct lexer* lexer, struct calc_history* history) {
    struct calc_number x = parse_num_expr(lexer, history);
    if (!x.ok) return x;

    if (lexer->token.kind == TOKEN_EXP) {
        struct calc_patch p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_number) { .ok = false, .error = p.error };

        struct calc_number y = parse_exp_expr(lexer, history);
        if (!y.ok) return y;

        x.value = pow(x.value, y.value);
    }

    return x;
}

static struct calc_number parse_mult_expr(struct lexer* lexer, struct calc_history* history) {
    struct calc_number x = parse_exp_expr(lexer, history);
    if (!x.ok) return x;

    while (true) {
        struct calc_mult_op op = parse_mult_op(lexer, history);
        if (!op.ok) return (struct calc_number) { .ok = false, .error = op.error };

        if (op.mult_op == MULT_OP_NONE) break;

        struct calc_number y = parse_exp_expr(lexer, history);
        if (!y.ok) return y;

        x.value = (op.mult_op == MULT_OP_MULT) 
            ? x.value * y.value : x.value / y.value;
    }

    return x;
}

static struct calc_add_op parse_add_op(struct lexer* lexer, struct calc_history* history) {
    if (lexer->token.kind == TOKEN_PLUS) {
        struct calc_patch p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_add_op) { .ok = false, .error = p.error };

        return (struct calc_add_op) { .ok = true, .add_op = ADD_OP_PLUS };
    } else if (lexer->token.kind == TOKEN_MINUS) {
        struct calc_patch p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_add_op) { .ok = false, .error = p.error };

        return (struct calc_add_op) { .ok = true, .add_op = ADD_OP_MINUS };
    } else {
        return (struct calc_add_op) { .ok = true, .add_op = ADD_OP_NONE };
    }
}

static struct calc_sign parse_sign(struct lexer* lexer, struct calc_history* history) {
    if (lexer->token.kind == TOKEN_MINUS) {
        struct calc_patch p = calc_lexer_next(lexer, history);
        if (!p.ok) return (struct calc_sign) { .ok = false, .error = p.error };

        return (struct calc_sign) { .ok = true, .sign = SIGN_MINUS };
    } else {
        return (struct calc_sign) { .ok = true, .sign = SIGN_NONE };
    }
}

static struct calc_number parse_add_expr(struct lexer* lexer, struct calc_history* history) {
    struct calc_sign s = parse_sign(lexer, history);
    if (!s.ok) return (struct calc_number) { .ok = false, .error = s.error };

    struct calc_number x = parse_mult_expr(lexer, history);
    if (!x.ok) return x;

    if (s.sign == SIGN_MINUS) x.value = -x.value;

    while (true) {
        struct calc_add_op op = parse_add_op(lexer, history);
        if (!op.ok) return (struct calc_number) { .ok = false, .error = op.error };

        if (op.add_op == ADD_OP_NONE) break;

        struct calc_number y = parse_mult_expr(lexer, history);
        if (!y.ok) return y;

        x.value = (op.add_op == ADD_OP_PLUS)
            ? x.value + y.value : x.value - y.value;
    }

    return x;
}

struct calc_number calc(const char* line, struct calc_history* history) {
    struct lexer lexer;
    struct calc_patch p = calc_make_lexer(&lexer, line, history);
    if (!p.ok) return (struct calc_number) { .ok = false, .error = p.error };

    struct calc_number result = parse_add_expr(&lexer, history);
    if (!result.ok) return result;
    
    if (lexer.token.kind != TOKEN_END) {
        return (struct calc_number) {
            .ok = false,
            .error = {
                .pos = lexer.token.start_pos,
                .msg = "expected operator or end of input",
            },
        };
    }

    return result;
}

