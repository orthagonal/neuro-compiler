#include "runtime.h"
#include <stdint.h>
typedef E2I I;
int e17bo_g2a(const E2Runtime*t,E2FinalSSA*f){
 if(!t||!f||!t->alloc||!t->release||!t->sync||!t->copy||!t->launch)return 1;
 E2SSA*s=&f->ssa;I C=s->C,K=s->K,G=s->G,P=s->P;
 if(!P||!G)return 0;
 if(s->B!=1||C<1||C>1000000||K<1||K>4096||G<1||G>1000000||P<1||P>1000000||!f->active||!f->reach||!s->phi||!s->edges||!s->counts||!s->producer||!s->rows||!s->args||!s->mem||!s->live)return 1;
 void*own[8];int n=0,rc=0;unsigned*bad=0;I *initial=0,*a=0,*b=0,*rep=0,*keep=0,*scratch=0,*out=0;
 #define AL(p,N) do{rc=t->alloc(t->user,(void**)&p,(size_t)(N)*sizeof(*p));if(rc||!p){if(!rc)rc=1;goto done;}own[n++]=p;}while(0)
 #define RUN(name,N,...) do{void*argv[]={__VA_ARGS__};rc=t->launch(t->user,#name,(unsigned)(N),1,argv);if(rc)goto done;}while(0)
 AL(bad,1);AL(initial,C);AL(a,C);AL(b,C);AL(rep,C);AL(keep,P);AL(scratch,P);AL(out,3*P);
 I one=1;unsigned zero=0;RUN(ncc_e2_fill_u,1,&one,&zero,&bad);
 RUN(ncc_bo_phi_validate,G>P?G:P,&C,&K,&G,&P,&s->counts,&s->edges,&s->phi,&s->producer,&bad);
 RUN(ncc_bo_phi_candidates,C,&C,&K,&s->counts,&s->rows,&s->edges,&s->phi,&s->live,&f->reach,&bad,&initial);
 rc=t->copy(t->user,a,initial,(size_t)C*8);if(rc)goto done;
 for(I step=1;step<=C;step*=2){RUN(ncc_bo_phi_jump,C,&C,&a,&b);I*q=a;a=b;b=q;}
 RUN(ncc_bo_phi_resolve,C,&C,&initial,&a,&rep);
 RUN(ncc_bo_phi_keep,P,&P,&s->counts,&s->phi,&rep,&bad,&keep);
 rc=t->copy(t->user,scratch,keep,(size_t)P*8);if(rc)goto done;
 /* Use separate prefix work arrays; original flags must remain immutable. */
 I *prefix=scratch,*next=out;int mode=0;
 for(I step=1;step<P;step*=2){RUN(ncc_e2_scan,P,&P,&step,&mode,&prefix,&next);I*q=prefix;prefix=next;next=q;}
 if(prefix==out){rc=t->copy(t->user,scratch,out,(size_t)P*8);if(rc)goto done;prefix=scratch;}
 RUN(ncc_bo_phi_compact,P,&P,&C,&s->counts,&s->phi,&rep,&keep,&prefix,&bad,&out);
 RUN(ncc_bo_phi_edit_rows,C,&C,&rep,&s->args,&s->mem,&s->live,&f->active,&f->rep);
 rc=t->copy(t->user,(void*)s->phi,out,(size_t)P*24);if(rc)goto done;
 RUN(ncc_bo_phi_count,1,&P,&prefix,&bad,&s->counts);
 done:{int x=t->sync(t->user);if(!rc)rc=x;while(n){x=t->release(t->user,own[--n]);if(!rc)rc=x;}}return rc;
}
int e17bo_r3(const E2Runtime*t,E2FinalSSA*f){
 if(!t||!f||!t->alloc||!t->release||!t->sync||!t->copy||!t->launch)return 1;
 E2SSA*s=&f->ssa;I C=s->C,P=s->P;if(!P||s->B!=1)return 0;
 void*own[8];int n=0,rc=0;unsigned*bad=0;unsigned char*candidate=0;I*lo=0,*hi=0,*rep=0,*keep=0,*scratch=0,*out=0;
 #define AL3(p,N) do{rc=t->alloc(t->user,(void**)&p,(size_t)(N)*sizeof(*p));if(rc||!p){if(!rc)rc=1;goto done3;}own[n++]=p;}while(0)
 #define RUN3(name,N,...) do{void*argv[]={__VA_ARGS__};rc=t->launch(t->user,#name,(unsigned)(N),1,argv);if(rc)goto done3;}while(0)
 AL3(bad,1);AL3(candidate,C);AL3(lo,C);AL3(hi,C);AL3(rep,C);AL3(keep,P);AL3(scratch,P);AL3(out,3*P);
 I one=1;unsigned zero=0;RUN3(ncc_e2_fill_u,1,&one,&zero,&bad);
 RUN3(ncc_bo_r3_init,C,&C,&s->counts,&s->rows,&s->live,&candidate,&lo,&hi);
 for(int k=0;k<32;k++)RUN3(ncc_bo_r3_prop,P,&P,&s->counts,&s->phi,&candidate,&lo,&hi);
 RUN3(ncc_bo_r3_check,1,&C,&P,&s->counts,&s->phi,&candidate,&lo,&hi,&bad);
 RUN3(ncc_bo_r3_rep,C,&C,&s->counts,&s->rows,&s->live,&candidate,&lo,&hi,&bad,&rep);
 RUN3(ncc_bo_phi_keep,P,&P,&s->counts,&s->phi,&rep,&bad,&keep);
 rc=t->copy(t->user,scratch,keep,(size_t)P*8);if(rc)goto done3;I*prefix=scratch,*next=out;int mode=0;
 for(I step=1;step<P;step*=2){RUN3(ncc_e2_scan,P,&P,&step,&mode,&prefix,&next);I*q=prefix;prefix=next;next=q;}
 if(prefix==out){rc=t->copy(t->user,scratch,out,(size_t)P*8);if(rc)goto done3;prefix=scratch;}
 RUN3(ncc_bo_phi_compact,P,&P,&C,&s->counts,&s->phi,&rep,&keep,&prefix,&bad,&out);
 RUN3(ncc_bo_phi_edit_rows,C,&C,&rep,&s->args,&s->mem,&s->live,&f->active,&f->rep);
 rc=t->copy(t->user,(void*)s->phi,out,(size_t)P*24);if(rc)goto done3;
 RUN3(ncc_bo_phi_count,1,&P,&prefix,&bad,&s->counts);
 done3:{int x=t->sync(t->user);if(!rc)rc=x;while(n){x=t->release(t->user,own[--n]);if(!rc)rc=x;}}return rc;
 #undef RUN3
 #undef AL3
}
int e17bo_g2b(const E2Runtime*t,const E2SSA*s,E2Result*r,int win){
 if(!s->P)return 0;if(s->B!=1)return 1;I C=s->C,V=r->V,O=r->O,F=r->F,P=s->P;
 void*own[5];int n=0,rc=0;I *choice=0,*priority=0,*winner=0,*total=0,*capacity_gate=0;
 AL(choice,V);AL(priority,V);AL(winner,F*32);AL(total,1);AL(capacity_gate,1);
 I one=1,zero=0,slots=F*32;RUN(ncc_e2_fill,slots,&slots,&zero,&winner);RUN(ncc_e2_fill,1,&one,&zero,&total);
 /* The native candidate arrays are V-wide, not Python topk(2048).
  * Keep actual candidate counting separate from the obsolete truncation gate.
  * All lanes still participate in the original global per-function/register vote. */
 RUN(ncc_e2_fill,1,&one,&zero,&capacity_gate);
 RUN(ncc_bo_affinity,V,&C,&V,&O,&F,&P,&win,&s->counts,&s->rows,&s->live,&s->phi,&r->owner,&r->bank,&r->begin,&r->end,&r->home,&s->producer,&r->mir_status,&r->ra_status,&choice,&priority,&total);
 RUN(ncc_bo_affinity_vote,V,&V,&F,&choice,&priority,&r->owner,&capacity_gate,&winner);
 RUN(ncc_bo_affinity_commit,V,&V,&F,&choice,&priority,&r->owner,&winner,&capacity_gate,&r->home);
 done:{int x=t->sync(t->user);if(!rc)rc=x;while(n){x=t->release(t->user,own[--n]);if(!rc)rc=x;}}return rc;
}
int e17bo_g2c(const E2Runtime*t,const E2SSA*s,E2Result*r,const float*net){
 if(!s->P||!s->G)return 0;if(s->B!=1||!net)return 1;
 I C=s->C,V=r->V,K=r->K,G=r->Gphys,P=r->P,R=r->R,F=r->F,H=r->H,blocks=K+G;
 void*own[6];int n=0,rc=0;I *dead=0,*pre=0,*alt=0,*broad=0,*h=0,*a=0;
 AL(dead,H);AL(pre,H);AL(alt,H);AL(broad,1);AL(h,H*16);AL(a,H*14);
 I one=1,zero=0;RUN(ncc_e2_fill,H,&H,&zero,&dead);RUN(ncc_e2_fill,1,&one,&zero,&broad);
 /* All G physical edge blocks have independent lanes and full H-wide
  * output/deletion arrays. The old Python topk(256) overflow gate is
  * unnecessary: no edge is truncated. Keep the per-edge W=8 certificate. */
 RUN(ncc_bo_copy_edges,G,&C,&V,&K,&G,&P,&R,&F,&H,&s->counts,&s->rows,&s->phi,&r->edge_routes,&r->home,&r->owner,&r->bank,&r->width,&r->record,&r->frame,&r->move_mask,&r->phys_blocks,&r->phys_functions,&r->phys_count,&r->phys_valid,&r->ra_status,&broad,&net,&r->phys_headers,&r->phys_operands,&dead);
 rc=t->copy(t->user,pre,dead,(size_t)H*8);if(rc)goto done;int mode=0;for(I step=1;step<H;step*=2){RUN(ncc_e2_scan,H,&H,&step,&mode,&pre,&alt);I*q=pre;pre=alt;alt=q;}
 /* Scratch starts as exact copy, retaining padding and invalid-lane bytes. */
 rc=t->copy(t->user,h,r->phys_headers,(size_t)H*128);if(rc)goto done;rc=t->copy(t->user,a,r->phys_operands,(size_t)H*112);if(rc)goto done;
 RUN(ncc_bo_copy_compact,H,&H,&r->phys_count,&dead,&pre,&r->phys_headers,&r->phys_operands,&h,&a);
 rc=t->copy(t->user,r->phys_headers,h,(size_t)H*128);if(rc)goto done;rc=t->copy(t->user,r->phys_operands,a,(size_t)H*112);if(rc)goto done;
 RUN(ncc_bo_copy_offsets,blocks+1,&H,&blocks,&pre,&r->phys_blocks,&r->phys_count);
 done:{int x=t->sync(t->user);if(!rc)rc=x;while(n){x=t->release(t->user,own[--n]);if(!rc)rc=x;}}return rc;
}
