#ifndef E4_FOREST_H
#define E4_FOREST_H
#include "compiler/frontend/legacy/ast_lexer/chart.h"
typedef struct {const E2I *accept,*state,*term,*ptr,*choices,*kind,*role;} TypeForestGrammar;
typedef struct {E2Result storage;E2I B,C,E,limit;E2I *control,*heads,*edges,*summary,*expanded,*ready;} TypeParseForest;
int build_type_parse_forest(const E2Runtime*,const LexedTokens*,const TokenMetadata*,const TokenStructure*,const ParseChart*,const TypeForestGrammar*,E2I root,E2I E,E2I limit,int epochs,TypeParseForest*);
int release_type_parse_forest(const E2Runtime*,TypeParseForest*);
#endif
#ifndef E4_TRACE_H
#define E4_TRACE_H
typedef struct {E2Result storage;E2I B,R,NC;E2I *rows,*states;} TypeForestTrace;
int trace_type_forest(const E2Runtime*,const LexedTokens*,const ParseChart*,const TypeParseForest*,const TypeForestGrammar*,E2I NC,int epochs,TypeForestTrace*);
int release_type_forest_trace(const E2Runtime*,TypeForestTrace*);
#endif
