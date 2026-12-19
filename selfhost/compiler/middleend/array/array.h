#ifndef NCC_E17T_ARRAY_H
#define NCC_E17T_ARRAY_H
#include "compiler/middleend/layout_signatures/layout.h"
typedef struct {E2Result storage;E2I *rows,*table,*size,*count,*complete,*typedefs;} ArrayAnalysis;
/* rows: valid,pointer,element; table: 1024 x 2 per batch; size per ID. */
int analyze_arrays(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const LiteralAnalysis*,const TypeAnalysis*,const RecordLayoutAnalysis*,ArrayAnalysis*);
int resolve_array_typedefs(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const ArrayAnalysis*,E2I*,E2I*,E2I*);
int release_array_analysis(const E2Runtime*,ArrayAnalysis*);
#endif
