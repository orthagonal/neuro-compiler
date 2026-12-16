#include "runtime.h"
typedef E2I I;typedef unsigned U;
int e17br_address(const E2Runtime*t,const E2SSA*s,E2Result*r,const float*w,const I*guard){if(!t||!s||!r||!w||!t->alloc||!t->release||!t->launch||!t->sync)return 1;I C=s->C,O=r->O,P=s->P;if(s->B!=1||C<1||O<1||P<0||C>1000000)return 1;if(O>4096)return 0;void*own[12];int n=0,rc=0;
#define AL(ty,p,N) ty*p=0;do{rc=t->alloc(t->user,(void**)&p,(size_t)(N)*sizeof(*p));if(rc||!p){if(!rc)rc=1;goto done;}own[n++]=p;}while(0)
#define RUN(name,N,...) do{void*av[]={__VA_ARGS__};rc=t->launch(t->user,#name,(unsigned)(N),1,av);if(rc)goto done;}while(0)
AL(I,defs,C);AL(I,num,C);AL(I,uses,C);AL(I,refs,C);AL(I,prot,C);AL(U,obs,O);AL(U,bad,1);AL(I,q,11*O);AL(I,choice,5*O);AL(U,drop,O);AL(I,total,1);I zero=0,one=1;U uz=0;
RUN(ncc_e2_fill,C,&C,&O,&defs);RUN(ncc_e2_fill,C,&C,&zero,&num);RUN(ncc_e2_fill,C,&C,&zero,&uses);RUN(ncc_e2_fill,C,&C,&zero,&refs);RUN(ncc_e2_fill,C,&C,&zero,&prot);RUN(ncc_e2_fill,1,&one,&zero,&total);RUN(ncc_e2_fill_u,O,&O,&uz,&obs);RUN(ncc_e2_fill_u,1,&one,&uz,&bad);RUN(ncc_e2_fill_u,O,&O,&uz,&drop);
RUN(ncc_bq_mir_counts,O,&C,&O,&r->count,&s->producer,&r->mir_status,&r->headers,&r->operands,&defs,&num,&uses,&obs,&bad);RUN(ncc_br_refs,C>P?C:P,&C,&P,&s->counts,&s->args,&s->mem,&s->call,&s->phi,&s->live,&s->producer,&refs,&prot);RUN(ncc_br_collect,O,&C,&O,&r->count,&s->counts,&s->rows,&s->args,&s->live,&s->producer,&r->mir_status,&r->headers,&r->operands,&defs,&num,&uses,&refs,&prot,&guard,&q,&total);RUN(ncc_br_select,O,&O,&q,&total,&w,&choice,&drop);RUN(ncc_br_commit,O,&O,&r->count,&q,&choice,&drop,&r->headers,&r->operands);
done:{int e=t->sync(t->user);if(!rc)rc=e;while(n){e=t->release(t->user,own[--n]);if(!rc)rc=e;}}return rc;}
