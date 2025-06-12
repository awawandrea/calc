#include "identifiers.h"

#include <math.h>
#include <string.h>

enum { NUM_IDENTIFIERS = 14 };

// sorted (with sort -k3,3)
const struct identifier IDENTIFIERS[NUM_IDENTIFIERS] = {
    {.name = "acos", .kind = IDENT_FUNCTION, .fn = acos},
    {.name = "asin", .kind = IDENT_FUNCTION, .fn = asin},
    {.name = "atan", .kind = IDENT_FUNCTION, .fn = atan},
    {.name = "cos", .kind = IDENT_FUNCTION, .fn = cos},
    {.name = "e", .kind = IDENT_CONSTANT, .value = 2.71828182845904523536},
    {.name = "exp", .kind = IDENT_FUNCTION, .fn = exp},
    {.name = "log", .kind = IDENT_FUNCTION, .fn = log},
    {.name = "log10", .kind = IDENT_FUNCTION, .fn = log10},
    {.name = "log2", .kind = IDENT_FUNCTION, .fn = log2},
    {.name = "pi", .kind = IDENT_CONSTANT, .value = 3.14159265358979323844},
    {.name = "sin", .kind = IDENT_FUNCTION, .fn = sin},
    {.name = "sqrt", .kind = IDENT_FUNCTION, .fn = sqrt},
    {.name = "tan", .kind = IDENT_FUNCTION, .fn = tan},
    {.name = "tau", .kind = IDENT_CONSTANT, .value = 6.28318530717958647688},
};

bool parse_identifier(struct identifier* identifier, size_t *n, const char *input) {
    size_t lo = 0;
    size_t hi = NUM_IDENTIFIERS - 1;
    while (lo < hi) {
        size_t m = (lo + hi + 1) / 2;
        int cmp = strcmp(input, IDENTIFIERS[m].name);
        if (cmp < 0) {
            hi = m - 1;
        } else { 
            lo = m;
        }
    }
    size_t len = strlen(IDENTIFIERS[lo].name);
    if (strncmp(input, IDENTIFIERS[lo].name, len) == 0) {
        *identifier = IDENTIFIERS[lo];
        *n = len;
        return true;
    } else {
        return false;
    }
}
