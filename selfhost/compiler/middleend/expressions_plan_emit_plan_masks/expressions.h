#ifndef NCC_E17C_EXPRESSIONS_H
#define NCC_E17C_EXPRESSIONS_H
#include "compiler/middleend/layout_signatures/layout.h"
typedef struct {E2Result storage;E2I *info,*rows,*dfs;unsigned *status;} E17CExpressions;
/* Scalar subset only, status not whole C17 validity. */
int e17c_expressions(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Literals*,const E4Types*,int,E17CExpressions*);
int e17c_expressions_release(const E2Runtime*,E17CExpressions*);
int e17c_front(const E2Runtime*,const E17Input*,E17Frontend*,E17BLayout*,E17BSignatures*,E17CExpressions*);
typedef struct {E2Result storage; E2Plan plan; E2I *value_event; unsigned *status;} E17CPlan;
int e17c_scalar_plan(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,const E17CExpressions*,E17CPlan*);
int e17c_plan_release(const E2Runtime*,E17CPlan*);
int e17c_front_plan(const E2Runtime*,const E17Input*,E17Frontend*,E17BLayout*,E17BSignatures*,E17CExpressions*,E17CPlan*);
#endif
