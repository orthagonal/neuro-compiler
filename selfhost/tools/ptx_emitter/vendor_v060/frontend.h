#ifndef NCC_FRONTEND_H
#define NCC_FRONTEND_H
#include <stdint.h>
/* Caller provides contiguous buffers of specified dimensions. A negative status
   invalidates the output. Weights must be the matching verified manifest. */
int ncc_flags(const int64_t *raw,int t,int length,float *features);
int ncc_encode(const float *weights,const int64_t *ids,const int64_t *raw,const int64_t *length,int batch,int t,float *out);
int ncc_transition(const float *weights,const float *features,const int64_t *context,int rows,float *out);
#endif
