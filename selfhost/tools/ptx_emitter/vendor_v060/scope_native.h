#ifndef NCC_SCOPE_NATIVE_H
#define NCC_SCOPE_NATIVE_H
#include <stdint.h>
/* Single contiguous translation unit, structurally valid preorder CST.
 * x columns [kind,begin,end,parent,ordinal,role]. Output bad[n,3] is
 * operator, precedence, typedef. Returns 1 valid, 0 invalid, -1 malformed. */
int ncc_scope(const int64_t *x,int n,int t,const int64_t *spell,const int64_t *prec,const unsigned char *tdflag,const unsigned char *imported,unsigned char *bad);
/* Optional transactional export of validated file-scope spelling bindings. */
int ncc_scope_context(const int64_t *x,int n,int t,const int64_t *spell,const int64_t *prec,const unsigned char *tdflag,const unsigned char *imported,unsigned char *bad,unsigned char *context,int context_n);
int ncc_convert_trace(const int64_t *trace,int n,int64_t *x);
#endif
