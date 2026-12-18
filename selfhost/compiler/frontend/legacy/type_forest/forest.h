#ifndef E4_FOREST_H
#define E4_FOREST_H
#include "compiler/frontend/legacy/ast_lexer/chart.h"
typedef struct {const E2I *accept,*state,*term,*ptr,*choices,*kind,*role;} E4ForestGrammar;
typedef struct {E2Result storage;E2I B,C,E,limit;E2I *control,*heads,*edges,*summary,*expanded,*ready;} E4Forest;
int e4_forest(const E2Runtime*,const E3Lex*,const E3Meta*,const E3TokenStructure*,const E3Chart*,const E4ForestGrammar*,E2I root,E2I E,E2I limit,int epochs,E4Forest*);
int e4_forest_release(const E2Runtime*,E4Forest*);
#endif
#ifndef E4_TRACE_H
#define E4_TRACE_H
typedef struct {E2Result storage;E2I B,R,NC;E2I *rows,*states;} E4Trace;
int e4_trace(const E2Runtime*,const E3Lex*,const E3Chart*,const E4Forest*,const E4ForestGrammar*,E2I NC,int epochs,E4Trace*);
int e4_trace_release(const E2Runtime*,E4Trace*);
#endif
