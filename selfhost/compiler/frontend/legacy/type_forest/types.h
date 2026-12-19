#ifndef E4_TYPES_H
#define E4_TYPES_H
#include "compiler/frontend/legacy/ast_lexer/semantic_structure.h"
typedef struct {E2Result storage;E2I *tags,*tag_lookup,*types,*refs;int target_long_bytes;} TypeAnalysis;
int analyze_types(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const E2I*,TypeAnalysis*);
int analyze_types_for_target(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const E2I*,int,TypeAnalysis*);
int release_type_analysis(const E2Runtime*,TypeAnalysis*);
#endif
