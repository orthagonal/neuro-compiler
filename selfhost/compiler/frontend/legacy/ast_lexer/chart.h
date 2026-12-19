#ifndef E3_CHART_H
#define E3_CHART_H
#include "token_structure.h"
typedef struct {const E2I *accept,*state,*cp,*cr,*rp,*rr,*tp,*tr;int root_only,cooperative;} ChartGrammar;
typedef struct {E2Result storage;E2I B,T,C,H;E2I *facts,*forward,*reverse,*control;unsigned long long *keys;int cooperative;} ParseChart;
/* Immutable grammar tables from frozen D3 expansion. No input-dependent
 * grammar generation, chart inspection or completion polling on the host. */
int build_parse_chart(const E2Runtime*,const LexedTokens*,const TokenMetadata*,const TokenStructure*,const ChartGrammar*,E2I capacity,int epochs,ParseChart*);
int release_parse_chart(const E2Runtime*,ParseChart*);
#endif
