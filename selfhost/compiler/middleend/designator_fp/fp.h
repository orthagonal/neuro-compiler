#ifndef NCC_E17W_FP_H
#define NCC_E17W_FP_H
#include "compiler/frontend/legacy/type_forest/types.h"
#include "compiler/middleend/layout_signatures/layout.h"
typedef struct {E2Result storage;E2I *types,*refs,*table,*qualifiers,*variadic,*keys,*count,*complete,*roots,*sig,*live,*codes;} E17WFP;
int e17w_fp(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,E17WFP*);
int e17w_fp_release(const E2Runtime*,E17WFP*);
int e17w_designators(const E2Runtime*,const E3StructureInput*,const E17WFP*,const E17BSignatures*,E2Result*,E2I**);
#endif
