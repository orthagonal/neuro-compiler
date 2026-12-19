#ifndef NCC_E17V_COMBINED_H
#define NCC_E17V_COMBINED_H
#include "compiler/middleend/members_plan_emit_plan_masks/memory.h"
#include "compiler/middleend/static_2/static.h"
#include "compiler/middleend/array/array.h"
int e17v_plan(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,const LiteralAnalysis*,const FunctionSignatureAnalysis*,const RecordLayoutAnalysis*,const MemberExpressionAnalysis*,const StaticDataAnalysis*,const ArrayAnalysis*,E2I,const E2I*,const unsigned char*,ExpressionPlan*);
int e17v_front_plan(const E2Runtime*,const FrontendInput*,FrontendResult*,RecordLayoutAnalysis*,FunctionSignatureAnalysis*,MemberAnalysis*,MemberExpressionAnalysis*,StaticDataAnalysis*,E2I,ExpressionPlan*);
#endif
