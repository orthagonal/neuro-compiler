#ifndef NCC_E17B_LAYOUT_H
#define NCC_E17B_LAYOUT_H
#include "compiler/middleend/core/runtime.h"
typedef struct {E2Result storage;E2I *fields,*rows,*counts;unsigned *status;} RecordLayoutAnalysis;
/* E37 layout.py LP64 subset. Row order: record candidate, valid, size, align,
 * field valid, offset, size, align, object valid, size, align. Status bit 0
 * means incomplete candidate record. Not complete C17 semantic validity. */
int analyze_record_layout(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const LiteralAnalysis*,const TypeAnalysis*,int,E2I,RecordLayoutAnalysis*);
int release_record_layout(const E2Runtime*,RecordLayoutAnalysis*);
int analyze_frontend_layout(const E2Runtime*,const FrontendInput*,FrontendResult*,RecordLayoutAnalysis*);
typedef struct {E2Result storage;E2I *rows,*parameter_order,*parameter_ptr;unsigned *status;} FunctionSignatureAnalysis;
/* declaration, definition, valid, static, extern, variadic, parameter,
 * parameter rank, parameter count, definition target. E37 bounded types. */
int analyze_function_signatures(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,int,E2I,FunctionSignatureAnalysis*);
int analyze_function_signatures_with_arrays(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,int,E2I,FunctionSignatureAnalysis*,const E2I*);
int release_function_signatures(const E2Runtime*,FunctionSignatureAnalysis*);
int analyze_frontend_signatures(const E2Runtime*,const FrontendInput*,FrontendResult*,RecordLayoutAnalysis*,FunctionSignatureAnalysis*);
#endif
