#ifndef DEFS_H
#define DEFS_H

#include <stddef.h>

typedef double (*fn_ptr)(double);

enum def_kind {
    DEF_NONE,
    DEF_NUM,
    DEF_FUN,
};

struct def_value {
    enum def_kind kind;
    union {
        double number;
        fn_ptr fn;
    };
};

struct defs {
    struct def_node* root;
};

void defs_add_defaults(struct defs* defs);
void defs_set(struct defs* defs, const char* str, size_t n, struct def_value def_value);
struct def_value defs_get(const struct defs* defs, const char* str, size_t n);
void defs_free(struct defs* defs);

#endif // #ifndef DEFS_H
