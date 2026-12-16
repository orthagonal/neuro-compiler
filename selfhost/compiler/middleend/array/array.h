#ifndef NCC_E17T_ARRAY_H
#define NCC_E17T_ARRAY_H
#include "compiler/middleend/layout_signatures/layout.h"
typedef struct {E2Result storage;E2I *rows,*table,*size,*count,*complete,*typedefs;} E17TArrays;
/* rows: valid,pointer,element; table: 1024 x 2 per batch; size per ID. */
int e17t_arrays(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Literals*,const E4Types*,const E17BLayout*,E17TArrays*);
int e17t_typedef_types(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E17TArrays*,E2I*,E2I*,E2I*);
int e17t_arrays_release(const E2Runtime*,E17TArrays*);
#endif
