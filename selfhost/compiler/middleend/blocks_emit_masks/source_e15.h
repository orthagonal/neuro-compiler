#ifndef NCC_E17D_SOURCE_E15
#define NCC_E17D_SOURCE_E15
#include "source.h"
#include "compiler/middleend/adapters_r9/runtime.h"
/* The caller owns CFG assets/history and E11/E12 capacity-sized workspace.
 * Same device and stream across the three runtime interfaces. */
int e17d_compile_source_e15(const E2Runtime*,const E2Runtime*,const E2Runtime*,const FrontendInput*,const CompilationCapacity*,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,E2I*,RegionalCandidates*,InlineTileWorkspace*,int,E2I,SourceCompilation*);
#endif
