#ifndef NCC_E17E_MEMORY_H
#define NCC_E17E_MEMORY_H
#include "compiler/middleend/expressions_plan_emit_plan_masks/expressions.h"
typedef struct { E2Result storage; E2I *index,*keys,*order,*unique; } E17EMembers;
typedef struct { E2Result storage; E2I *info,*rows,*member; unsigned *status; } E17EExpressions;
int e17e_members(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,const E4Literals*,const E17BLayout*,E17EMembers*);
int e17e_members_release(const E2Runtime*,E17EMembers*);
int e17e_expressions(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,const E4Literals*,const E17EMembers*,int,E17EExpressions*);
int e17e_expressions_release(const E2Runtime*,E17EExpressions*);
int e17e_front(const E2Runtime*,const E17Input*,E17Frontend*,E17BLayout*,E17BSignatures*,E17EMembers*,E17EExpressions*);
int e17e_plan(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,const E4Literals*,const E17BSignatures*,const E17EExpressions*,E17CPlan*);
int e17e_front_plan(const E2Runtime*,const E17Input*,E17Frontend*,E17BLayout*,E17BSignatures*,E17EMembers*,E17EExpressions*,E17CPlan*);
#endif
