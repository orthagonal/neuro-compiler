#ifndef NCC_E16_INTEGRATED_H
#define NCC_E16_INTEGRATED_H
#include "runtime.h"
#include "compiler/middleend/adapters_r9/runtime.h"
#include "compiler/middleend/core/runtime.h"
/* Common runtime, one context and ordered stream. Still accepts a Plan, not
 * source. Other exported research launchers require separate certified ABIs. */
int e16_compile_plan(CudaRuntime*,const E2Plan*,const E2SymbolInput*,E2I,E2I,E2I,E2I,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,E2I*,RegionalCandidates*,InlineTileWorkspace*,int,E2I,E2Compilation*);
#endif
