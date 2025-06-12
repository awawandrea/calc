#ifndef IDENTIFIERS_H
#define IDENTIFIERS_H

#include <stdbool.h>
#include <stddef.h>

typedef double (*fn_ptr)(double);

struct identifier {
    const char* name;
    enum { IDENT_CONSTANT, IDENT_FUNCTION } kind;
    union {
        double value;
        fn_ptr fn;
    };
};

bool parse_identifier(struct identifier* identifier, size_t* len, const char* input);

#endif // #ifndef IDENTIFIERS_H
