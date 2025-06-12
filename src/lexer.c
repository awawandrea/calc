#include "lexer.h"

#include <assert.h>
#include <ctype.h>
#include <stdint.h>
#include <string.h>

#include "identifiers.h"

struct lexer make_lexer(const char* line) {
    return (struct lexer) { .line = line, .pos = 0 };
}

bool next_token(struct token* result, struct lexer* lexer) {
    while (isspace(lexer->line[lexer->pos])) {
        lexer->pos++;
    }
    result->start_pos = lexer->pos;
    if (lexer->line[lexer->pos] == '\0') {
        result->kind = TOKEN_END;
        return true;
    }
    switch (lexer->line[lexer->pos]) {
        case '+': {
            result->kind = TOKEN_PLUS;
            lexer->pos++;
            return true;
        }
        case '-': {
            result->kind = TOKEN_MINUS;
            lexer->pos++;
            return true;
        }
        case '*': {
            result->kind = TOKEN_MULT;
            lexer->pos++;
            return true;
        }
        case '/': {
            result->kind = TOKEN_DIV;
            lexer->pos++;
            return true;
        }
        case '^': {
            result->kind = TOKEN_EXP;
            lexer->pos++;
            return true;
        }
        case '(': {
            result->kind = TOKEN_OPEN_PAREN;
            lexer->pos++;
            return true;
        }
        case ')': {
            result->kind = TOKEN_CLOSE_PAREN;
            lexer->pos++;
            return true;
        }
        case '_': {
            result->kind = TOKEN_HISTORY;
            result->index = SIZE_MAX;
            lexer->pos++;
            return true;
        }
        default: {
            size_t n;
            double d;
            struct identifier identifier;
            size_t index;
            const char* s = &lexer->line[lexer->pos];
            if (sscanf(s, "%lf%zn", &d, &n) == 1) {
                result->kind = TOKEN_NUMBER;
                result->value = d;
                lexer->pos += n;
                return true;
            } else if (sscanf(s, "$%zu%zn", &index, &n) == 1) {
                result->kind = TOKEN_HISTORY;
                result->index = index;
                lexer->pos += n;
                return true;
            } else if (parse_identifier(&identifier, &n, s)) {
                if (identifier.kind == IDENT_FUNCTION) {
                    result->kind = TOKEN_FUNCTION;
                    result->fn = identifier.fn;
                    lexer->pos += n;
                    return true;
                } else if (identifier.kind == IDENT_CONSTANT) {
                    result->kind = TOKEN_NUMBER;
                    result->value = identifier.value;
                    lexer->pos += n;
                    return true;
                }
            }
        }
    }
    return false;
}

void print_token(struct token* token, FILE* out) {
    switch (token->kind) {
        case TOKEN_NUMBER: {
            fprintf(out, "Token <%g>\n", token->value);
        } break;
        case TOKEN_FUNCTION: {
            fprintf(out, "Token <fn %p>\n", token->fn);
        } break;
        case TOKEN_PLUS: {
            fprintf(out, "Token <+>\n");
        } break;
        case TOKEN_MINUS: {
            fprintf(out, "Token <->\n");
        } break;
        case TOKEN_MULT: {
            fprintf(out, "Token <*>\n");
        } break;
        case TOKEN_DIV: {
            fprintf(out, "Token </>\n");
        } break;
        case TOKEN_EXP: {
            fprintf(out, "Token <^>\n");
        } break;
        case TOKEN_OPEN_PAREN: {
            fprintf(out, "Token <(>\n");
        } break;
        case TOKEN_CLOSE_PAREN: {
            fprintf(out, "Token <)>\n");
        } break;
        case TOKEN_HISTORY: {
            fprintf(out, "Token <$%zu>\n", token->index);
        } break;
        case TOKEN_END: {
            fprintf(out, "Token <$>\n");
        } break;
    }
}
