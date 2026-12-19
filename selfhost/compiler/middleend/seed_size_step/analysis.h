#ifndef NCC_E17AB_ANALYSIS_H
#define NCC_E17AB_ANALYSIS_H
#include "compiler/middleend/designator_fp/fp.h"
#include "compiler/middleend/decimal_power_table/decimal.h"
#include "compiler/middleend/strings/strings.h"
#include "compiler/middleend/constants_integer_fold/constants.h"
#include "compiler/middleend/array/array.h"
#include "compiler/middleend/members_plan_emit_plan_masks/memory.h"
/* New expressions use native FP, enum, string and decimal tables. Extra rows:
 * direct-call, function-designator, builtin-inf, unevaluated. */
typedef struct {E2Result storage;E2I *info,*rows,*member,*extra,*complete;} ExpressionAnalysisRows;
typedef struct {FunctionPointerAnalysis fp;RecordLayoutAnalysis layout;FunctionSignatureAnalysis sig;ArrayAnalysis arrays;MemberAnalysis members;DecimalLiteralAnalysis floats;StringLiteralAnalysis strings;EnumAnalysis enums;E2Result designators;E2I*designator;ExpressionAnalysisRows expr;int completed;} SemanticAnalysis;
int analyze_semantics(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,const LiteralAnalysis*,E2I,const E2I*,const unsigned char*,const E2I*,SemanticAnalysis*);
int release_semantic_analysis(const E2Runtime*,SemanticAnalysis*);
#endif
