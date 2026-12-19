#ifndef NCC_E17V_SOURCE_H
#define NCC_E17V_SOURCE_H
#include "combined.h"
#include "compiler/middleend/blocks_emit_masks/source.h"
#include "compiler/middleend/ssa_mir/runtime.h"
/* Bounds are selected by caller before compilation. B=1, preprocessed bounded
 * source only. No host query of logical Plan counts or symbol names. */

typedef struct {E2Compilation compiled;E2Result symbols;FrontendResult front;RecordLayoutAnalysis layout;FunctionSignatureAnalysis signatures;MemberAnalysis members;MemberExpressionAnalysis expressions;ExpressionPlan plan;StaticDataAnalysis static_data;int completed;} InitializerCompilation;
int prepare_initializer_compilation(const E2Runtime*,const FrontendInput*,const CompilationCapacity*,InitializerCompilation*,E2Plan*,E2SymbolInput*);
int compile_with_initializers(const E2Runtime*,const FrontendInput*,const CompilationCapacity*,const BackendOptimizationAssets*,InitializerCompilation*);
int release_initializer_compilation(const E2Runtime*,InitializerCompilation*);
#endif
