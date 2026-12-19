#include "runtime.h"
#include <stdint.h>
#include <string.h>
typedef E2I I;typedef unsigned char B;
int schedule_live_instructions(const E2Runtime*t,const E2SSA*s,E2Result*r,const LiveSchedulingAssets*cfg){
 if(!t||!t->alloc||!t->release||!t->launch||!t->sync||!s||!r||!r->count||!cfg||!cfg->perm||!cfg->stats||s->B<1||s->O<1||s->B>65535||s->O>1000000)return 1;
 I C=s->C,O=s->O,V=r->V,span=O,*stats=cfg->stats;
 if(s->B==1&&t->read_capacity){I count=0;int e=t->read_capacity(t->user,&count,r->count);if(e)return e;if(count<0||count>O)return 1;span=count?count:1;}
 if(span>65535/s->B)return 1;I S=s->B*span;void*owned[12];int n=0,rc=0;ScheduleDecisionResult y={0};
 #define A(T,name,size) T*name=0;do{void*p=0;if((rc=t->alloc(t->user,&p,(size_t)(size)*sizeof(T)))||!p){if(!rc)rc=1;goto done;}owned[n++]=p;name=p;}while(0)
 #define RUN(name,lanes,batch,...) do{void*args[]={__VA_ARGS__};if((rc=t->launch(t->user,#name,(unsigned)(lanes),(unsigned)(batch),args)))goto done;}while(0)
 A(I,cnt,S);A(I,len,S*4);A(B,raw,S*4*192);A(float,extra,S*8);A(I,cert,S*18);A(I,owners,S*4);A(I,proposal,S);A(I,pick,S);A(I,scan,S);A(I,tmp,S);A(I,r16flags,S);A(I,r16stats,4);
 RUN(ncc_bb_clear,4,1,&stats);RUN(ncc_bb_clear,4,1,&r16stats);
 for(I N=2;N<=4;N+=2){
 RUN(ncc_bb_prepare,1,S,&C,&O,&V,&N,&r->count,&s->producer,&r->mir_status,&r->headers,&r->operands,&r->row_order,&r->row_offsets,&cfg->perm,&cnt,&len,&raw,&extra,&cert,&owners,&stats);
 rc=score_schedule_decisions(t,S,N,192,cnt,len,raw,extra,&cfg->bank,cert,&y);if(rc)goto done;
 RUN(ncc_bb_propose,span,s->B,&span,&N,&cnt,&y.compatible,&y.certified_ids,&y.status,&proposal,&stats);
 if(s->B==1)RUN(ncc_r16_mir_select,S,1,&S,&N,&cnt,&y.compatible,&cert,&y.status,&proposal,&r16flags,&r16stats);
 RUN(ncc_bb_pick_init,span,s->B,&span,&N,&proposal,&scan);
 for(I step=1;step<span;step*=2){RUN(ncc_bb_pick_compose,span,s->B,&span,&N,&step,&scan,&tmp);I*x=scan;scan=tmp;tmp=x;}
 RUN(ncc_bb_pick,span,s->B,&span,&N,&proposal,&scan,&pick);
 if(s->B==1)RUN(ncc_r16_mir_commits,S,1,&S,&r16flags,&pick,&r16stats);
 RUN(ncc_bb_apply,span,s->B,&C,&span,&N,&pick,&owners,&cfg->perm,&r->headers,&r->operands,&r->row_order,&r->row_offsets,&stats);
 if((rc=t->sync(t->user)))goto done;if((rc=release_schedule_decisions(t,&y)))goto done;
 }
 if(s->B==1)RUN(ncc_r16_mir_report,1,1,&r16stats);
 done:{int x=t->sync(t->user);if(!rc)rc=x;if(y.storage.allocation_count){x=release_schedule_decisions(t,&y);if(!rc)rc=x;}while(n){x=t->release(t->user,owned[--n]);if(!rc)rc=x;}}return rc;
}
