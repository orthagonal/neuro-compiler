#ifndef NCC_E17BC_RUNTIME_H
#define NCC_E17BC_RUNTIME_H
#include "compiler/middleend/features_counts_length/runtime.h"
/* Proposal-only adapter to original R11 def-use model. Caller supplies
 * prepacked unique definitions (E13 bank ABI), distinct candidate pairs per
 * destination, original MIR text windows, and optionally independently
 * proven per-pair certificates. All arrays device-resident. */
typedef struct {PackedDecisionNetwork locator,selector;const E2I*bank;} DefUseRewriteAssets;
typedef struct {E2I B,V,Q,N,L;const E2I *count,*length,*metadata,*dst,*definitions,*pairs,*proof;const unsigned char*raw;} DefUseRewriteInput;
typedef struct {ScheduleDecisionResult neural;E2I *pair_ids,*bindings,*selected_sources,*options;} DefUseRewriteResult;
int propose_def_use_rewrites(const E2Runtime*,const DefUseRewriteInput*,const DefUseRewriteAssets*,DefUseRewriteResult*);
int release_def_use_result(const E2Runtime*,DefUseRewriteResult*);
#endif
