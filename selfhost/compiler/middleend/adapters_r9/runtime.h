#ifndef NCC_E15_RUNTIME_H
#define NCC_E15_RUNTIME_H
#include "compiler/middleend/control_flow/runtime.h"
#include "compiler/middleend/inlining_tiles/runtime.h"
typedef struct {const E2I *bank; DenseDecisionNetwork locator,selector; int neural; int rounds;} ControlFlowRewriteAssets;
/* In-place finalized SSA. Only accepted E14 contractions with one predecessor
 * are committed. B=1, K<=63, C<=2048, G/P<=65536. Outside this bound caller
 * must explicitly bypass this optional optimization, not use CPU fallback.
 * History has F*rounds entries, device pointer, -1 means no applied edit. */
int rewrite_control_flow(const E2Runtime*,E2FinalSSA*,const ControlFlowRewriteAssets*,E2I *history);
/* Same learned E6/R19 integrated pipeline, with optional E14 CFG contraction
 * after SSA finalization and before learned SSA/MIR lowering. */
int compile_plan_with_control_flow_rewrites(const E2Runtime*,const E2Runtime*,const E2Runtime*,const E2Plan*,const E2SymbolInput*,E2I,E2I,E2I,E2I,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,E2I*,RegionalCandidates*,InlineTileWorkspace*,int,E2I,E2Compilation*);
/* Identical E15 pipeline, selecting E37 packed dependencies. */
int compile_packed_plan_with_control_flow_rewrites(const E2Runtime*,const E2Runtime*,const E2Runtime*,const E2Plan*,const E2SymbolInput*,E2I,E2I,E2I,E2I,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,E2I*,RegionalCandidates*,InlineTileWorkspace*,int,E2I,E2Compilation*);
#endif
