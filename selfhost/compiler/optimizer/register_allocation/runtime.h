#ifndef NCC_E8_RUNTIME_H
#define NCC_E8_RUNTIME_H
#include "compiler/shared/device_abi/pipeline.h"
/* Caller supplies device-resident packed K5 inputs. N=32, width in 8/16/32/64,
 * valid topological node references. Assets are immutable device allocations. */
typedef struct {E2I B;const E2I *op,*ref,*val,*width,*out;} PackedRewriteGraph;
typedef struct {E2I input,hidden,hidden2,classes;const float *w0,*b0,*nw,*nb,*w1,*b1,*w2,*b2;} RewriteClassifier;
typedef struct {E2I C,K;const E2I *kind,*literal,*same,*widths,*bucket;} RootRewriteBank;
typedef struct {E2I C,K;const E2I *op,*ref,*fixed,*val,*out,*widths,*act,*alias,*newop,*newref,*nu,*nr,*lv,*keys,*index_ids,*hash_weights;} RegionRewriteBank;
typedef struct {E2Result storage;E2I B,R,K;E2I *ids,*match;float *logits;} RewriteProposals;
typedef struct {E2Result storage;E2I B,R;E2I *op,*ref,*val,*root,*live,*ok;} GraphRewriteResult;
int propose_root_rewrites(const E2Runtime*,const PackedRewriteGraph*,const RootRewriteBank*,const RewriteClassifier*,E2I k,int lookup,RewriteProposals*);
int propose_region_rewrites(const E2Runtime*,const PackedRewriteGraph*,const RegionRewriteBank*,const RewriteClassifier*,E2I k,int lookup,RewriteProposals*);
/* Apply one proposed region ID per graph, rechecking compatibility. Root order
 * is B*R, padded with -1. Outputs are 64-row tensors, not production SSA. */
int apply_region_rewrites(const E2Runtime*,const PackedRewriteGraph*,const RegionRewriteBank*,const E2I*,E2I R,const E2I*,GraphRewriteResult*);
typedef struct {E2I B,O,V;const E2I *h,*o,*valid,*home,*begin,*end,*active,*width;} AllocationRefinementInput;
typedef struct {const float *e0w,*e0b,*e1w,*e1b,*qkvw,*qkvb,*aw,*ab,*ow,*ob,*s0w,*s0b,*s1w,*s1b,*s2w,*s2b;const E2I *bank;E2I C;} AllocationRefinementModel;
typedef struct {E2Result storage;E2I *home,*size;} AllocationRefinementResult;
/* R6's archived single-block scalar ABI only. k=0 reproduces indexed lookup;
 * k>0 is experimental until exact CUDA top-k tie behavior is qualified. */
int refine_register_allocation(const E2Runtime*,const AllocationRefinementInput*,const AllocationRefinementModel*,E2I k,int rounds,int guard,AllocationRefinementResult*);
int release_rewrite_storage(const E2Runtime*,E2Result*);
#endif
