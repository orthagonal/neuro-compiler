#include "runtime.h"
#include <string.h>
#include <stdint.h>
typedef E2I I;
typedef unsigned U;
#define MAX(a,b) ((a)>(b)?(a):(b))
static void* take(const E2Runtime*t,E2Result*r,size_t n,size_t width){void*p=0;if(r->error)return 0;if(!n)n=1;if(n>SIZE_MAX/width||r->allocation_count>=128){r->error=1;return 0;}r->error=t->alloc(t->user,&p,n*width);if(!r->error&&!p)r->error=1;if(r->error)return 0;r->allocations[r->allocation_count++]=p;return p;}
#define AL(T,n) ((T*)take(t,&store,(size_t)(n),sizeof(T)))
#define RUN(n,g,...) do{if((g)>0){void*aa[]={__VA_ARGS__};rc=t->launch(t->user,#n,(unsigned)(g),1,aa);if(rc)goto done;}}while(0)
#define CP(d,s,n) do{if((n)>0){rc=t->copy(t->user,d,s,n);if(rc)goto done;}}while(0)
int rewrite_control_flow(const E2Runtime*t,E2FinalSSA*f,const ControlFlowRewriteAssets*a,I*history){
 if(!t||!t->alloc||!t->release||!t->copy||!t->launch||!t->sync||!f||!a||!a->bank||!history||a->rounds<1||a->rounds>64)return 1;
 E2SSA*s=&f->ssa;I K=s->K,C=s->C,E=s->E,F=s->F,G=s->G,P=s->P,N=K+1,R=C+1,Q=C*33;
 if(s->B!=1||K<1||K>4096||C<1||C>1000000||R*N>268435455||Q>268435455||F<1||F>K||E<0||E>C||G<0||G>65536||P<0||P>65536||!f->active||!f->reach)return 1;
 E2Result store;memset(&store,0,sizeof store);int rc=0;
 I*entry=AL(I,1),*offset=AL(I,N),*blocks=AL(I,N*2),*rows=AL(I,R*5),*vals=AL(I,C*2),*map=AL(I,C),*rev=AL(I,R),*refs=AL(I,Q*3),*active=AL(I,N),*succ=AL(I,N*2),*phi=AL(I,R*N),*ao=AL(I,N),*so=AL(I,N*2),*po=AL(I,R*N),*edit=AL(I,3),*edges2=AL(I,G*2),*phi2=AL(I,P*3);U*bad=AL(U,1);
 ControlFlowGraph graph={N,R,C,Q,0,blocks,rows,vals,refs,a->bank};ControlFlowState input={active,succ,phi},output={ao,so,po};ControlFlowScratch w;memset(&w,0,sizeof w);
 w.reach[0]=AL(I,N);w.reach[1]=AL(I,N);w.dom[0]=AL(I,N*N);w.dom[1]=AL(I,N*N);w.ids=AL(I,N);w.chosen=AL(I,1);w.accepted=AL(I,1);w.bad=AL(U,1);w.proposal.active=AL(I,N);w.proposal.succ=AL(I,N*2);w.proposal.phi=AL(I,R*N);
 float*features=0,*h0=0,*h1=0,*loc=0,*logits=0;I*top=0;
 if(a->neural){features=AL(float,N*128);h0=AL(float,N*96);h1=AL(float,N*96);loc=AL(float,N);logits=AL(float,N*4);top=AL(I,N);}
 if(store.error){rc=store.error;goto done;}
 const I*counts=s->counts,*sr=s->rows,*sb=s->blocks,*order=s->order,*args=s->args,*mem=s->mem,*ep=s->edges,*ph=s->phi;const U*prod=s->producer;I*targets=(I*)s->targets;unsigned char*live=(unsigned char*)s->live,*act=f->active,*reach=f->reach;
 for(I fn=0;fn<F;fn++)for(I round=0;round<a->rounds;round++){
  RUN(ncc_e15_init,1,&K,&C,&E,&F,&fn,&counts,&sb,&prod,&entry,&bad);
  RUN(ncc_e15_counts,N,&K,&C,&fn,&counts,&sb,&sr,&live,&entry,&bad,&active,&blocks);
  RUN(ncc_e15_offsets,N,&K,&blocks,&offset);
  RUN(ncc_e15_clear,MAX(MAX(R*N,Q),N),&K,&C,&rows,&vals,&map,&rev,&refs,&phi,&succ);
  RUN(ncc_e15_rows,N,&K,&C,&E,&counts,&sr,&order,&targets,&live,&entry,&offset,&active,&blocks,&rows,&vals,&map,&rev,&succ,&bad);
  RUN(ncc_e15_refs,Q,&C,&counts,&sr,&args,&mem,&map,&refs,&bad);
  RUN(ncc_e15_phi,P,&K,&C,&P,&counts,&sr,&ph,&map,&entry,&phi,&bad);
  RUN(ncc_e15_disable,1,&bad,&active);
  if(a->neural){rc=e14_features(t,&graph,&input,features);if(rc)goto done;rc=e14_infer(t,N,1,&a->locator,features,h0,h1,loc);if(rc)goto done;rc=e14_infer(t,N,4,&a->selector,features,h0,h1,logits);if(rc)goto done;I classes=4,one=1;void*aa[]={&N,&classes,&one,&logits,&top};rc=t->launch(t->user,"ncc_e8_top",4,(unsigned)N,aa);if(rc)goto done;}
  rc=e14_step(t,&graph,&input,&output,&w,-1,a->neural,loc,top);if(rc)goto done;
  RUN(ncc_e15_gate,1,&K,&G,&P,&C,&counts,&ep,&ph,&sr,&entry,&bad,&w.accepted,&succ,&edit);
  /* initialize tail from original storage; compact active records in separate arrays. */
  CP(edges2,ep,(size_t)G*16);CP(phi2,ph,(size_t)P*24);
  RUN(ncc_e15_edge_commit,G,&G,&counts,&ep,&edit,&edges2);
  RUN(ncc_e15_phi_commit,P,&C,&P,&counts,&ph,&sr,&edit,&phi2);
  I slot=fn*a->rounds+round;I*mutable_counts=(I*)counts;
  RUN(ncc_e15_commit,C,&C,&P,&sr,&mutable_counts,&ph,&edit,&targets,&live,&act,&reach,&history,&slot);
  CP((void*)ep,edges2,(size_t)G*16);CP((void*)ph,phi2,(size_t)P*24);
 }
 done:{int x=e2_release(t,&store);return rc?rc:x;}
}
