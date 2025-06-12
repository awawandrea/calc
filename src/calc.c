#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>

#include <unistd.h>

#include <getopt.h>

#include <readline/readline.h>
#include <readline/history.h>

#include "da.h"
#include "lexer.h"
#include "syntax.h"
#include "identifiers.h"

void report_error(size_t position, const char* msg) {
    for (size_t i = 0; i < position + 2; i++) putchar(' ');
    printf("^\n");
    puts(msg);
}

struct history {
    double* items;
    size_t len;
    size_t cap;
};

bool prepare_token(struct token* token, struct lexer* lexer, struct history* history) {
    if (!next_token(token, lexer)) {
        report_error(lexer->pos, "could not parse token");
        return false;
    }
    if (token->kind == TOKEN_HISTORY) {
        if (token->index >= history->len) {
            report_error(token->start_pos, "history index out of range");
            return false;
        }
        double x = history->items[token->index];
        token->kind = TOKEN_NUMBER;
        token->value = x;
    }
    return true;
}

bool parse_add_expr(double* result, struct token* token, struct lexer* lexer, struct history* history);

bool parse_num_expr(double* result, struct token* token, struct lexer* lexer, struct history* history) {
    if (token->kind == TOKEN_NUMBER) {
        *result = token->value;
        if (!prepare_token(token, lexer, history)) return false;
    } else if (token->kind == TOKEN_OPEN_PAREN) {
        if (!prepare_token(token, lexer, history)) return false;
        if (!parse_add_expr(result, token, lexer, history)) {
            return false;
        }
        if (token->kind != TOKEN_CLOSE_PAREN) {
            report_error(token->start_pos, "expected close parenthesis");
            return false;
        }
        if (!prepare_token(token, lexer, history)) return false;
    } else if (token->kind == TOKEN_FUNCTION) {
        fn_ptr fn = token->fn;
        if (!prepare_token(token, lexer, history)) return false;
        if (token->kind != TOKEN_OPEN_PAREN) {
            report_error(token->start_pos, "expected open parenthesis");
            return false;
        }
        if (!prepare_token(token, lexer, history)) return false;
        double x;
        if (!parse_add_expr(&x, token, lexer, history)) {
            return false;
        }
        if (token->kind != TOKEN_CLOSE_PAREN) {
            report_error(token->start_pos, "expected close parenthesis");
            return false;
        }
        if (!prepare_token(token, lexer, history)) return false;
        *result = fn(x);
    } else {
        report_error(token->start_pos, "expected number, open parenthesis or function");
        return false;
    }
    return true;
}

bool parse_mult_op(enum multOp* multOp, struct token* token, struct lexer* lexer, struct history* history) {
    if (token->kind == TOKEN_MULT) {
        *multOp = multOp_MULT;
    } else if (token->kind == TOKEN_DIV) {
        *multOp = multOp_DIV;
    } else {
        return false;
    }
    if (!prepare_token(token, lexer, history)) return false;
    return true;
}

bool parse_exp_expr(double* result, struct token* token, struct lexer* lexer, struct history* history) {
    double x;
    if (!parse_num_expr(&x, token, lexer, history)) {
        return false;
    }

    if (token->kind == TOKEN_EXP) {
        if (!prepare_token(token, lexer, history)) return false;

        double y;
        if (!parse_exp_expr(&y, token, lexer, history)) {
            return false;
        }
        x = pow(x, y);
    }

    *result = x;

    return true;
}

bool parse_mult_expr(double* result, struct token* token, struct lexer* lexer, struct history* history) {
    double x;
    if (!parse_exp_expr(&x, token, lexer, history)) {
        return false;
    }

    enum multOp multOp;
    while (parse_mult_op(&multOp, token, lexer, history)) {
        double y;
        if (!parse_exp_expr(&y, token, lexer, history)) {
            return false;
        }
        x = (multOp == multOp_MULT) ? x * y : x / y;
    }
    *result = x;
    return true;
}

bool parse_add_op(enum addOp* addOp, struct token* token, struct lexer* lexer, struct history* history) {
    if (token->kind == TOKEN_PLUS) {
        *addOp = addOp_PLUS;
    } else if (token->kind == TOKEN_MINUS) {
        *addOp = addOp_MINUS;
    } else {
        return false;
    }

    if (!prepare_token(token, lexer, history)) return false;

    return true;
}

bool parse_sign(enum sign* sign, struct token* token, struct lexer* lexer, struct history* history) {
    if (token->kind == TOKEN_MINUS) {
        if (!prepare_token(token, lexer, history)) return false;
        *sign = sign_MINUS;
    } else {
        *sign = sign_NONE;
    }
    return true;
}

bool parse_add_expr(double* result, struct token* token, struct lexer* lexer, struct history* history) {
    enum sign sign;
    if (!parse_sign(&sign, token, lexer, history)) {
        return false;
    }

    double x; if (!parse_mult_expr(&x, token, lexer, history)) return false;
    if (sign == sign_MINUS) x = -x;
    enum addOp addOp;
    while (parse_add_op(&addOp, token, lexer, history)) {
        double y; if (!parse_mult_expr(&y, token, lexer, history)) return false;
        x = (addOp == addOp_PLUS) ? x + y : x - y;
    }
    *result = x;
    return true;
}

bool calc(double* result, const char* line, struct history* history) {
    *result = NAN;

    struct lexer lexer = make_lexer(line);
    struct token token;

    if (!prepare_token(&token, &lexer, history)) return false;
    
    if (!parse_add_expr(result, &token, &lexer, history)) {
        return false;
    }
    
    if (token.kind != TOKEN_END) {
        report_error(token.start_pos, "expected end");
        return false;
    }

    return true;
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
    fprintf(out, "  -h, --help          show usage\n");
    fprintf(out, "  -i, --interactive   run in interactive mode\n");
    fprintf(out, "  -s, --script        run in script mode\n");
}

int main(int argc, char* argv[]) {
    const char* exec_name = argv[0];

    int interactive = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);

    struct option long_options[] = {
        {.name = "help", .has_arg = no_argument, .flag = NULL, .val = 'h'},
        {.name = "interactive", .has_arg = no_argument, .flag = NULL, .val = 'i'},
        {.name = "script", .has_arg = no_argument, .flag = NULL, .val = 's'},
    };

    for (int o; o = getopt_long(argc, argv, "his", long_options, NULL), o != -1;) {
        switch (o) {
            case 'h': {
                print_usage(stdout, exec_name);
                return 0;
            } break;
            case 'i': {
                interactive = true;
            } break;
            case 's': {
                interactive = false;
            } break;
            case '?': {
                print_usage(stderr, exec_name);
                return 1;
            } break;
            default: {
                assert(!"unreachable"); abort();
            } break;
        }
    }
    
    if (optind != argc) {
        fprintf(stderr, "%s: unexpected positional arguments\n", exec_name);
        print_usage(stderr, exec_name);
        return 1;
    }

    struct history history = {0};
    for (char* line; line = my_readline("> ", interactive), line != NULL;) {
        if (line[0] != '\0') {
            double result;
            if (calc(&result, line, &history)) {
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
}
