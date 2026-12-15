#ifndef NCC_E14_RUNTIME_H
#define NCC_E14_RUNTIME_H
#include "legacy/e17_history/native_e2/pipeline.h"
/* Normalized R14 graph. All arrays are device pointers. Immutable rows, values,
 * and refs must originate from the same graph packer. Capacity metadata only. */
typedef struct {E2I N,R,V,Q,entry;const E2I *blocks,*rows,*values,*refs,*bank;} E14Graph;
typedef struct {E2I *active,*succ,*phi;} E14State;
typedef struct {E2I *reach[2],*dom[2],*ids,*chosen,*accepted;unsigned *bad; E14State proposal;} E14Scratch;
typedef struct {const float *w[3],*b[3];} E14Net;
/* separate input/output/temporary arrays; no aliasing. Fixed launches, no D2H. */
int e14_validate(const E2Runtime*,const E14Graph*,const E14State*,E14Scratch*);
int e14_features(const E2Runtime*,const E14Graph*,const E14State*,float*);
int e14_infer(const E2Runtime*,E2I N,E2I C,const E14Net*,const float*,float*,float*,float*);
/* neural=0 is original indexed replay. neural=1 gates with frozen top-one and
 * positive locator. requested=-1 picks first match; else audits one site. */
int e14_step(const E2Runtime*,const E14Graph*,const E14State*,E14State*,E14Scratch*,E2I requested,E2I neural,const float*loc,const E2I*top);
/* Check a supplied proposal against the exact contraction + input/output proof. */
int e14_certificate(const E2Runtime*,const E14Graph*,const E14State*,const E14State*,E14Scratch*,E2I requested);
/* Fixed N-round replay, same first-match order as indexed R14. Each history
 * entry is the selected stable block ID or -1. Device-resident output and
 * history; distinct input/out/ping/proposal storage. Optional neural proposal
 * path recomputes the frozen model each round. */
int e14_replay(const E2Runtime*,const E14Graph*,const E14State*,E14State*,E14State*,E14Scratch*,E2I*history,E2I neural,const E14Net*locator,const E14Net*selector,float*features,float*hidden0,float*hidden1,float*loc,float*logits,E2I*top);
#endif
