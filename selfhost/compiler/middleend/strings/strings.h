#ifndef NCC_E17Y_STRINGS_H
#define NCC_E17Y_STRINGS_H
#include "compiler/frontend/legacy/ast_lexer/semantic_structure.h"
typedef struct {E2Result storage;E2I P,*rows,*count,*complete;unsigned char*data;} StringLiteralAnalysis;
/* Packed original E37 string decoder. rows: valid,offset,length. */
int analyze_string_literals(const E2Runtime*,const StructureAnalysisInput*,E2I,const E2I*,const unsigned char*,E2I,StringLiteralAnalysis*);
int release_string_literals(const E2Runtime*,StringLiteralAnalysis*);
#endif
