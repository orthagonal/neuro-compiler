/* Offline structural audit of full captured unit; never a live dispatch. */
#define GFN static
#include "body.h"
#include "pack.h"
#include "parallel.h"
#include "parallel_cpu.h"
int audit_cfg(E2SSA *s,GI site,int approved){static R20GPlan q; E2SSA d=*s;d.C=R20G_N;d.E=R20G_E;d.K=R20G_K;d.G=R20G_G;d.P=R20G_P;parallel_plan(*s,d,site,approved,&q);return !!q.ok;}
int audit_cfg_write(E2SSA *s,E2SSA *d,GI site,int approved){static R20GPlan q;parallel_plan(*s,*d,site,approved,&q);if(!q.ok)return 0;for(GI i=0;i<R20G_P;i++)gwrite(*s,*d,&q,i);return 1;}
