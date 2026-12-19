#include "ast.h"
#include <stdio.h>
int main(int argc,char **argv){if(argc!=6){fprintf(stderr,"usage: native_semantic source.c input.ast output.plan output.ssa functions.json\n");return 1;}for(int i=3;i<6;i++)remove(argv[i]);Ast a;Plan p;SSA s;if(!b3_ast_read(argv[1],argv[2],&a))return 2;if(!b3_native_plan(&a,&p,argv[5])){b3_ast_free(&a);return 3;}int ok=b3_ssa(&p,&s);if(ok)ok=s.accepted[0]&&b3_plan_write(argv[3],&p)&&b3_write(argv[4],&s);b3_free(&s);b3_plan_free(&p);b3_ast_free(&a);if(!ok)for(int i=3;i<6;i++)remove(argv[i]);return ok?0:4;}
