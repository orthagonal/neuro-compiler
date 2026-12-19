#ifndef E5_REGIONS_H
#define E5_REGIONS_H
#include "compiler/frontend/legacy/type_forest/forest.h"
typedef struct {E2Result storage;E2I B,T;E2I *rows,*count,*status,*regionof,*sorted,*rank,*first,*last_td,*potential,*possible,*prior,*blocked;} ParseRegions;
/* rows [B,T,5]: action,child,begin,end,structural count (saturating).
 * blocked: initial dependency wave (nonzero when a prior region is needed).
 * This prepares the factorized solve, but does not select a CST. */
int prepare_parse_regions(const E2Runtime*,const LexedTokens*,const TokenMetadata*,const TokenStructure*,const ParseChart*,const TypeParseForest*,const TypeForestGrammar*,ParseRegions*);
int release_parse_regions(const E2Runtime*,ParseRegions*);
#endif
