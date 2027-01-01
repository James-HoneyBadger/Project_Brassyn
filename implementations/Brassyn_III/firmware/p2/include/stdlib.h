#pragma once
#include <stddef.h>
void *malloc(size_t);
void free(void *);
_Noreturn void abort(void);

static inline int abs(int x) { return x < 0 ? -x : x; }
