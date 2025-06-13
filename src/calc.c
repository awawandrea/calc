#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <unistd.h>

#include <getopt.h>

#include <readline/readline.h>
#include <readline/history.h>

#include "da.h"
#include "lexer.h"
#include "identifiers.h"

struct history {
    double* items;
    size_t len;
    size_t cap;
};

struct calc_state {
    struct token token;
    struct lexer lexer;
    struct history* history;
    bool interactive;
};

void report_error(struct calc_state* st, size_t position, const char* msg) {
    if (!st->interactive) {
        fprintf(stderr, "error on line %zu: ", st->history->len + 1);
        fputs(msg, stderr);
        fputc('\n', stderr);
        exit(EXIT_FAILURE);
    }
    for (size_t i = 0; i < position + 2; i++) fputc(' ', stdout);
    fputs("^\n", stdout);
    fputs(msg, stdout);
    fputc('\n', stdout);
}

bool prepare_token(struct calc_state* st) {
    if (!next_token(&st->token, &st->lexer)) {
        report_error(st, st->lexer.pos, "could not parse token");
        return false;
    }
    if (st->token.kind == TOKEN_HISTORY) {
        size_t index = st->token.index;
        if (index == SIZE_MAX) {
            index = st->history->len - 1;
        }
        if (index >= st->history->len) {
            report_error(st, st->token.start_pos, "history index out of range");
            return false;
        }
        double x = st->history->items[index];
        st->token.kind = TOKEN_NUMBER;
        st->token.value = x;
    }
    return true;
}

enum add_op { ADD_OP_PLUS, ADD_OP_MINUS };
enum sign { SIGN_MINUS, SIGN_NONE };
enum mult_op { MULT_OP_MULT, MULT_OP_DIV };

bool parse_add_expr(double* result, struct calc_state* st);

bool parse_num_expr(double* result, struct calc_state* st) {
    if (st->token.kind == TOKEN_NUMBER) {
        *result = st->token.value;
        if (!prepare_token(st)) return false;
    } else if (st->token.kind == TOKEN_OPEN_PAREN) {
        if (!prepare_token(st)) return false;
        if (!parse_add_expr(result, st)) {
            return false;
        }
        if (st->token.kind != TOKEN_CLOSE_PAREN) {
            report_error(st, st->token.start_pos, "expected operator or close parenthesis");
            return false;
        }
        if (!prepare_token(st)) return false;
    } else if (st->token.kind == TOKEN_FUNCTION) {
        fn_ptr fn = st->token.fn;
        if (!prepare_token(st)) return false;
        if (st->token.kind != TOKEN_OPEN_PAREN) {
            report_error(st, st->token.start_pos, "expected open parenthesis");
            return false;
        }
        if (!prepare_token(st)) return false;
        double x;
        if (!parse_add_expr(&x, st)) {
            return false;
        }
        if (st->token.kind != TOKEN_CLOSE_PAREN) {
            report_error(st, st->token.start_pos, "expected operator or close parenthesis");
            return false;
        }
        if (!prepare_token(st)) return false;
        *result = fn(x);
    } else {
        report_error(st, st->token.start_pos, "expected number, open parenthesis or function");
        return false;
    }
    return true;
}

bool parse_mult_op(enum mult_op* mult_op, struct calc_state* st) {
    if (st->token.kind == TOKEN_MULT) {
        *mult_op = MULT_OP_MULT;
    } else if (st->token.kind == TOKEN_DIV) {
        *mult_op = MULT_OP_DIV;
    } else {
        return false;
    }
    if (!prepare_token(st)) return false;
    return true;
}

bool parse_exp_expr(double* result, struct calc_state* st) {
    double x;
    if (!parse_num_expr(&x, st)) {
        return false;
    }

    if (st->token.kind == TOKEN_EXP) {
        if (!prepare_token(st)) return false;

        double y;
        if (!parse_exp_expr(&y, st)) {
            return false;
        }
        x = pow(x, y);
    }

    *result = x;

    return true;
}

bool parse_mult_expr(double* result, struct calc_state* st) {
    double x;
    if (!parse_exp_expr(&x, st)) {
        return false;
    }

    enum mult_op mult_op;
    while (parse_mult_op(&mult_op, st)) {
        double y;
        if (!parse_exp_expr(&y, st)) {
            return false;
        }
        x = (mult_op == MULT_OP_MULT) ? x * y : x / y;
    }
    *result = x;
    return true;
}

bool parse_add_op(enum add_op* addOp, struct calc_state* st) {
    if (st->token.kind == TOKEN_PLUS) {
        *addOp = ADD_OP_PLUS;
    } else if (st->token.kind == TOKEN_MINUS) {
        *addOp = ADD_OP_MINUS;
    } else {
        return false;
    }

    if (!prepare_token(st)) return false;

    return true;
}

bool parse_sign(enum sign* sign, struct calc_state* st) {
    if (st->token.kind == TOKEN_MINUS) {
        if (!prepare_token(st)) return false;
        *sign = SIGN_MINUS;
    } else {
        *sign = SIGN_NONE;
    }
    return true;
}

bool parse_add_expr(double* result, struct calc_state* st) {
    enum sign sign;
    if (!parse_sign(&sign, st)) {
        return false;
    }

    double x; if (!parse_mult_expr(&x, st)) return false;
    if (sign == SIGN_MINUS) x = -x;
    enum add_op add_op;
    while (parse_add_op(&add_op, st)) {
        double y; if (!parse_mult_expr(&y, st)) return false;
        x = (add_op == ADD_OP_PLUS) ? x + y : x - y;
    }
    *result = x;
    return true;
}

bool calc(double* result, const char* line, struct history* history, bool interactive) {
    struct calc_state st = {
        .lexer = make_lexer(line),
        .history = history,
        .interactive = interactive,
    };

    if (!prepare_token(&st)) return false;
    
    if (!parse_add_expr(result, &st)) {
        return false;
    }
    
    if (st.token.kind != TOKEN_END) {
        report_error(&st, st.token.start_pos, "expected operator or end of input");
        return false;
    }

    return true;
}

char* my_strdup(char* str) {
    size_t len = strlen(str);
    char* result = malloc((len + 1) * sizeof(char));
    memcpy(result, str, (len+1)*sizeof(char));
    return result;
}

char* my_readline(const char* prompt, bool interactive) {
    if (interactive) {
        return readline(prompt);
    } else {
        struct {
            char* items;
            size_t len;
            size_t cap;
        } line = {0};
        int c;
        while (c = fgetc(stdin), c != '\n' && c != EOF) {
            da_append(&line, c);
        }
        if (line.len == 0 && c == EOF) {
            return NULL;
        } else {
            da_append(&line, '\0');
            return line.items;
        }
    }
}

void print_usage(FILE* out, const char* exec_name) {
    fprintf(out, "Usage: %s [OPTION]...\n", exec_name);
    fprintf(out, "Options:\n");
    fprintf(out, "  -h, --help           show usage\n");
    fprintf(out, "  -i, --interactive    run in interactive mode\n");
    fprintf(out, "  -s, --script         run in script mode\n");
    fprintf(out, "  -p, --prompt PROMPT  set a custom prompt for interactive mode\n");
}

int main(int argc, char* argv[]) {
    int status = EXIT_SUCCESS;

    const char* exec_name = argv[0];

    int interactive = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);

    struct option long_options[] = {
        {.name = "help", .has_arg = no_argument, .flag = NULL, .val = 'h'},
        {.name = "interactive", .has_arg = no_argument, .flag = NULL, .val = 'i'},
        {.name = "script", .has_arg = no_argument, .flag = NULL, .val = 's'},
        {.name = "prompt", .has_arg = required_argument, .flag = NULL, .val = 'p'},
    };

    char* prompt = my_strdup("> ");
    for (int o; o = getopt_long(argc, argv, "hisp:", long_options, NULL), o != -1;) {
        switch (o) {
            case 'h': {
                print_usage(stdout, exec_name);
                goto cleanup;
            } break;
            case 'i': {
                interactive = true;
            } break;
            case 's': {
                interactive = false;
            } break;
            case 'p': {
                free(prompt);
                prompt = my_strdup(optarg);
            } break;
            case '?': {
                print_usage(stderr, exec_name);
                status = EXIT_FAILURE;
                goto cleanup;
            } break;
            default: {
                assert(!"unreachable"); abort();
            } break;
        }
    }
    
    if (optind != argc) {
        fprintf(stderr, "%s: unexpected positional arguments\n", exec_name);
        print_usage(stderr, exec_name);
        status = EXIT_FAILURE;
        goto cleanup;
    }

    struct history history = {0};
    for (char* line; line = my_readline(prompt, interactive), line != NULL;) {
        if (line[0] != '\0') {
            double result;
            if (calc(&result, line, &history, interactive)) {
                if (interactive) {
                    printf("$%zu = %.15g\n", history.len, result);
                } else {
                    printf("%.15g\n", result);
                }
                da_append(&history, result);
            }
            add_history(line);
        }
        free(line);
    }
    da_free(&history);

    cleanup:
    free(prompt);

    return status;
}
