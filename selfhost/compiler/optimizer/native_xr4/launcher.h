#ifndef NCC_XR4_LAUNCHER_H
#define NCC_XR4_LAUNCHER_H
/* Host schedules GPU kernels only; no graph contents, labels, logits or
 * commit counts are retrieved. New stage is enabled in the experimental build. */
#include "legacy/e17_history/native_e2/pipeline.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static int xr4_run(const E2Runtime *rt,E2FinalSSA *f){
 E2SSA *s=&f->ssa;E2I C=s->C,E=s->E,P=s->P;
 if(s->B!=1||C<1||C>1000000||E<0||E>C||P<0||P>1000000||!s->counts||!s->order||!s->rows||!s->args||!s->mem||!s->call||!s->targets||!s->live||!s->producer||(P&&!s->phi))return 1;
 E2I *rank=0,*uses=0,*owner=0,*plan=0,*stats=0;int rc=0;void *owned[5]={0};size_t n=0;
 #define XR_ALLOC(v,k) do{if(!rc){void *p=0;rc=rt->alloc(rt->user,&p,(size_t)(k)*sizeof(E2I));if(!rc&&!p)rc=1;if(!rc){owned[n++]=p;v=(E2I*)p;}}}while(0)
 #define XR_RUN(name,lanes,...) do{if(!rc){void *aa[]={__VA_ARGS__};rc=rt->launch(rt->user,#name,(unsigned)(lanes),1,aa);}}while(0)
 XR_ALLOC(rank,C);XR_ALLOC(uses,C);XR_ALLOC(owner,C);XR_ALLOC(plan,C*7);XR_ALLOC(stats,5);
 XR_RUN(ncc_xr4_init,C>5?C:5,&C,&rank,&uses,&owner,&plan,&stats);
 XR_RUN(ncc_xr4_context,C>P?C:P,&C,&E,&P,&s->counts,&s->order,&s->args,&s->mem,&s->phi,&s->live,&s->producer,&rank,&uses);
 XR_RUN(ncc_xr4_propose,C,&C,&E,&P,&s->counts,&s->rows,&s->args,&s->mem,&s->call,&s->targets,&s->live,&s->producer,&rank,&uses,&plan,&owner,&stats);
 XR_RUN(ncc_xr4_commit,C,&C,&s->rows,&s->args,&s->live,&plan,&owner,&stats);
 const char *report=getenv("NCC_XR4_REPORT");if(report&&!strcmp(report,"1")){XR_RUN(ncc_xr4_report,1,&stats);}
 if(n){int q=rt->sync(rt->user);if(!rc)rc=q;}
 while(n){int q=rt->release(rt->user,owned[--n]);if(!rc)rc=q;}
 return rc;
 #undef XR_ALLOC
 #undef XR_RUN
}
#endif
