#include "runtime.h"
#ifdef NCC_R20_INLINE
#include "compiler/middleend/r20_live/recovery7_pack.h"
#endif
#include <stdint.h>
#include <limits.h>
typedef E2I I;
typedef unsigned U;
static int run(const E2Runtime*t,const char*name,I n,void**a){
    if(n<1||n>INT_MAX)return 1;
    return t->launch(t->user,name,(unsigned)n,1,a);
}
static int prefix(const E2Runtime*t,I N,const I*in,I*out,I*x,I*y){
    int rc=t->copy(t->user,x,in,(size_t)N*8),mode=0;
    for(I s=1;!rc&&s<N;s*=2){
        void*a[]={&N,&s,&mode,&x,&y};
        rc=run(t,"ncc_e2_scan",N,a);
        I*z=x;
        x=y;
        y=z;
    }
    if(!rc){
        void*a[]={&N,&x,&out};
        rc=run(t,"ncc_e2_exclusive",N+1,a);
    }
    return rc;
}
int dispatch_region_layouts(const E2Runtime*t,const E2SSA*s,const I*rep,const unsigned char*active,E2Result*r,const unsigned char*asset,I*stats){
    if(!t||!s||!r||!rep||!active||!asset||!stats||!t->alloc||!t->release||!t->launch||!t->sync||!t->copy)return 1;
    I C=s->C,O=r->O,K=s->K,P=s->P,V=3*C,zero=0,two=2,one=1;
    U uz=0;
    int rc=0,nalloc=0;
    void*own[40];
    if(s->B!=1||C<1||O<1||K<1||P<0||C>1000000||O>1000000||K>4096||P>1000000)return 1;
#define AL(ty,p,N) ty*p=0;do{rc=t->alloc(t->user,(void**)&p,(size_t)(N)*sizeof(*p));if(rc||!p){if(!rc)rc=1;goto done;}own[nalloc++]=p;}while(0)
#define RUN(name,N,...) do{void*_av[]={__VA_ARGS__};rc=run(t,#name,N,_av);if(rc)goto done;}while(0)
#define FILL(p,N) do{I _n=N;RUN(ncc_e2_fill,_n,&_n,&zero,&p);}while(0)
#define DENSE(R,N,M,in,W,D,out) do{I rr=R,nn=N,mm=M;const float*w=(const float*)(asset+(W)),*b=(const float*)(asset+(D));const float*v=(in);float*o=(out);void*av[]={&rr,&nn,&mm,&v,&w,&b,&o};rc=t->launch(t->user,"ncc_e8_dense",(unsigned)mm,(unsigned)rr,av);if(rc)goto done;}while(0)
#define GELU(R,N,in,out) do{I rr=R,nn=N;float*v=(in),*o=(out);void*av[]={&rr,&nn,&v,&o};rc=t->launch(t->user,"ncc_e8_gelu",(unsigned)nn,(unsigned)rr,av);if(rc)goto done;}while(0)
    FILL(stats,2);
#ifndef NCC_R20_INLINE
    if(C<640)goto done;
#endif
    AL(float,feat,8*512);
    AL(float,x,8*256);
    AL(float,y,8*256);
    AL(float,logits,8*2760);
    AL(I,pred,8*160);
    AL(I,cert,8);
    RUN(ncc_bv_hidden,8,&asset,&feat);
    DENSE(8,512,256,feat,BV_OUT_0_WEIGHT,BV_OUT_0_BIAS,x);
    {I rr=8,nn=256;
        const float*w=(const float*)(asset+BV_OUT_1_WEIGHT),*b=(const float*)(asset+BV_OUT_1_BIAS);
        void*av[]={&rr,&nn,&x,&w,&b,&y};
        rc=t->launch(t->user,"ncc_e8_norm",256,8,av);
        if(rc)goto done;
    }
    GELU(8,256,y,x);
    DENSE(8,256,256,x,BV_OUT_3_WEIGHT,BV_OUT_3_BIAS,y);
    GELU(8,256,y,x);
    DENSE(8,256,2760,x,BV_OUT_5_WEIGHT,BV_OUT_5_BIAS,logits);
    RUN(ncc_bv_predict,8,&logits,&pred,&asset,&cert);
    AL(I,tab,6*V);
    AL(I,inv,C);
    AL(I,perm,C);
    AL(U,bad,1);
    AL(I,cand,26*O);
    AL(I,broad,8);
    AL(I,matches,1);
    AL(I,map,21*O);
    AL(I,keep,O);
    AL(I,ps,O+1);
    AL(I,work,(C>O?C:O)>K?(C>O?C:O):K);
    AL(I,tmp,(C>O?C:O)>K?(C>O?C:O):K);
    AL(I,hh,O*16);
    AL(I,oo,O*14);
    AL(I,nh,O*16);
    AL(I,no,O*14);
    AL(I,rcnt,C);
    AL(I,bcnt,K);
    AL(I,ro,C+1);
    AL(I,bo,K+1);
    AL(I,nn,1);
    AL(I,dc,V);
    FILL(tab,6*V);
    FILL(inv,C);
    FILL(perm,C);
    FILL(broad,8);
    FILL(matches,1);
    FILL(rcnt,C);
    FILL(bcnt,K);
    FILL(dc,V);
    RUN(ncc_e2_fill_u,1,&one,&uz,&bad);
    I L=C;
    if(P>L)L=P;
    if(K>L)L=K;
    if(O>L)L=O;
RUN(ncc_bv_tables,L,&C,&O,&K,&P,&s->counts,&s->rows,
        &s->args,&s->live,&s->mem,&s->call,&rep,&active,&s->phi,
        &s->producer,&r->mir_status,&r->count,&r->headers,&r->operands,
        &r->row_offsets,&r->row_order,&r->block_offsets,&tab,&inv,&perm,&bad);
    RUN(ncc_bv_validate_map,C>O?C:O,&C,&O,&r->count,&r->headers,&r->row_offsets,&inv,&perm,&bad);
    RUN(ncc_bv_collect,O,&C,&O,&r->count,&s->counts,&r->headers,&r->operands,&s->args,&s->live,&tab,&asset,&cert,&bad,&cand,&broad,&matches);
#ifdef NCC_R20_INLINE
    rc=r20_region_choose(t,C,O,r->count,tab,cand,bad,map,keep,stats);
    if(rc)goto done;
#else
    RUN(ncc_bv_choose,O,&C,&O,&r->count,&tab,&cand,&broad,&matches,&bad,&map,&keep,&stats);
#endif
    rc=t->copy(t->user,hh,r->headers,(size_t)O*16*8);
    if(!rc)rc=t->copy(t->user,oo,r->operands,(size_t)O*14*8);
    if(rc)goto done;
    RUN(ncc_bv_emit,O,&O,&r->count,&asset,&cand,&map,&r->headers,&r->operands,&hh,&oo,&keep);
    rc=prefix(t,O,keep,ps,work,tmp);
    if(rc)goto done;
    RUN(ncc_bv_compact,O,&O,&C,&K,&keep,&ps,&hh,&oo,&inv,&nh,&no,&rcnt,&bcnt,&nn,&dc,&bad);
    rc=prefix(t,C,rcnt,ro,work,tmp);
    if(!rc)rc=prefix(t,K,bcnt,bo,work,tmp);
    if(rc)goto done;
    RUN(ncc_bv_verify,L>V?L:V,&O,&C,&K,&P,&s->counts,&s->rows,&s->args,&s->live,&s->phi,&nn,&nh,&no,&inv,&ro,&bo,&dc,&bad);
    RUN(ncc_bv_commit,L+1,&O,&C,&K,&nn,&nh,&no,&ro,&bo,&bad,&stats,&r->count,&r->headers,&r->operands,&r->row_offsets,&r->block_offsets);
    done:{int e=t->sync(t->user);
        if(!rc)rc=e;
        while(nalloc){
            e=t->release(t->user,own[--nalloc]);
            if(!rc)rc=e;
        }}
    return rc;
}
