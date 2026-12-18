#ifndef E4_TYPES_H
#define E4_TYPES_H
#include "compiler/frontend/legacy/ast_lexer/semantic_structure.h"
typedef struct {E2Result storage;E2I *tags,*tag_lookup,*types,*refs;int target_long_bytes;} E4Types;
int e4_types(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E2I*,E4Types*);
int e4_types_target(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E2I*,int,E4Types*);
int e4_types_release(const E2Runtime*,E4Types*);
#endif
