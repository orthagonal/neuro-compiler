#ifndef NCC_LOWER_NATIVE_H
#define NCC_LOWER_NATIVE_H
#include <stdint.h>
/* Single-unit A19 resident lowering, from verified compact numeric CST.
 * rows[2*n,9], order[2*n], emit[2*n], reason/target/source[n,2], bad[n].
 * All output pointers caller-owned. Return 1 accepted, 0 unsupported,
 * -1 malformed/invalid capacity. Flags has t+1 rows of 13 bytes (zero sentinel). */
int ncc_lower(const int64_t *x,int n,int t,const unsigned char *flags,const int64_t *spell,int64_t *rows,int64_t *order,unsigned char *emit,int64_t *reason,int64_t *target,int64_t *source,unsigned char *bad);
#endif
