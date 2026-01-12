#ifndef DEFS_H
#define DEFS_H

#include <stddef.h>

typedef double (*fn_ptr)(double);

enum calc_def_kind {
    CALC_DEF_NONE,
    CALC_DEF_NUM,
    CALC_DEF_FUN,
};

struct calc_def {
    enum calc_def_kind kind;
    union {
        double number;
        fn_ptr fn;
    };
};

struct calc_defs {
    struct calc_def_node *root;
};

void calc_defs_add_defaults(struct calc_defs *defs);
void calc_defs_set(struct calc_defs *defs, const char *str, size_t n, struct calc_def def);
struct calc_def calc_defs_get(const struct calc_defs *defs, const char *str, size_t n);
void calc_defs_free(struct calc_defs *defs);

#endif // #ifndef DEFS_H
