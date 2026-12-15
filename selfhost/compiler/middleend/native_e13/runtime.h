#ifndef NCC_E13_RUNTIME_H
#define NCC_E13_RUNTIME_H
#include "legacy/e17_history/native_e2/pipeline.h"
/* These are bounded research tensor contracts, not a full ResidentMIR adapter.
 * Caller owns buffers, capacities and stream; no intermediate downloads.
 * For substitution, certified is a separate proof result; neural scores are not proofs. */
int e13_substitute(const E2Runtime*,E2I B,E2I N,E2I R,const E2I*,const E2I*,const E2I*,const E2I*,const E2I*,const E2I*,E2I*,E2I*);
int e13_defuse_match(const E2Runtime*,E2I B,E2I V,E2I Q,E2I K,const E2I*,const E2I*,const E2I*,E2I*);
int e13_schedule_gate(const E2Runtime*,E2I B,E2I N,E2I R,const E2I*,const E2I*,const E2I*,const E2I*,E2I*,unsigned*,E2I*);
int e13_schedule_apply(const E2Runtime*,E2I B,E2I N,E2I R,const E2I*,const E2I*,const E2I*,E2I*);
/* Stack scratch buffers a,b = B*N*O, ra,rb = B, bad = 1, ok = 1. */
int e13_stack_gate(const E2Runtime*,E2I B,E2I N,E2I O,const E2I*,const E2I*,const E2I*,const E2I*,E2I*,E2I*,E2I*,E2I*,unsigned*,E2I*);
/* R11 MLPs, 192 input features; trained locator H=64 C=1, selector H=96 C=6 or 18.
 * Caller owns R*H scratch buffers, R*C raw/masked logits, R*K IDs. */
int e13_mlp(const E2Runtime*,E2I R,E2I H,E2I C,const float*,const float*,const float*,const float*,const float*,float*,float*,float*);
int e13_retrieve(const E2Runtime*,E2I R,E2I C,E2I K,const float*,const E2I*,float*,E2I*,E2I*);
#endif
