#ifndef NCC_E17AJ_SOURCE_E15_H
#define NCC_E17AJ_SOURCE_E15_H
#include "compiler/middleend/masks_prepare_plan/plan.h"
#include "compiler/middleend/adapters_r9/runtime.h"
/* Link-qualified adapter only: caller supplies original trained device assets. */
int e17aj_compile_source_e15(const E2Runtime*,const E2Runtime*,const E2Runtime*,const FrontendInput*,const CompilationCapacity*,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,E2I*,RegionalCandidates*,InlineTileWorkspace*,int,E2I,const E2I*,PlannedSourceCompilation*);
int e17at_compile_source_packed(const E2Runtime*,const E2Runtime*,const E2Runtime*,const FrontendInput*,const CompilationCapacity*,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,E2I*,RegionalCandidates*,InlineTileWorkspace*,int,E2I,const E2I*,PlannedSourceCompilation*);
#endif
