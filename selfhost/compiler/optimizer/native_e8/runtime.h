#ifndef NCC_E8_RUNTIME_H
#define NCC_E8_RUNTIME_H
#include "legacy/e17_history/native_e2/pipeline.h"
/* Caller supplies device-resident packed K5 inputs. N=32, width in 8/16/32/64,
 * valid topological node references. Assets are immutable device allocations. */
typedef struct {E2I B;const E2I *op,*ref,*val,*width,*out;} E8Graph;
typedef struct {E2I input,hidden,hidden2,classes;const float *w0,*b0,*nw,*nb,*w1,*b1,*w2,*b2;} E8Classifier;
typedef struct {E2I C,K;const E2I *kind,*literal,*same,*widths,*bucket;} E8RootBank;
typedef struct {E2I C,K;const E2I *op,*ref,*fixed,*val,*out,*widths,*act,*alias,*newop,*newref,*nu,*nr,*lv,*keys,*index_ids,*hash_weights;} E8RegionBank;
typedef struct {E2Result storage;E2I B,R,K;E2I *ids,*match;float *logits;} E8Proposals;
typedef struct {E2Result storage;E2I B,R;E2I *op,*ref,*val,*root,*live,*ok;} E8Edit;
int e8_root_propose(const E2Runtime*,const E8Graph*,const E8RootBank*,const E8Classifier*,E2I k,int lookup,E8Proposals*);
int e8_region_propose(const E2Runtime*,const E8Graph*,const E8RegionBank*,const E8Classifier*,E2I k,int lookup,E8Proposals*);
/* Apply one proposed region ID per graph, rechecking compatibility. Root order
 * is B*R, padded with -1. Outputs are 64-row tensors, not production SSA. */
int e8_region_apply(const E2Runtime*,const E8Graph*,const E8RegionBank*,const E2I*,E2I R,const E2I*,E8Edit*);
typedef struct {E2I B,O,V;const E2I *h,*o,*valid,*home,*begin,*end,*active,*width;} E8R6Input;
typedef struct {const float *e0w,*e0b,*e1w,*e1b,*qkvw,*qkvb,*aw,*ab,*ow,*ob,*s0w,*s0b,*s1w,*s1b,*s2w,*s2b;const E2I *bank;E2I C;} E8R6Model;
typedef struct {E2Result storage;E2I *home,*size;} E8R6Result;
/* R6's archived single-block scalar ABI only. k=0 reproduces indexed lookup;
 * k>0 is experimental until exact CUDA top-k tie behavior is qualified. */
int e8_r6_refine(const E2Runtime*,const E8R6Input*,const E8R6Model*,E2I k,int rounds,int guard,E8R6Result*);
int e8_release(const E2Runtime*,E2Result*);
#endif
