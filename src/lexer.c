#include "lexer.h"

#include <assert.h>
#include <ctype.h>
#include <stdint.h>
#include <string.h>

bool calc_make_lexer(
    struct calc_lexer *lexer, struct calc_error *error,
    const char *line
) {
    *lexer = (struct calc_lexer) { .line = line, .pos = 0 };
    return calc_lexer_next(lexer, error);
}

bool calc_lexer_next(struct calc_lexer *lexer, struct calc_error *error) {
    while (isspace(lexer->line[lexer->pos])) {
        lexer->pos++;
    }
    lexer->token.start_pos = lexer->pos;
    if (lexer->line[lexer->pos] == '\0') {
        lexer->token.kind = CALC_TOKEN_END;
        return true;
    }
    switch (lexer->line[lexer->pos]) {
        case '+': {
            lexer->token.kind = CALC_TOKEN_PLUS;
            lexer->pos++;
            return true;
        }
        case '-': {
            lexer->token.kind = CALC_TOKEN_MINUS;
            lexer->pos++;
            return true;
        }
        case '*': {
            lexer->token.kind = CALC_TOKEN_MULT;
            lexer->pos++;
            return true;
        }
        case '/': {
            lexer->token.kind = CALC_TOKEN_DIV;
            lexer->pos++;
            return true;
        }
        case '%': {
            lexer->token.kind = CALC_TOKEN_MOD;
            lexer->pos++;
            return true;
        }
        case '^': {
            lexer->token.kind = CALC_TOKEN_EXP;
            lexer->pos++;
            return true;
        }
        case '(': {
            lexer->token.kind = CALC_TOKEN_OPAREN;
            lexer->pos++;
            return true;
        }
        case ')': {
            lexer->token.kind = CALC_TOKEN_CPAREN;
            lexer->pos++;
            return true;
        }
        case '=': {
            lexer->token.kind = CALC_TOKEN_EQUAL;
            lexer->pos++;
            return true;
        }
        default: {
            size_t n;
            double d;
            int index;
            const char *s = &lexer->line[lexer->pos];
            if (sscanf(s, "%lf%zn", &d, &n) == 1) {
                lexer->token.kind = CALC_TOKEN_NUMBER;
                lexer->token.value = d;
                lexer->pos += n;
                return true;
            } else if (sscanf(s, "$%d%zn", &index, &n) == 1) {
                lexer->token.kind = CALC_TOKEN_HISTORY;
                lexer->token.index = index;
                lexer->pos += n;
                return true;
            } else if (isalpha(lexer->line[lexer->pos]) || lexer->line[lexer->pos] == '_') {
                size_t i = 1;
                while (isalnum(lexer->line[lexer->pos + i]) || lexer->line[lexer->pos + i] == '_') {
                    i++;
                }
                if (strncmp(&lexer->line[lexer->pos], "_", i) == 0) {
                    lexer->token.kind = CALC_TOKEN_HISTORY;
                    lexer->token.index = -1;
                } else {
                    lexer->token.kind = CALC_TOKEN_IDENT;
                    lexer->token.str = &lexer->line[lexer->pos];
                    lexer->token.n = i;
                }
                lexer->pos += i;
                return true;
            }
        }
    }
    error->msg = "unexpected token";
    error->pos = lexer->pos;
    return false;
}
