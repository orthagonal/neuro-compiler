#ifndef NCC_E17D_STRUCTURED_H
#define NCC_E17D_STRUCTURED_H
#include "compiler/middleend/expressions_plan_emit_plan_masks/expressions.h"
int e17d_structured_plan(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,const ScalarExpressionAnalysis*,ExpressionPlan*);
int e17d_front_plan(const E2Runtime*,const FrontendInput*,FrontendResult*,RecordLayoutAnalysis*,FunctionSignatureAnalysis*,ScalarExpressionAnalysis*,ExpressionPlan*);
#endif
