#ifndef NCC_PREPARE_NATIVE_H
#define NCC_PREPARE_NATIVE_H
#include <stdint.h>
/* Inputs use the frozen A19/A22 fields. n is number of tokens; buffers
 * include one zero sentinel at n. Import mask is provided by caller.
 * Return 1 balanced, 0 malformed, negative capacity/input error. */
int ncc_metadata(const char *s,int bytes,const int64_t *lex,int n,const unsigned char *imported,int64_t *ids,int64_t *terms,int64_t *features,int64_t *spell,unsigned char *flags,unsigned char *types,unsigned char *partition);
int ncc_bounds(const int64_t *features,const unsigned char *types,int n,int unsafe,int extension,int64_t *counts,int64_t *spine);
#endif
