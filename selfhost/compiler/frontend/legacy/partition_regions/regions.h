#ifndef E5_REGIONS_H
#define E5_REGIONS_H
#include "compiler/frontend/legacy/type_forest/forest.h"
typedef struct {E2Result storage;E2I B,T;E2I *rows,*count,*status,*regionof,*sorted,*rank,*first,*last_td,*potential,*possible,*prior,*blocked;} E5Regions;
/* rows [B,T,5]: action,child,begin,end,structural count (saturating).
 * blocked: initial dependency wave (nonzero when a prior region is needed).
 * This prepares the factorized solve, but does not select a CST. */
int e5_regions(const E2Runtime*,const E3Lex*,const E3Meta*,const E3TokenStructure*,const E3Chart*,const E4Forest*,const E4ForestGrammar*,E5Regions*);
int e5_regions_release(const E2Runtime*,E5Regions*);
#endif
