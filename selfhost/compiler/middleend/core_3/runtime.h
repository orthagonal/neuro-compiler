#ifndef NCC_E17BD_RUNTIME_H
#define NCC_E17BD_RUNTIME_H
#include "compiler/middleend/defuse_bank_bank_transactions/runtime.h"
/* Opt-in standalone live adapter. apply=0 is read-only; apply=1 may
 * mutate the caller's private MIR. Discard MIR on any failure. Never
 * use apply=1 before an SSA-dependent regional splice without the guard. */
int rewrite_live_def_use(const E2Runtime*,const E2SSA*,E2Result*,const DefUseRewriteAssets*,E2I*stats,int apply);
/* guard[B,F] device lanes: nonzero protects the entire function. */
int rewrite_live_def_use_guarded(const E2Runtime*,const E2SSA*,E2Result*,const DefUseRewriteAssets*,E2I*,int,const E2I*guard);
int rewrite_live_def_use_guarded_mode(const E2Runtime*,const E2SSA*,E2Result*,const DefUseRewriteAssets*,E2I*,int,const E2I*,int);
#endif
