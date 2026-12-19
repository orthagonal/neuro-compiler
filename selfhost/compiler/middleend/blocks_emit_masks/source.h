#ifndef NCC_E17D_SOURCE_H
#define NCC_E17D_SOURCE_H
#include "structured.h"
#include "compiler/middleend/ssa_mir/runtime.h"
/* Bounds are selected by caller before compilation. B=1, preprocessed scalar
 * source only. No host query of logical Plan counts or symbol names. */
typedef struct {E2I K,F,V,E,G,LC,P,O,N,M,TEXT,OBJ,L;} CompilationCapacity;
typedef struct {E2Compilation compiled;E2Result symbols;FrontendResult front;RecordLayoutAnalysis layout;FunctionSignatureAnalysis signatures;ScalarExpressionAnalysis expressions;ExpressionPlan plan;int completed;} SourceCompilation;
int prepare_source_compilation(const E2Runtime*,const FrontendInput*,const CompilationCapacity*,SourceCompilation*,E2Plan*,E2SymbolInput*);
int compile_prepared_source(const E2Runtime*,const FrontendInput*,const CompilationCapacity*,const BackendOptimizationAssets*,SourceCompilation*);
int release_source_compilation(const E2Runtime*,SourceCompilation*);
#endif
