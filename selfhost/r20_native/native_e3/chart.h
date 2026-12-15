#ifndef E3_CHART_H
#define E3_CHART_H
#include "token_structure.h"
typedef struct {const E2I *accept,*state,*cp,*cr,*rp,*rr,*tp,*tr;int root_only,cooperative;} E3Grammar;
typedef struct {E2Result storage;E2I B,T,C,H;E2I *facts,*forward,*reverse,*control;unsigned long long *keys;int cooperative;} E3Chart;
/* Immutable grammar tables from frozen D3 expansion. No input-dependent
 * grammar generation, chart inspection or completion polling on the host. */
int e3_chart(const E2Runtime*,const E3Lex*,const E3Meta*,const E3TokenStructure*,const E3Grammar*,E2I capacity,int epochs,E3Chart*);
int e3_chart_release(const E2Runtime*,E3Chart*);
#endif
