#ifndef NCC_E17AD_PLAN_H
#define NCC_E17AD_PLAN_H
#include "compiler/middleend/control/control.h"
#include "compiler/middleend/initializer_masks_combined/source.h"
/* Native source analysis plus bounded Plan with literal and assertion events. */
typedef struct {E2Compilation compiled;E2Result symbols;FrontendResult front;SemanticAnalysis analysis;ControlStatementAnalysis control;ExpressionPlan plan;StaticDataAnalysis static_data;MemberExpressionAnalysis expressions;E2I*semantic;int completed;} PlannedSourceCompilation;
/* Workspace reservation uses only the input byte capacity, never a host read of device counts. */
static inline E2I e17ad_static_capacity(E2I source_bytes){E2I cap=4096;while(cap<source_bytes&&cap<2097152)cap*=2;return cap;}
int build_frontend_plan(const E2Runtime*,const FrontendInput*,const E2I*,PlannedSourceCompilation*);
int finish_source_plan(const E2Runtime*,const FrontendInput*,const CompilationCapacity*,PlannedSourceCompilation*,E2Plan*,E2SymbolInput*);
int prepare_planned_source(const E2Runtime*,const FrontendInput*,const CompilationCapacity*,const E2I*,PlannedSourceCompilation*,E2Plan*,E2SymbolInput*);
int compile_planned_source(const E2Runtime*,const FrontendInput*,const CompilationCapacity*,const BackendOptimizationAssets*,const E2I*,PlannedSourceCompilation*);
int e17ad_release(const E2Runtime*,PlannedSourceCompilation*);
#endif
