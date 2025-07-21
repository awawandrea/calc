#include "lexer.h"

#include <assert.h>
#include <ctype.h>
#include <stdint.h>
#include <string.h>

#include "identifiers.h"

bool make_lexer(struct lexer* lexer, const char* line) {
    *lexer = (struct lexer) { .line = line, .pos = 0 };
    return lexer_next(lexer);
}

bool lexer_next(struct lexer* lexer) {
    while (isspace(lexer->line[lexer->pos])) {
        lexer->pos++;
    }
    lexer->token.start_pos = lexer->pos;
    if (lexer->line[lexer->pos] == '\0') {
        lexer->token.kind = TOKEN_END;
        return true;
    }
    switch (lexer->line[lexer->pos]) {
        case '+': {
            lexer->token.kind = TOKEN_PLUS;
            lexer->pos++;
            return true;
        }
        case '-': {
            lexer->token.kind = TOKEN_MINUS;
            lexer->pos++;
            return true;
        }
        case '*': {
            lexer->token.kind = TOKEN_MULT;
            lexer->pos++;
            return true;
        }
        case '/': {
            lexer->token.kind = TOKEN_DIV;
            lexer->pos++;
            return true;
        }
        case '^': {
            lexer->token.kind = TOKEN_EXP;
            lexer->pos++;
            return true;
        }
        case '(': {
            lexer->token.kind = TOKEN_OPEN_PAREN;
            lexer->pos++;
            return true;
        }
        case ')': {
            lexer->token.kind = TOKEN_CLOSE_PAREN;
            lexer->pos++;
            return true;
        }
        case '_': {
            lexer->token.kind = TOKEN_HISTORY;
            lexer->token.index = -1;
            lexer->pos++;
            return true;
        }
        default: {
            size_t n;
            double d;
            struct identifier identifier;
            int index;
            const char* s = &lexer->line[lexer->pos];
            if (sscanf(s, "%lf%zn", &d, &n) == 1) {
                lexer->token.kind = TOKEN_NUMBER;
                lexer->token.value = d;
                lexer->pos += n;
                return true;
            } else if (sscanf(s, "$%d%zn", &index, &n) == 1) {
                lexer->token.kind = TOKEN_HISTORY;
                lexer->token.index = index;
                lexer->pos += n;
                return true;
            } else if (parse_identifier(&identifier, &n, s)) {
                if (identifier.kind == IDENT_FUNCTION) {
                    lexer->token.kind = TOKEN_FUNCTION;
                    lexer->token.fn = identifier.fn;
                    lexer->pos += n;
                    return true;
                } else if (identifier.kind == IDENT_CONSTANT) {
                    lexer->token.kind = TOKEN_NUMBER;
                    lexer->token.value = identifier.value;
                    lexer->pos += n;
                    return true;
                }
            }
        }
    }
    return false;
}
