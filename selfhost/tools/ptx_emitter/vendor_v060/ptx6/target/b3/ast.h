#ifndef B3_AST_H
#define B3_AST_H
#include "ssa.h"
typedef struct { I t,n,m,na; I *spans,*cst,*nodes,*desc,*first,*next,*cf,*cn; char *source,**word; } Ast;
int b3_ast_read(const char *source,const char *packet,Ast *a);
void b3_ast_free(Ast *a);
int b3_plan_write(const char *path,const Plan *p);
int b3_native_plan(const Ast *a,Plan *p,const char *meta);
#endif
