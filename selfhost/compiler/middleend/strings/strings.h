#ifndef NCC_E17Y_STRINGS_H
#define NCC_E17Y_STRINGS_H
#include "compiler/frontend/legacy/ast_lexer/semantic_structure.h"
typedef struct {E2Result storage;E2I P,*rows,*count,*complete;unsigned char*data;} E17YStrings;
/* Packed original E37 string decoder. rows: valid,offset,length. */
int e17y_strings(const E2Runtime*,const E3StructureInput*,E2I,const E2I*,const unsigned char*,E2I,E17YStrings*);
int e17y_strings_release(const E2Runtime*,E17YStrings*);
#endif
