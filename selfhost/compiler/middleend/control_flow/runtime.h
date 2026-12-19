#ifndef NCC_E14_RUNTIME_H
#define NCC_E14_RUNTIME_H
#include "compiler/shared/device_abi/pipeline.h"
/* Normalized R14 graph. All arrays are device pointers. Immutable rows, values,
 * and refs must originate from the same graph packer. Capacity metadata only. */
typedef struct {E2I N,R,V,Q,entry;const E2I *blocks,*rows,*values,*refs,*bank;} ControlFlowGraph;
typedef struct {E2I *active,*succ,*phi;} ControlFlowState;
typedef struct {E2I *reach[2],*dom[2],*ids,*chosen,*accepted;unsigned *bad; ControlFlowState proposal;} ControlFlowScratch;
typedef struct {const float *w[3],*b[3];} DenseDecisionNetwork;
/* separate input/output/temporary arrays; no aliasing. Fixed launches, no D2H. */
int e14_validate(const E2Runtime*,const ControlFlowGraph*,const ControlFlowState*,ControlFlowScratch*);
int e14_features(const E2Runtime*,const ControlFlowGraph*,const ControlFlowState*,float*);
int e14_infer(const E2Runtime*,E2I N,E2I C,const DenseDecisionNetwork*,const float*,float*,float*,float*);
/* neural=0 is original indexed replay. neural=1 gates with frozen top-one and
 * positive locator. requested=-1 picks first match; else audits one site. */
int e14_step(const E2Runtime*,const ControlFlowGraph*,const ControlFlowState*,ControlFlowState*,ControlFlowScratch*,E2I requested,E2I neural,const float*loc,const E2I*top);
/* Check a supplied proposal against the exact contraction + input/output proof. */
int e14_certificate(const E2Runtime*,const ControlFlowGraph*,const ControlFlowState*,const ControlFlowState*,ControlFlowScratch*,E2I requested);
/* Fixed N-round replay, same first-match order as indexed R14. Each history
 * entry is the selected stable block ID or -1. Device-resident output and
 * history; distinct input/out/ping/proposal storage. Optional neural proposal
 * path recomputes the frozen model each round. */
int e14_replay(const E2Runtime*,const ControlFlowGraph*,const ControlFlowState*,ControlFlowState*,ControlFlowState*,ControlFlowScratch*,E2I*history,E2I neural,const DenseDecisionNetwork*locator,const DenseDecisionNetwork*selector,float*features,float*hidden0,float*hidden1,float*loc,float*logits,E2I*top);
#endif
