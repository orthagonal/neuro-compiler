#include "runtime.h"
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
typedef E2I I;
typedef unsigned U;
typedef unsigned char B;
static void *reserve(const E2Runtime*rt,E2Result*r,size_t n,size_t s){
    void*p=0;
    if(r->error)return 0;
    if(!n)n=1;
    if(n>SIZE_MAX/s||r->allocation_count>=128||n*s>SIZE_MAX-r->allocated){
        r->error=1;
        return 0;
    }
    int rc=rt->alloc(rt->user,&p,n*s);
    if(rc||!p){
        r->error=rc?rc:1;
        return 0;
    }
    r->allocated+=n*s;
    r->allocations[r->allocation_count++]=p;
    return p;
}
#define PTR(T,n) ((T*)reserve(rt,r,(size_t)(n),sizeof(T)))
static void launch(const E2Runtime*rt,E2Result*r,const char*name,I n,I b,void**a){
    if(r->error||!n)return;
    if(n<0||n>INT_MAX||b<1||b>65535){
        r->error=1;
        return;
    }
    r->error=rt->launch(rt->user,name,(unsigned)n,(unsigned)b,a);
    r->launches++;
}
#define RUN(name,n,b,...) do{void*aa[]={__VA_ARGS__};launch(rt,r,#name,n,b,aa);}while(0)
static void copy(const E2Runtime*rt,E2Result*r,void*d,const void*s,size_t n){
    if(!r->error&&n)r->error=rt->copy(rt->user,d,s,n);
}
static void fill(const E2Runtime*rt,E2Result*r,I batch,I N,I val,I*out){
    RUN(ncc_e2_fill,N,batch,&N,&val,&out);
}
static void fillu(const E2Runtime*rt,E2Result*r,I batch,I N,U val,U*out){
    RUN(ncc_e2_fill_u,N,batch,&N,&val,&out);
}
int release_ssa_rewrite(const E2Runtime*rt,SSARewriteResult*out){
    if(!rt||!out)return 1;
    int err=rt->sync(rt->user);
    E2Result*r=&out->storage;
    while(r->allocation_count){
        int rc=rt->release(rt->user,r->allocations[--r->allocation_count]);
        if(!err)err=rc;
    }
    memset(out,0,sizeof*out);
    return err;
}
int rewrite_ssa_branch_conditions(const E2Runtime*rt,const E2SSA*s,const float*w,const I*program,int lookup,SSARewriteResult*out){
    if(!rt||!out||!s||!program||(!lookup&&!w)||!s->rows||!s->args||!s->live||!s->mem||!s->call||!s->counts||!s->producer)return 1;
    I batch=s->B,C=s->C,E=s->E,P=s->P,K=C<4096?C:4096;
    if(batch<1||batch>65535||C<1||C>1000000||E<0||P<0||E>1000000||P>1000000||batch*C>2000000||(E&&!s->order)||(P&&!s->phi))return 1;
    memset(out,0,sizeof*out);
    out->ssa=*s;
    E2Result*r=&out->storage;
    const I*counts=s->counts,*rows=s->rows,*mem=s->mem,*call=s->call,*order=s->order,*phi=s->phi;
    const U*status=s->producer;
    I*args=PTR(I,batch*C*32);
    B*live=PTR(B,batch*C);
    out->ssa.args=args;
    out->ssa.live=live;
I*rank=PTR(I,batch*C),*protect=PTR(I,batch*C),*uses=PTR(I,
        batch*C),*producer=PTR(I,batch*C),*value=PTR(I,batch*C),*dest=PTR(I,
        batch*C),*flags=PTR(I,batch*C),*prefix=PTR(I,batch*C),*stats=out->stats=PTR(I,batch*2);
    U*marked=PTR(U,batch*C);
    B*pure=PTR(B,batch*C),*candidate=PTR(B,batch*C),*legal=PTR(B,batch*C),*take=PTR(B,batch*C),*dead=PTR(B,batch*C);
    float*x=PTR(float,batch*C*24),*h=PTR(float,batch*K*32),*g=PTR(float,batch*K*16),*score=PTR(float,batch*K);
    copy(rt,r,args,s->args,(size_t)batch*C*32*8);
    copy(rt,r,live,s->live,(size_t)batch*C);
    fill(rt,r,batch,C,E,rank);
    fill(rt,r,batch,C,0,protect);
    fill(rt,r,batch,2,0,stats);
    fillu(rt,r,batch,C,0,marked);
    I L=C>E?C:E;
    if(P>L)L=P;
    RUN(ncc_e6_ssa_context,L,batch,&C,&E,&P,&counts,&order,&phi,&mem,&live,&rank,&protect);
    I lookup64=lookup!=0,stride=32,field=0;
    const I*del=program+4;
    for(int round=0;round<4;round++){
        RUN(ncc_e6_ssa_pure,C,batch,&C,&counts,&rows,&args,&mem,&call,&live,&pure);
RUN(ncc_e6_ssa_collect,C,batch,&C,&E,&counts,&rows,
            &args,&mem,&call,&live,&status,&rank,&pure,&candidate,&legal,
            &x,&producer,&value,&dest);
        if(!lookup){
            RUN(ncc_e6_flags,C,batch,&C,&candidate,&flags);
            I *a=flags,*b=prefix;
            int mode=0;
            for(I step=1;step<C;step*=2){
                RUN(ncc_e2_scan,C,batch,&C,&step,&mode,&a,&b);
                I*t=a;
                a=b;
                b=t;
            }
            if(a!=prefix)copy(rt,r,prefix,a,(size_t)batch*C*8);
            RUN(ncc_e6_layer1,C*32,batch,&C,&K,&candidate,&prefix,&x,&w,&h);
            RUN(ncc_e6_layer2,K*16,batch,&C,&K,&prefix,&h,&w,&g);
            RUN(ncc_e6_layer3,K,batch,&C,&K,&prefix,&g,&w,&score);
        }
        RUN(ncc_e6_choose,C,batch,&C,&K,&lookup64,&candidate,&legal,&prefix,&score,&take);
        RUN(ncc_e6_edit_i64,C,batch,&C,&C,&stride,&field,&program,&dest,&producer,&value,&take,&args,&args);
        RUN(ncc_e6_ssa_mark,C,batch,&C,&take,&producer,&marked,&stats);
        fill(rt,r,batch,C,0,uses);
        RUN(ncc_e6_ssa_uses,C*32,batch,&C,&counts,&args,&live,&uses);
        RUN(ncc_e6_ssa_dead,C,batch,&C,&marked,&pure,&uses,&protect,&dead,&stats);
        RUN(ncc_e6_edit_u8,C,batch,&C,&C,&del,&dest,&producer,&value,&dead,&live,&live);
    }
    if(r->error){
        int rc=r->error;
        release_ssa_rewrite(rt,out);
        return rc;
    }
    return 0;
}
static void scan(const E2Runtime*rt,E2Result*r,I batch,I N,I*input,I*out,I*tmp){
    I*a=input,*b=tmp;
    int mode=0;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,batch,&N,&step,&mode,&a,&b);
        I*t=a;
        a=b;
        b=t;
    }
    if(a!=out)copy(rt,r,out,a,(size_t)batch*N*8);
}
int release_mir_rewrite(const E2Runtime*rt,E2Result*r){
    int err=rt->sync(rt->user);
    while(r->allocation_count){
        int rc=rt->release(rt->user,r->allocations[--r->allocation_count]);
        if(!err)err=rc;
    }
    memset(r,0,sizeof*r);
    return err;
}
int rewrite_mir_compare_branches(const E2Runtime*rt,const E2SSA*s,MIRRewriteView*m,const float*w,const I*program,const I*drop,int lookup,E2Result*r,I**stats_out){
    if(!rt||!s||!m||!r||!stats_out||!program||!drop||(!lookup&&!w)||s->B!=m->B||!s->rows||!s->args||!s->live||!s->counts||!s->mem||!s->call||!s->producer||!m->headers||!m->operands||!m->count||!m->status||!m->block_offsets||!m->row_offset)return 1;
    I batch=s->B,C=s->C,O=m->O,P=s->P,K=O<4096?O:4096,E=s->E;
    if(batch<1||batch>65535||C<1||C>1000000||O<1||O>2000000||P<0||P>1000000||E<0||E>1000000||batch*C>2000000||batch*O>2000000||(P&&!s->phi)||m->blocks<1||m->row_offsets<1)return 1;
    memset(r,0,sizeof*r);
    I *stats=PTR(I,batch);
    *stats_out=stats;
    fill(rt,r,batch,1,0,stats);
    if(O<7)return r->error;
    const I *counts=s->counts,*rows=s->rows,*args=s->args,*mem=s->mem,*call=s->call,*phi=s->phi,*order=s->order;
    const B*live=s->live;
    const U*producer=s->producer,*status=m->status;
    I *count=m->count,*hh=m->headers,*ops=m->operands,*bo=m->block_offsets,*ro=m->row_offset,NB=m->blocks,NR=m->row_offsets;
I *protect=PTR(I,batch*C),*uses=PTR(I,batch*C),*rank=PTR(I,
        batch*C),*flags=PTR(I,batch*O),*prefix=PTR(I,batch*O),*scratch=PTR(I,
        batch*O),*oh=PTR(I,batch*O*16),*oo=PTR(I,batch*O*14);
    B *candidate=PTR(B,batch*O),*legal=PTR(B,batch*O),*take=PTR(B,batch*O);
    float*x=PTR(float,batch*O*24),*h=PTR(float,batch*K*32),*g=PTR(float,batch*K*16),*score=PTR(float,batch*K);
    fill(rt,r,batch,C,0,protect);
    fill(rt,r,batch,C,0,uses);
    fill(rt,r,batch,C,E,rank);
    I L=C>P?C:P;
    RUN(ncc_e6_ssa_context,L,batch,&C,&E,&P,&counts,&order,&phi,&mem,&live,&rank,&protect);
    RUN(ncc_e6_ssa_uses,C*32,batch,&C,&counts,&args,&live,&uses);
RUN(ncc_e6_mir_collect,O,batch,&C,&O,&counts,&rows,&args,
        &live,&mem,&call,&producer,&count,&status,&hh,&ops,&uses,
        &protect,&candidate,&legal,&x);
    if(!lookup){
        RUN(ncc_e6_flags,O,batch,&O,&candidate,&flags);
        scan(rt,r,batch,O,flags,prefix,scratch);
        RUN(ncc_e6_layer1,O*32,batch,&O,&K,&candidate,&prefix,&x,&w,&h);
        RUN(ncc_e6_layer2,K*16,batch,&O,&K,&prefix,&h,&w,&g);
        RUN(ncc_e6_layer3,K,batch,&O,&K,&prefix,&g,&w,&score);
    }
    I lookup64=lookup!=0;
    RUN(ncc_e6_choose,O,batch,&O,&K,&lookup64,&candidate,&legal,&prefix,&score,&take);
    if(!r->error&&getenv("NCC_E6_DIAGNOSTICS")&&rt->read_bytes){
        B*hc=(B*)malloc((size_t)O),*hl=(B*)malloc((size_t)O),*ht=(B*)malloc((size_t)O);
        if(hc&&hl&&ht&&!rt->read_bytes(rt->user,hc,candidate,(size_t)O)&&!rt->read_bytes(rt->user,hl,legal,(size_t)O)&&!rt->read_bytes(rt->user,ht,take,(size_t)O)){
            I nc=0,nl=0,nt=0;
            fprintf(stderr,"E6 masks");
            for(I q=0;q<O;q++){
                nc+=hc[q]!=0;
                nl+=hl[q]!=0;
                nt+=ht[q]!=0;
                if(ht[q])fprintf(stderr," %lld",(long long)q);
            }
            fprintf(stderr," candidate=%lld legal=%lld take=%lld\\n",(long long)nc,(long long)nl,(long long)nt);
        }
        free(hc);
        free(hl);
        free(ht);
    }
    copy(rt,r,oh,hh,(size_t)batch*O*16*8);
    copy(rt,r,oo,ops,(size_t)batch*O*14*8);
    I R=18;
    RUN(ncc_e6_mir_edits,O*R,batch,&O,&R,&program,&take,&oh,&oo,&hh,&ops);
    R=4;
    RUN(ncc_e6_mir_keep,O,batch,&O,&R,&drop,&count,&take,&flags);
    scan(rt,r,batch,O,flags,prefix,scratch);/* scan may overwrite flags on even pass count; regenerate keep. */RUN(ncc_e6_mir_keep,O,batch,&O,&R,&drop,&count,&take,&flags);
    RUN(ncc_e6_mir_compact,O,batch,&O,&flags,&prefix,&hh,&ops,&oh,&oo);
    copy(rt,r,hh,oh,(size_t)batch*O*16*8);
    copy(rt,r,ops,oo,(size_t)batch*O*14*8);
    RUN(ncc_e6_mir_offsets,NB,batch,&O,&NB,&prefix,&count,&bo);
    RUN(ncc_e6_mir_offsets,NR,batch,&O,&NR,&prefix,&count,&ro);
    RUN(ncc_e6_mir_count,O,batch,&O,&prefix,&count,&take,&stats);
    if(r->error){
        int rc=r->error;
        release_mir_rewrite(rt,r);
        return rc;
    }
    return 0;
}
