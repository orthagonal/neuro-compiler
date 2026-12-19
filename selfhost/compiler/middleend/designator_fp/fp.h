#ifndef NCC_E17W_FP_H
#define NCC_E17W_FP_H
#include "compiler/frontend/legacy/type_forest/types.h"
#include "compiler/middleend/layout_signatures/layout.h"
typedef struct {E2Result storage;E2I *types,*refs,*table,*qualifiers,*variadic,*keys,*count,*complete,*roots,*sig,*live,*codes;} FunctionPointerAnalysis;
int analyze_function_pointers(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,FunctionPointerAnalysis*);
int release_function_pointer_analysis(const E2Runtime*,FunctionPointerAnalysis*);
int analyze_function_designators(const E2Runtime*,const StructureAnalysisInput*,const FunctionPointerAnalysis*,const FunctionSignatureAnalysis*,E2Result*,E2I**);
#endif
