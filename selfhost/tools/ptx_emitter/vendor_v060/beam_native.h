#ifndef NCC_BEAM_NATIVE_H
#define NCC_BEAM_NATIVE_H
#include <stdint.h>
/* Prepared single-unit search: inputs are the A22 numeric tensors, length+1
 * rows. Grammar is the verified grammar.bin byte buffer. Output rows are
 * compact OPEN nodes [action,begin,end,parent,ordinal], or negative error. */
int ncc_trace(const int64_t *actions,const int64_t *positions,int steps,int length,int64_t *rows,int capacity);
int ncc_cst_check(const unsigned char *grammar,const int64_t *lex,int length,const int64_t *rows,int n);
int ncc_beam(const float *weights,const unsigned char *grammar,const float *features,const int64_t *tokens,const int64_t *lex,const int64_t *counts,const int64_t *spine,int length,int width,float penalty,int64_t *rows,int capacity);
#endif
