#ifndef E4_SCOPE_H
#define E4_SCOPE_H
#include "forest.h"
typedef struct {E2Result storage;E2I B,NC;E2I *rows,*count,*status,*rejected;} E4Scope;
int e4_scope(const E2Runtime*,const E3Lex*,const E3Meta*,const E4Forest*,const E4Trace*,const E2I*prec,const unsigned char*imported,E4Scope*);
int e4_scope_release(const E2Runtime*,E4Scope*);
#endif
