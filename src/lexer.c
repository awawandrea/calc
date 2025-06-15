#include "lexer.h"

#include <assert.h>
#include <ctype.h>
#include <stdint.h>
#include <string.h>

#include "identifiers.h"

struct lexer make_lexer(const char* line) {
    struct lexer result = { .line = line, .pos = 0 };
    lexer_next(&result);
    return result;
}

void lexer_next(struct lexer* lexer) {
    while (isspace(lexer->line[lexer->pos])) {
        lexer->pos++;
    }
    lexer->token.start_pos = lexer->pos;
    if (lexer->line[lexer->pos] == '\0') {
        lexer->token.kind = TOKEN_END;
        return;
    }
    switch (lexer->line[lexer->pos]) {
        case '+': {
            lexer->token.kind = TOKEN_PLUS;
            lexer->pos++;
            return;
        }
        case '-': {
            lexer->token.kind = TOKEN_MINUS;
            lexer->pos++;
            return;
        }
        case '*': {
            lexer->token.kind = TOKEN_MULT;
            lexer->pos++;
            return;
        }
        case '/': {
            lexer->token.kind = TOKEN_DIV;
            lexer->pos++;
            return;
        }
        case '^': {
            lexer->token.kind = TOKEN_EXP;
            lexer->pos++;
            return;
        }
        case '(': {
            lexer->token.kind = TOKEN_OPEN_PAREN;
            lexer->pos++;
            return;
        }
        case ')': {
            lexer->token.kind = TOKEN_CLOSE_PAREN;
            lexer->pos++;
            return;
        }
        case '_': {
            lexer->token.kind = TOKEN_HISTORY;
            lexer->token.index = SIZE_MAX;
            lexer->pos++;
            return;
        }
        default: {
            size_t n;
            double d;
            struct identifier identifier;
            size_t index;
            const char* s = &lexer->line[lexer->pos];
            if (sscanf(s, "%lf%zn", &d, &n) == 1) {
                lexer->token.kind = TOKEN_NUMBER;
                lexer->token.value = d;
                lexer->pos += n;
                return;
            } else if (sscanf(s, "$%zu%zn", &index, &n) == 1) {
                lexer->token.kind = TOKEN_HISTORY;
                lexer->token.index = index;
                lexer->pos += n;
                return;
            } else if (parse_identifier(&identifier, &n, s)) {
                if (identifier.kind == IDENT_FUNCTION) {
                    lexer->token.kind = TOKEN_FUNCTION;
                    lexer->token.fn = identifier.fn;
                    lexer->pos += n;
                    return;
                } else if (identifier.kind == IDENT_CONSTANT) {
                    lexer->token.kind = TOKEN_NUMBER;
                    lexer->token.value = identifier.value;
                    lexer->pos += n;
                    return;
                }
            }
        }
    }
    lexer->token.kind = TOKEN_ERROR;
}
