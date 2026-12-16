#ifndef NCC_E17D_STRUCTURED_H
#define NCC_E17D_STRUCTURED_H
#include "compiler/middleend/expressions_plan_emit_plan_masks/expressions.h"
int e17d_structured_plan(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,const E17CExpressions*,E17CPlan*);
int e17d_front_plan(const E2Runtime*,const E17Input*,E17Frontend*,E17BLayout*,E17BSignatures*,E17CExpressions*,E17CPlan*);
#endif
