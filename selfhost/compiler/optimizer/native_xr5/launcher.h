#ifndef NCC_XR5_LAUNCHER_H
#define NCC_XR5_LAUNCHER_H
/* Host submits capacity-sized launches only. All proof gates and commit
 * decisions remain device-resident. No D2H or CPU graph manipulation. */
#include "legacy/e17_history/native_e2/pipeline.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static int xr5_run(const E2Runtime*rt,E2FinalSSA*f){
 E2SSA*s=&f->ssa;E2I C=s->C,E=s->E,N=s->K,F=s->F,G=s->G,P=s->P,M=G+P;
 if(s->B!=1||C<1||C>1000000||E<0||E>C||N<1||N>4096||F<1||F>C||F>4096||G<0||G>1000000||P<0||P>1000000||!s->counts||!s->rows||!s->args||!s->targets||!s->mem||!s->call||!s->live||!s->blocks||!s->producer||!f->active||!f->reach||(E&&!s->order)||(G&&!s->edges)||(P&&!s->phi))return 1;
 int *rank=0,*term=0,*last=0,*number=0,*seen=0,*choice=0,*old=0,*next=0,*entry=0,*bad=0,*stats=0,*flags=0,*scan0=0,*scan1=0;E2I *e2=0,*p2=0;void*owned[17];size_t n=0;int rc=0;
 #define XR5MAX(a,b) ((a)>(b)?(a):(b))
 #define XR5_ALLOC(v,k,T) do{if(!rc){void*q=0;size_t len=(size_t)(k);rc=rt->alloc(rt->user,&q,(len?len:1)*sizeof(T));if(!rc&&!q)rc=1;if(!rc){owned[n++]=q;v=(T*)q;}}}while(0)
 #define XR5_RUN(name,lanes,...) do{if(!rc&&(lanes)>0){void*aa[]={__VA_ARGS__};rc=rt->launch(rt->user,#name,(unsigned)(lanes),1,aa);}}while(0)
 XR5_ALLOC(rank,C,int);XR5_ALLOC(term,N,int);XR5_ALLOC(last,N,int);XR5_ALLOC(number,N,int);XR5_ALLOC(seen,2*N,int);XR5_ALLOC(choice,N,int);XR5_ALLOC(old,N,int);XR5_ALLOC(next,N,int);XR5_ALLOC(entry,F,int);XR5_ALLOC(bad,1,int);XR5_ALLOC(stats,8,int);XR5_ALLOC(flags,M,int);XR5_ALLOC(scan0,M,int);XR5_ALLOC(scan1,M,int);XR5_ALLOC(e2,2*G,E2I);XR5_ALLOC(p2,3*P,E2I);
 int*isel_ids=0;XR5_ALLOC(isel_ids,C,int);
 XR5_RUN(ncc_xr5_init,XR5MAX(XR5MAX(C,N),XR5MAX(F,8)),&C,&N,&F,&rank,&term,&last,&number,&seen,&choice,&old,&next,&entry,&bad,&stats);
 XR5_RUN(ncc_xr5_header,1,&C,&E,&N,&F,&G,&P,&s->counts,&s->producer,&bad);
 XR5_RUN(ncc_xr5_rank,C,&C,&E,&s->counts,&s->order,&rank,&bad);
 XR5_RUN(ncc_xr5_index,XR5MAX(C,N),&C,&N,&F,&s->counts,&s->rows,&s->blocks,&s->live,&f->reach,&rank,&term,&last,&number,&entry,&bad);
 XR5_RUN(ncc_xr5_edges,G,&G,&s->counts,&s->rows,&s->targets,&s->blocks,&s->edges,&term,&seen,&bad);
 XR5_RUN(ncc_xr5_propose,N,&N,&s->counts,&s->rows,&s->args,&s->targets,&s->mem,&s->call,&s->blocks,&s->live,&rank,&term,&last,&number,&seen,&entry,&choice,&bad,&stats);
 XR5_RUN(ncc_xr5_reach,F*128,&N,&F,&s->counts,&s->rows,&s->targets,&s->blocks,&term,&number,&choice,&entry,&old,&next,&bad);
 XR5_RUN(ncc_xr5_validate,XR5MAX(C,N),&C,&N,&P,&s->counts,&s->rows,&s->args,&s->targets,&s->mem,&s->phi,&s->live,&rank,&term,&number,&choice,&old,&next,&bad,&stats);
 XR5_RUN(ncc_xr5_flags,M,&G,&P,&s->counts,&s->rows,&s->targets,&s->edges,&s->phi,&term,&choice,&next,&flags,&bad);
 int*x=flags,*y=scan0;for(E2I step=1;step<M;step*=2){XR5_RUN(ncc_xr5_scan,M,&M,&step,&x,&y);x=y;y=y==scan0?scan1:scan0;}
 XR5_RUN(ncc_xr5_clear_output,XR5MAX(G,P),&G,&P,&e2,&p2);
 XR5_RUN(ncc_xr5_pack,M,&G,&P,&s->edges,&s->phi,&flags,&x,&bad,&e2,&p2);
 XR5_RUN(ncc_xr5_commit_rows,XR5MAX(C,N),&C,&N,&s->counts,&s->rows,&s->args,&s->targets,&s->live,&f->active,&f->reach,&term,&choice,&old,&next,&bad,&stats);
 XR5_RUN(ncc_xr5_commit_meta,XR5MAX(XR5MAX(G,P),1),&G,&P,&s->counts,&s->edges,&s->phi,&e2,&p2,&x,&bad,&stats);
 /* Always report whether the gate abstained; no silent fallback. */
 XR5_RUN(ncc_xr5_report,1,&bad,&stats);
 XR5_RUN(ncc_r15_isel,C,&C,&s->counts,&s->rows,&s->args,&s->live,&s->producer,&isel_ids);
 XR5_RUN(ncc_r15_isel_report,1,&C,&isel_ids);
 if(n){int q=rt->sync(rt->user);if(!rc)rc=q;}
 while(n){int q=rt->release(rt->user,owned[--n]);if(!rc)rc=q;}
 return rc;
 #undef XR5MAX
 #undef XR5_ALLOC
 #undef XR5_RUN
}
#endif
