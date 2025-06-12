#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <stddef.h>
#include <stdlib.h>

#define da_append(da, x) do {                                                 \
    if ((da)->len == (da)->cap) {                                             \
        (da)->cap = (da)->cap == 0 ? 1 : 2*(da)->cap;                         \
        (da)->items = realloc((da)->items, (da)->cap * sizeof(*(da)->items)); \
    }                                                                         \
    (da)->items[(da)->len] = (x);                                             \
    (da)->len++;                                                              \
} while (0)

#define da_free(da) do { \
    free((da)->items);   \
    (da)->items = NULL;  \
    (da)->len = 0;       \
    (da)->cap = 0;       \
} while (0)

#endif // #ifndef DYNAMIC_ARRAY_H
