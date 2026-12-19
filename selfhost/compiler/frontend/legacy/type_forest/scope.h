#ifndef E4_SCOPE_H
#define E4_SCOPE_H
#include "forest.h"
typedef struct {E2Result storage;E2I B,NC;E2I *rows,*count,*status,*rejected;} ScopeAnalysis;
int e4_scope(const E2Runtime*,const LexedTokens*,const TokenMetadata*,const TypeParseForest*,const TypeForestTrace*,const E2I*prec,const unsigned char*imported,ScopeAnalysis*);
int e4_scope_release(const E2Runtime*,ScopeAnalysis*);
#endif
