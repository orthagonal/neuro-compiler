#ifndef NCC_E17V_COMBINED_H
#define NCC_E17V_COMBINED_H
#include "compiler/middleend/members_plan_emit_plan_masks/memory.h"
#include "compiler/middleend/static_2/static.h"
#include "compiler/middleend/array/array.h"
int e17v_plan(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,const E4Literals*,const E17BSignatures*,const E17BLayout*,const E17EExpressions*,const E17RStatic*,const E17TArrays*,E2I,const E2I*,const unsigned char*,E17CPlan*);
int e17v_front_plan(const E2Runtime*,const E17Input*,E17Frontend*,E17BLayout*,E17BSignatures*,E17EMembers*,E17EExpressions*,E17RStatic*,E2I,E17CPlan*);
#endif
