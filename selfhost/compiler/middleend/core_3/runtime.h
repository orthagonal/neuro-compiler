#ifndef NCC_E17BD_RUNTIME_H
#define NCC_E17BD_RUNTIME_H
#include "compiler/middleend/defuse_bank_bank_transactions/runtime.h"
/* Opt-in standalone live adapter. apply=0 is read-only; apply=1 may
 * mutate the caller's private MIR. Discard MIR on any failure. Never
 * use apply=1 before an SSA-dependent regional splice without the guard. */
int e17bd_live(const E2Runtime*,const E2SSA*,E2Result*,const E17BCAssets*,E2I*stats,int apply);
/* guard[B,F] device lanes: nonzero protects the entire function. */
int e17bd_live_guarded(const E2Runtime*,const E2SSA*,E2Result*,const E17BCAssets*,E2I*,int,const E2I*guard);
int e17bd_live_guarded_mode(const E2Runtime*,const E2SSA*,E2Result*,const E17BCAssets*,E2I*,int,const E2I*,int);
#endif
