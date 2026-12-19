#include "ssa.h"
/* Synchronous gather over the validated SSA representative tensor. */
void b3_alias_round(const I *src, I *dst, I n) {
    for (I i = 0; i < n; ++i) dst[i] = src[src[i]];
}
