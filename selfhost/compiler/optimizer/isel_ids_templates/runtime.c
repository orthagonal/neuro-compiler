#include "runtime.h"
typedef E2I I;typedef unsigned U;
/* Native tensor orchestration only. No device-derived decision is read back. */
int e17bq_isel(const E2Runtime*t,const E2SSA*s,E2Result*r,const E17BQAssets*m,const I*guard){
 if(!t||!s||!r||!m||!m->templates||!m->cost||!t->alloc||!t->release||!t->launch||!t->sync)return 1;
 I C=s->C,O=r->O,P=s->P;if(s->B!=1||C<1||O<1||P<0||C>1000000)return 1;
 /* Bound fixed-capacity launch and memory. Decline unsupported capacity. */
 if(O>4096)return 0;
 void*own[14];int n=0,rc=0;
 #define AL(ty,p,N) ty*p=0;do{rc=t->alloc(t->user,(void**)&p,(size_t)(N)*sizeof(*p));if(rc||!p){if(!rc)rc=1;goto done;}own[n++]=p;}while(0)
 #define RUN(name,N,...) do{void*av[]={__VA_ARGS__};rc=t->launch(t->user,#name,(unsigned)(N),1,av);if(rc)goto done;}while(0)
 AL(I,defs,C);AL(I,num,C);AL(I,uses,C);AL(U,observed,O);AL(U,bad,1);AL(I,q,2*O*13);AL(float,score,2*O*24);AL(I,bind,2*O*24);AL(I,best,2*O);AL(U,prior,O);AL(U,internal,O);AL(I,chosen,O);AL(U,constants,O);
 I zero=0,one=1;U uz=0;
 #define COUNTS() do{RUN(ncc_e2_fill,C,&C,&O,&defs);RUN(ncc_e2_fill,C,&C,&zero,&num);RUN(ncc_e2_fill,C,&C,&zero,&uses);RUN(ncc_e2_fill_u,O,&O,&uz,&observed);RUN(ncc_e2_fill_u,1,&one,&uz,&bad);RUN(ncc_bq_mir_counts,O,&C,&O,&r->count,&s->producer,&r->mir_status,&r->headers,&r->operands,&defs,&num,&uses,&observed,&bad);RUN(ncc_bq_ssa_counts,C>P?C:P,&C,&P,&s->counts,&s->rows,&s->args,&s->mem,&s->call,&s->phi,&s->live,&s->producer,&uses);}while(0)
 COUNTS();
 RUN(ncc_bq_discover,2*O,&C,&O,&r->count,&s->counts,&s->rows,&s->args,&s->live,&s->producer,&r->mir_status,&r->headers,&r->operands,&defs,&num,&uses,&observed,&bad,&guard,&q);
 RUN(ncc_bq_score,2*O*24,&O,&C,&q,&m->templates,&m->cost,&score,&bind);RUN(ncc_bq_pick,2*O,&O,&score,&best);
 RUN(ncc_e2_fill_u,O,&O,&uz,&prior);RUN(ncc_e2_fill_u,O,&O,&uz,&internal);RUN(ncc_e2_fill_u,O,&O,&uz,&constants);U*nil=0;
 RUN(ncc_bq_mark,O,&O,&q,&best,&nil,&prior);RUN(ncc_bq_mark,O,&O,&q,&best,&prior,&internal);RUN(ncc_bq_choose,O,&O,&q,&best,&prior,&internal,&chosen,&constants);
 RUN(ncc_bq_commit,O,&O,&r->count,&q,&m->templates,&best,&bind,&chosen,&internal,&r->headers,&r->operands);
 COUNTS();RUN(ncc_bq_drop_constants,O,&C,&O,&r->count,&constants,&uses,&guard,&r->headers,&r->operands);
 done:{int e=t->sync(t->user);if(!rc)rc=e;while(n){e=t->release(t->user,own[--n]);if(!rc)rc=e;}}return rc;
}
