#ifndef NL_INFERENCE_H
#define NL_INFERENCE_H
#include "core.h"
/* Float32 weights are packed in the fixed order documented by export_models.py.
 * Runtime MLP: 50 -> 64 -> 64 -> 1, normalization then SiLU. */
NL_API int nl_runtime_predict(const float *x,size_t b,const float *params,size_t count,float *out);
/* Placement graph leaf (n<=24, widths 48 or 64, 3 layers).
 * Inputs: sizes[n], edges[k,2], weights[k]. Outputs: start[m], pair[m,m],
 * m>=n, m<=24. Preserve zero-padded hidden vectors for masked decoding. */
NL_API int nl_graph_logits(const int64_t *sizes,const int64_t *edges,const float *weights,size_t n,size_t k,size_t m,size_t width,const float *params,size_t count,float *start,float *pair);
#endif
