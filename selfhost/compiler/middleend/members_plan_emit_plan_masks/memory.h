#ifndef NCC_E17E_MEMORY_H
#define NCC_E17E_MEMORY_H
#include "compiler/middleend/expressions_plan_emit_plan_masks/expressions.h"
typedef struct { E2Result storage; E2I *index,*keys,*order,*unique; } MemberAnalysis;
typedef struct { E2Result storage; E2I *info,*rows,*member; unsigned *status; } MemberExpressionAnalysis;
int analyze_members(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,const LiteralAnalysis*,const RecordLayoutAnalysis*,MemberAnalysis*);
int release_member_analysis(const E2Runtime*,MemberAnalysis*);
int analyze_member_expressions(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,const LiteralAnalysis*,const MemberAnalysis*,int,MemberExpressionAnalysis*);
int e17e_expressions_release(const E2Runtime*,MemberExpressionAnalysis*);
int e17e_front(const E2Runtime*,const FrontendInput*,FrontendResult*,RecordLayoutAnalysis*,FunctionSignatureAnalysis*,MemberAnalysis*,MemberExpressionAnalysis*);
int e17e_plan(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,const LiteralAnalysis*,const FunctionSignatureAnalysis*,const MemberExpressionAnalysis*,ExpressionPlan*);
int e17e_front_plan(const E2Runtime*,const FrontendInput*,FrontendResult*,RecordLayoutAnalysis*,FunctionSignatureAnalysis*,MemberAnalysis*,MemberExpressionAnalysis*,ExpressionPlan*);
#endif
