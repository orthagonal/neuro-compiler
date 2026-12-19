#include "runtime.h"
typedef E2I I;typedef unsigned char B;
int fold_caller_frames(const E2Runtime*t,const NativeMIRView*n,const PhysicalMIRView*q){if(!t||!n||!q||!t->alloc||!t->release||!t->launch||!t->sync)return 1;I b=n->B,M=n->M,P=q->P,F=n->F,L=n->L,G=n->G,FR=F+1;if(b<1||b>65535||M<1||M>1000000||P<1||P>2000000||F<1||L<1||G<1||b*M>2000000)return 1;void*own[6];int cnt=0,rc=0;
#define AL(ty,p,N) ty*p=0;do{rc=t->alloc(t->user,(void**)&p,(size_t)(N)*sizeof(*p));if(rc||!p){if(!rc)rc=1;goto done;}own[cnt++]=p;}while(0)
#define RUN(name,N,...) do{void*aa[]={__VA_ARGS__};rc=t->launch(t->user,#name,(unsigned)(N),(unsigned)b,aa);if(rc)goto done;}while(0)
 AL(I,entry,b*M);AL(B,clean,b*M);AL(B,st,b*M);AL(B,ld,b*M);AL(B,rr,b*M);AL(B,take,b*M);I zero=0,mode=1;RUN(ncc_e2_fill,M,&M,&zero,&entry);RUN(ncc_e7_entries,L,&M,&L,&n->labels,&entry);RUN(ncc_e7_entries,G,&M,&G,&n->blockmap,&entry);RUN(ncc_e7_entries,FR,&M,&FR,&n->function_ranges,&entry);
 RUN(ncc_e7_metadata,M,&M,&P,&F,&mode,&n->headers,&n->operands,&n->count,&n->valid,&n->status,&n->function_ranges,&q->headers,&q->operands,&q->count,&q->valid,&q->status,&q->frame_bytes,&q->callee_saved_mask,&clean,&st,&ld,&rr);
 RUN(ncc_bs_fold_candidates,M,&M,&n->headers,&n->operands,&n->count,&n->valid,&n->status,&entry,&clean,&ld,&rr,&take);RUN(ncc_bs_fold_commit,M,&M,&take,&n->headers,&n->operands);
 done:{int e=t->sync(t->user);if(!rc)rc=e;while(cnt){e=t->release(t->user,own[--cnt]);if(!rc)rc=e;}}return rc;}
