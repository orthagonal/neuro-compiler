#include "runtime.h"
typedef E2I I;typedef unsigned U;typedef unsigned char B;
static int net(const PackedDecisionNetwork*n){return n->w0&&n->b0&&n->w1&&n->b1;}
int rewrite_live_def_use_guarded_mode(const E2Runtime*t,const E2SSA*s,E2Result*r,const DefUseRewriteAssets*m,I*stats,int apply,const I*guard,int identity){
 if(!t||!t->alloc||!t->release||!t->launch||!t->sync||!s||!r||!m||!stats||!m->bank||!net(&m->locator)||!net(&m->selector)||!s->producer||!s->counts||!s->blocks||!r->headers||!r->operands||!r->count||!r->mir_status||!r->row_offsets||!r->block_offsets)return 1;
 I b=s->B,O=s->O,C=s->C,K=s->K,V=r->V,N=5,L=192,D=6,T=4;
 if(b<1||b>65535||O<1||O>1000000||C<1||C>1000000||K<1||K>1000000||V<1||V>1000000||b*V>4000000||b*C>4000000||b*K>4000000||(apply!=0&&apply!=1)||r->B!=b||r->O!=O||r->C!=C||r->K!=K)return 1;
 const I *counts=s->counts,*blocks=s->blocks,*bank=m->bank;const U*producer=s->producer;
 /* Single-unit storage is a contiguous prefix. Freeze the initial live
  * extent across both rounds; the second may reduce count by one. */
 if(b==1&&t->read_capacity){I count=0;int e=t->read_capacity(t->user,&count,r->count);if(e)return e;if(count<0||count>O)return 1;O=count?count:1;}
 if(O>65535/b)return 1;
 I S=b*O;int rc=0,n=0;void*owned[40];
 #define A(ty,name,size) ty*name=0;do{void*p=0;if((rc=t->alloc(t->user,&p,(size_t)(size)*sizeof(ty)))||!p){if(!rc)rc=1;goto done;}owned[n++]=p;name=p;}while(0)
 #define RUN(name,lanes,grid,...) do{void*args[]={__VA_ARGS__};if((rc=t->launch(t->user,#name,(unsigned)(lanes),(unsigned)(grid),args)))goto done;}while(0)
 A(I,def,b*V);A(I,chosen,b);A(I,cnt,S);A(I,len,S*N);A(B,raw,S*N*L);A(I,meta,S*4);A(I,opts,S);A(I,compat,S*D);A(I,cert,S*D);A(I,bind,S*D);A(B,norm,S*N*L);A(I,olen,S*N);A(U,prior,S);A(U,bad,S);A(unsigned long long,bins,S*184);A(float,extra,S*8);A(float,x,S*192);A(float,loc,S);A(float,sel,S*D);A(float,h,S*96);A(float,q,S*96);A(float,masked,S*D);A(I,rawids,S*T);A(I,ids,S*T);A(I,joint,S*T);A(I,source,S);A(I,oh,S*16);A(I,oa,S*14);
 /* Native allocation uses GPR homes {rbx,r12,r13,r14,r15} or a spill slot;
  * no virtual GPR can have an RSP home. The second feature view explicitly
  * projects 64-bit virtual copies into the original gr64_nosp class, not
  * a new bank ID or an inferred teacher class label. Rebuild definitions
  * between passes because the first pass may have compacted the MIR. */
 for(I nosp=0;nosp<2;nosp++){I reset=!nosp;
 RUN(ncc_bd_clear,b>4?b:4,1,&b,&reset,&chosen,&stats);
 RUN(ncc_bd_defs,V,b,&O,&V,&r->count,&producer,&r->mir_status,&r->headers,&def);
 RUN(ncc_bd_prepare,O,b,&O,&V,&K,&nosp,&r->count,&counts,&producer,&r->mir_status,&r->headers,&r->operands,&blocks,&r->block_offsets,&def,&bank,&cnt,&len,&raw,&meta,&opts,&compat,&cert,&bind,&stats);
 if(guard){I F=s->F;if(identity){if(b!=1){rc=1;goto done;}RUN(ncc_bn_defuse_guard,O,b,&O,&C,&r->count,&r->headers,&guard,&cert,&bind,&stats);}else RUN(ncc_bf_defuse_guard,O,b,&O,&F,&r->count,&r->headers,&guard,&cert,&bind,&stats);}
 RUN(ncc_bc_clear,S,1,&S,&prior);
 RUN(ncc_bc_normalize,N,S,&N,&L,&cnt,&len,&raw,&norm,&olen,&prior);
 RUN(ncc_bc_extra,8,S,&meta,&opts,&extra,&prior);
 RUN(ncc_ay_feature_init,184,S,&N,&cnt,&prior,&bins,&bad);
 RUN(ncc_ay_feature_hash,N,S,&N,&L,&cnt,&olen,&norm,&bins,&bad);
 RUN(ncc_ay_feature_finish,192,S,&bins,&extra,&bad,&x);
 if((rc=e13_mlp(t,S,64,1,x,m->locator.w0,m->locator.b0,m->locator.w1,m->locator.b1,h,q,loc)))goto done;
 if((rc=e13_mlp(t,S,96,D,x,m->selector.w0,m->selector.b0,m->selector.w1,m->selector.b1,h,q,sel)))goto done;
 if((rc=e13_retrieve(t,S,D,T,sel,compat,masked,rawids,ids)))goto done;
 RUN(ncc_ay_joint,T,S,&D,&T,&loc,&ids,&compat,&cert,&bad,&joint);
 RUN(ncc_bd_choose,O,b,&O,&joint,&bind,&cnt,&chosen,&source,&stats);
 if(apply){I W=O;if(C+1>W)W=C+1;if(K+1>W)W=K+1;
 RUN(ncc_bd_compact,O,b,&O,&chosen,&source,&r->count,&r->headers,&r->operands,&oh,&oa);
 RUN(ncc_bd_commit,W,b,&O,&C,&K,&chosen,&r->count,&oh,&oa,&r->headers,&r->operands,&r->row_offsets,&r->block_offsets);
 RUN(ncc_bd_finish,1,b,&chosen,&r->count,&stats);}
 }
 done:{int e=t->sync(t->user);if(!rc)rc=e;while(n){e=t->release(t->user,owned[--n]);if(!rc)rc=e;}}return rc;
}

int rewrite_live_def_use(const E2Runtime*t,const E2SSA*s,E2Result*r,const DefUseRewriteAssets*m,I*stats,int apply){return rewrite_live_def_use_guarded(t,s,r,m,stats,apply,0);}

int rewrite_live_def_use_guarded(const E2Runtime*t,const E2SSA*s,E2Result*r,const DefUseRewriteAssets*m,I*stats,int apply,const I*guard){return rewrite_live_def_use_guarded_mode(t,s,r,m,stats,apply,guard,0);}
