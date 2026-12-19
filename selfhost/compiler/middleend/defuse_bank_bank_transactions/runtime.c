#include "runtime.h"
#include <stdint.h>
#include <string.h>
typedef E2I I;typedef unsigned U;typedef unsigned char B;
static int net(const PackedDecisionNetwork*n){return n->w0&&n->b0&&n->w1&&n->b1;}
static void*alloc(const E2Runtime*t,E2Result*r,size_t n,size_t w){void*p=0;if(r->error)return 0;if(!n||n>SIZE_MAX/w||n*w>SIZE_MAX-r->allocated||r->allocation_count>=128){r->error=1;return 0;}int e=t->alloc(t->user,&p,n*w);if(e||!p){r->error=e?e:1;return 0;}r->allocated+=n*w;r->allocations[r->allocation_count++]=p;return p;}
#define A(T,n) ((T*)alloc(t,s,(size_t)(n),sizeof(T)))
#define RUN(name,g,grid,...) do{void*args[]={__VA_ARGS__};if(!s->error){s->error=t->launch(t->user,#name,(unsigned)(g),(unsigned)(grid),args);s->launches++;}}while(0)
int release_def_use_result(const E2Runtime*t,DefUseRewriteResult*r){return e2_release(t,&r->neural.storage);}
int propose_def_use_rewrites(const E2Runtime*t,const DefUseRewriteInput*i,const DefUseRewriteAssets*a,DefUseRewriteResult*r){
 if(!t||!t->alloc||!t->release||!t->launch||!t->sync||!i||!a||!r||!a->bank||!net(&a->locator)||!net(&a->selector)||!i->count||!i->length||!i->metadata||!i->dst||!i->definitions||!i->pairs||!i->raw)return 1;
 I b=i->B,V=i->V,Q=i->Q,N=i->N,L=i->L,C=6,K=4;if(b<1||b>65535||V<1||V>1000000||Q<1||Q>4096||N<1||N>5||L<1||L>4096||b*N*L>64000000||b*Q>4000000||b*V>4000000)return 1;
 memset(r,0,sizeof *r);ScheduleDecisionResult*y=&r->neural;E2Result*s=&y->storage;y->B=b;y->C=C;y->K=K;
 B*norm=A(B,b*N*L);I*length=A(I,b*N);U*prior=A(U,b),*bad=y->status=A(U,b);unsigned long long*bins=A(unsigned long long,b*184);
 I*pair=r->pair_ids=A(I,b*Q),*opts=r->options=A(I,b),*compat=y->compatible=A(I,b*C),*cert=A(I,b*C),*binding=r->bindings=A(I,b*C),*rawids=y->raw_ids=A(I,b*K),*ids=y->masked_ids=A(I,b*K),*joint=y->certified_ids=A(I,b*K),*src=r->selected_sources=A(I,b*K);
 float*extra=A(float,b*8),*x=y->features=A(float,b*192),*loc=y->locator=A(float,b),*sel=y->selector=A(float,b*C),*h=A(float,b*96),*q=A(float,b*96),*masked=A(float,b*C);
 const I*count=i->count,*lens=i->length,*dst=i->dst,*pairs=i->pairs,*proof=i->proof,*meta=i->metadata;const B*raw=i->raw;
 RUN(ncc_bc_clear,b,1,&b,&prior);
 RUN(ncc_bc_normalize,N,b,&N,&L,&count,&lens,&raw,&norm,&length,&prior);
 if(!s->error)s->error=e13_defuse_match(t,b,V,Q,5,i->definitions,i->pairs,a->bank,pair);
 RUN(ncc_bc_options,C,b,&Q,&dst,&pairs,&pair,&proof,&compat,&cert,&binding,&opts,&prior);
 RUN(ncc_bc_extra,8,b,&meta,&opts,&extra,&prior);
 RUN(ncc_ay_feature_init,184,b,&N,&count,&prior,&bins,&bad);
 RUN(ncc_ay_feature_hash,N,b,&N,&L,&count,&length,&norm,&bins,&bad);
 RUN(ncc_ay_feature_finish,192,b,&bins,&extra,&bad,&x);
 if(!s->error)s->error=e13_mlp(t,b,64,1,x,a->locator.w0,a->locator.b0,a->locator.w1,a->locator.b1,h,q,loc);
 if(!s->error)s->error=e13_mlp(t,b,96,C,x,a->selector.w0,a->selector.b0,a->selector.w1,a->selector.b1,h,q,sel);
 if(!s->error)s->error=e13_retrieve(t,b,C,K,sel,compat,masked,rawids,ids);
 RUN(ncc_ay_joint,K,b,&C,&K,&loc,&ids,&compat,&cert,&bad,&joint);
 RUN(ncc_bc_bind,K,b,&joint,&binding,&src);
 if(s->error){int e=s->error;release_def_use_result(t,r);return e;}return 0;
}
