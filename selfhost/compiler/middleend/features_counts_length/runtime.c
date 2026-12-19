#include "runtime.h"
#include <stdint.h>
#include <string.h>
#include <limits.h>
typedef E2I I;typedef unsigned U;typedef unsigned char B;
static void*alloc(const E2Runtime*t,ScheduleDecisionResult*r,size_t n,size_t w){void*p=0;E2Result*s=&r->storage;if(s->error)return 0;if(n>SIZE_MAX/w||n*w>SIZE_MAX-s->allocated||s->allocation_count>=128){s->error=1;return 0;}int e=t->alloc(t->user,&p,n*w);if(e||!p){s->error=e?e:1;return 0;}s->allocated+=n*w;s->allocations[s->allocation_count++]=p;return p;}
#define A(T,n) ((T*)alloc(t,r,(size_t)(n),sizeof(T)))
#define RUN(name,n,...) do {void*args[]={__VA_ARGS__};if(!r->storage.error)r->storage.error=t->launch(t->user,#name,(unsigned)(n),(unsigned)b,args);r->storage.launches++;}while(0)
int release_schedule_decisions(const E2Runtime*t,ScheduleDecisionResult*r){return e2_release(t,&r->storage);}
static int net(const PackedDecisionNetwork*n){return n->w0&&n->b0&&n->w1&&n->b1;}
int score_schedule_decisions(const E2Runtime*t,I b,I N,I L,const I*count,const I*length,const B*raw,const float*extra,const ScheduleDecisionAssets*a,const I*cert,ScheduleDecisionResult*r){
 if(!t||!t->alloc||!t->release||!t->sync||!t->launch||!r||!a||!a->count||!a->length||!a->shape||!net(&a->locator)||!net(&a->selector)||!count||!length||!raw||!extra||b<1||b>65535||N<1||N>16||L<1||L>4096||b*N*L>64000000)return 1;
 memset(r,0,sizeof(*r));r->B=b;r->C=18;r->K=4;I C=18,K=4;
 B*s1=A(B,b*N*L),*s2=A(B,b*N*L),*s3=A(B,b*N*L);I*l1=A(I,b*N),*l2=A(I,b*N),*l3=A(I,b*N);U*shape_bad=A(U,b),*bad=r->status=A(U,b);unsigned long long*bins=A(unsigned long long,b*184);
 float*x=r->features=A(float,b*192),*loc=r->locator=A(float,b),*sel=r->selector=A(float,b*C),*h=A(float,b*96),*q=A(float,b*96),*masked=A(float,b*C);I*compat=r->compatible=A(I,b*C),*rawids=r->raw_ids=A(I,b*K),*ids=r->masked_ids=A(I,b*K),*joint=r->certified_ids=A(I,b*K);const I*bc=a->count,*bl=a->length;const B*bank=a->shape;
 RUN(ncc_ay_shape_virtual,1,&N,&L,&count,&length,&raw,&s1,&l1,&shape_bad);
 RUN(ncc_ay_shape_physical,1,&N,&L,&count,&l1,&s1,&s2,&l2,&shape_bad);
 RUN(ncc_ay_shape_numbers,N,&N,&L,&count,&l2,&s2,&s3,&l3,&shape_bad);
 RUN(ncc_ay_feature_init,184,&N,&count,&shape_bad,&bins,&bad);
 RUN(ncc_ay_feature_hash,N,&N,&L,&count,&l3,&s3,&bins,&bad);
 RUN(ncc_ay_feature_finish,192,&bins,&extra,&bad,&x);
 RUN(ncc_ay_schedule_match,C,&N,&L,&count,&l3,&s3,&bad,&bc,&bl,&bank,&compat);
 int e=r->storage.error;if(!e)e=e13_mlp(t,b,64,1,x,a->locator.w0,a->locator.b0,a->locator.w1,a->locator.b1,h,q,loc);
 if(!e)e=e13_mlp(t,b,96,C,x,a->selector.w0,a->selector.b0,a->selector.w1,a->selector.b1,h,q,sel);
 if(!e)e=e13_retrieve(t,b,C,K,sel,compat,masked,rawids,ids);
 r->storage.error=e;RUN(ncc_ay_joint,K,&C,&K,&loc,&ids,&compat,&cert,&bad,&joint);
 if(r->storage.error){e=r->storage.error;release_schedule_decisions(t,r);return e;}return 0;
}
