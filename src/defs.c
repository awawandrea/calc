#include "defs.h"

#include <assert.h>
#include <stdlib.h>
#include <math.h>

static size_t compress_ident_char(char c) {
    size_t k = 0;
    if ('0' <= c && c <= '9') {
        return c - '0';
    }
    k += '9' - '0' + 1;
    if ('A' <= c && c <= 'Z') {
        return k + c - 'A';
    }
    k += 'Z' - 'A' + 1;
    if (c == '_') {
        return k + c - '_';
    }
    k += 1;
    assert('a' <= c && c <= 'z');
    return k + c - 'a';
}

enum {
    NODES_COUNT = '9' - '0' + 1
                + 'Z' - 'A' + 1
                + '_' - '_' + 1
                + 'z' - 'a' + 1,
};

struct def_node {
    struct def_value value;
    struct def_node* nodes[NODES_COUNT];
};

void defs_set(struct defs* defs, const char* str, size_t n, struct def_value def_value) {
    struct def_node** node = &defs->root;
    for (size_t i = 0;; i++) {
        if (*node == NULL) {
            *node = calloc(1, sizeof(struct def_node));
        }
        if (i >= n) {
            (*node)->value = def_value;
            break;
        } else {
            size_t k = compress_ident_char(str[i]);
            node = &(*node)->nodes[k];
        }
    }
}

struct def_value defs_get(const struct defs* trie, const char* str, size_t n) {
    struct def_node* node = trie->root;
    for (size_t i = 0; i < n && node != NULL; i++) {
        size_t k = compress_ident_char(str[i]);
        node = node->nodes[k];
    }
    if (node == NULL || node->value.kind == DEF_NONE) {
        return (struct def_value) { .kind = DEF_NONE };
    } else {
        return node->value;
    }
}

static inline struct def_value def_fun(fn_ptr fn) {
    return (struct def_value) { .kind = DEF_FUN, .fn = fn };
}

static inline struct def_value def_num(double number) {
    return (struct def_value) { .kind = DEF_NUM, .number = number };
}

void defs_add_defaults(struct defs *defs) {
    defs_set(defs,  "acos",  sizeof("acos") - 1, def_fun(acos));
    defs_set(defs,  "asin",  sizeof("asin") - 1, def_fun(asin));
    defs_set(defs,  "atan",  sizeof("atan") - 1, def_fun(atan));
    defs_set(defs,   "cos",   sizeof("cos") - 1, def_fun(cos));
    defs_set(defs,   "exp",   sizeof("exp") - 1, def_fun(exp));
    defs_set(defs,   "log",   sizeof("log") - 1, def_fun(log));
    defs_set(defs, "log10", sizeof("log10") - 1, def_fun(log10));
    defs_set(defs,  "log2",  sizeof("log2") - 1, def_fun(log2));
    defs_set(defs,   "sin",   sizeof("sin") - 1, def_fun(sin));
    defs_set(defs,  "sqrt",  sizeof("sqrt") - 1, def_fun(sqrt));
    defs_set(defs,   "tan",   sizeof("tan") - 1, def_fun(tan));
    defs_set(defs,     "e",     sizeof("e") - 1, def_num(2.71828182845904523536));
    defs_set(defs,    "pi",    sizeof("pi") - 1, def_num(3.14159265358979323844));
    defs_set(defs,   "tau",   sizeof("tau") - 1, def_num(6.28318530717958647688));
}

static void defs_free_rec(struct def_node** node) {
    if (*node != NULL) {
        for (size_t i = 0; i < NODES_COUNT; i++) {
            defs_free_rec(&(*node)->nodes[i]);
        }
        free(*node);
        *node = NULL;
    }
}

void defs_free(struct defs *defs) {
    defs_free_rec(&defs->root);
}
