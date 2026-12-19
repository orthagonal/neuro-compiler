#ifndef NCC_E17C_EXPRESSIONS_H
#define NCC_E17C_EXPRESSIONS_H
#include "compiler/middleend/layout_signatures/layout.h"
typedef struct {E2Result storage;E2I *info,*rows,*dfs;unsigned *status;} ScalarExpressionAnalysis;
/* Scalar subset only, status not whole C17 validity. */
int analyze_scalar_expressions(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const LiteralAnalysis*,const TypeAnalysis*,int,ScalarExpressionAnalysis*);
int release_scalar_expressions(const E2Runtime*,ScalarExpressionAnalysis*);
int e17c_front(const E2Runtime*,const FrontendInput*,FrontendResult*,RecordLayoutAnalysis*,FunctionSignatureAnalysis*,ScalarExpressionAnalysis*);
typedef struct {E2Result storage; E2Plan plan; E2I *value_event; unsigned *status;} ExpressionPlan;
int plan_scalar_expressions(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,const ScalarExpressionAnalysis*,ExpressionPlan*);
int release_expression_plan(const E2Runtime*,ExpressionPlan*);
int e17c_front_plan(const E2Runtime*,const FrontendInput*,FrontendResult*,RecordLayoutAnalysis*,FunctionSignatureAnalysis*,ScalarExpressionAnalysis*,ExpressionPlan*);
#endif
