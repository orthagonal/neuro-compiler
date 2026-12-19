#include "static.h"
#include <string.h>
#include <stdint.h>
typedef E2I I;
typedef unsigned U;
static void* reserve(const E2Runtime*rt,E2Result*r,size_t n,size_t s){
    void*p=0;
    if(r->error)return 0;
    if(!n||n>SIZE_MAX/s||r->allocation_count>=128){
        r->error=1;
        return 0;
    }
    int e=rt->alloc(rt->user,&p,n*s);
    if(e||!p){
        r->error=e?e:1;
        return 0;
    }
    r->allocations[r->allocation_count++]=p;
    r->allocated+=n*s;
    return p;
}
#define PTR(T,n) ((T*)reserve(rt,r,(size_t)(n),sizeof(T)))
#define RUN(name,n,b,...) do{if(!r->error){void*argv[]={__VA_ARGS__};r->error=rt->launch(rt->user,#name,(unsigned)(n),(unsigned)(b),argv);r->launches++;}}while(0)
static void fill(const E2Runtime*rt,E2Result*r,I B,I N,I v,I*out){
    RUN(ncc_e2_fill,N,B,&N,&v,&out);
}
static void copy(const E2Runtime*rt,E2Result*r,I*d,const I*s,size_t n){
    if(!r->error)r->error=rt->copy(rt->user,d,s,n);
}
static void sort(const E2Runtime*rt,E2Result*r,I B,I N,const I*keys,I*sorted,I*perm,I*tmp,I*ptmp){
    I*a=sorted,*b=tmp,*p=perm,*q=ptmp;
    copy(rt,r,a,keys,(size_t)B*N*8);
    RUN(ncc_e2_iota,N,B,&N,&p);
    for(I w=1;w<N;w*=2){
        RUN(ncc_e2_merge,N,B,&N,&w,&a,&p,&b,&q);
        I*t=a;
        a=b;
        b=t;
        t=p;
        p=q;
        q=t;
    }
    if(a!=sorted){
        copy(rt,r,sorted,a,(size_t)B*N*8);
        copy(rt,r,perm,p,(size_t)B*N*8);
    }}
static void jump(const E2Runtime*rt,E2Result*r,I B,I N,I**p,I**q){
    for(I step=1;step<=N;step*=2){
        RUN(ncc_e17c_jump,N,B,&N,p,q);
        I*t=*p;
        *p=*q;
        *q=t;
    }}
static void prefix(const E2Runtime*rt,E2Result*r,I B,I N,I*in,I*tmp,I*out){
    int mode=0;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&in,&tmp);
        I*t=in;
        in=tmp;
        tmp=t;
    }
    RUN(ncc_e2_exclusive,N+1,B,&N,&in,&out);
}
int analyze_static_data(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const LiteralAnalysis*l,const TypeAnalysis*t,const RecordLayoutAnalysis*layout,
    I DC,StaticDataAnalysis*out){
    if(!rt||!i||!s||!l||!t||!layout||!out||i->B<1||i->B>65535||i->N<1||i->N>4096||i->M<1||i->T<1||i->T>4000000||i->B*i->N>250000||i->B*(i->T+1)>8000000||DC<1||DC>2097152||i->B*DC>64000000)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,M=i->M,T=i->T,one=1;
    U zero=0;
    unsigned char zb=0;
    const I*ac=i->ac,*cc=i->cc,*tc=i->tc,*nodes=i->nodes,*desc=i->desc,*cst=i->cst,*terms=i->terms,*decl=s->decl,*arity=s->ast.arity,*first=s->ast.first,*rank=s->ast.rank,*prior=s->prior,*types=t->types,*tags=t->tags,*arrays=l->array,*literal=l->literal,*lr=layout->rows,*fields=layout->fields;
I*pre=PTR(I,3*B*(T+1)),*pre2=PTR(I,3*B*(T+1)),*info=PTR(I,
        10*B*N),*owner=PTR(I,B*N),*strip=PTR(I,B*N),*jtmp=PTR(I,
        B*N),*keys=PTR(I,B*N),*sorted=PTR(I,B*N),*perm=PTR(I,B*N),*tmp=PTR(I,
        B*N),*ptmp=PTR(I,B*N),*fc=PTR(I,B*N),*un=PTR(I,B*N),*lim=PTR(I,
        B*N),*fp=PTR(I,B*(N+1)),*sh=PTR(I,4*B*N),*sh2=PTR(I,4*B*N),*marks=PTR(I,
        B*T),*mtmp=PTR(I,B*T),*pref=PTR(I,B*(T+1)),*leaf=PTR(I,3*B*N),*bad=PTR(I,
        B*N),*emit=PTR(I,B*N),*delta=PTR(I,8*B*N),*alt=PTR(I,8*B*N),*offset=PTR(I,
        B*N),*rows=out->rows=PTR(I,7*B*N),*globals=out->globals=PTR(I,
        5*B*N),*counts=out->counts=PTR(I,2*B);
    U*status=out->status=PTR(U,B);
    unsigned char*data=out->data=PTR(unsigned char,B*DC);
    RUN(ncc_e2_fill_u,1,B,&one,&zero,&status);
    fill(rt,r,B,2,0,counts);
    fill(rt,r,B,N,0,fc);
    fill(rt,r,B,N,0,un);
    fill(rt,r,B,N,0,bad);
    fill(rt,r,B,T,0,marks);
    RUN(ncc_e2_fill_bytes,DC,B,&DC,&zb,&data);
    RUN(ncc_e17b_sig_tokens,T+1,B,&T,&tc,&terms,&pre);
    for(I step=1;step<=T;step*=2){
        RUN(ncc_e17b_sig_prefix,T+1,B,&T,&step,&pre,&pre2);
        I*z=pre;
        pre=pre2;
        pre2=z;
    }
    RUN(ncc_e17r_info,N,B,&N,&M,&T,&ac,&nodes,&decl,&cst,&arity,&pre,&types,&arrays,&lr,&info,&owner);
    RUN(ncc_e17r_strip,N,B,&N,&ac,&nodes,&arity,&first,&strip);
    jump(rt,r,B,N,&owner,&jtmp);
    jump(rt,r,B,N,&strip,&jtmp);
    RUN(ncc_e17q_agg_keys,N,B,&N,&M,&ac,&nodes,&desc,&cst,&tags,&fields,&keys,&fc,&un);
    sort(rt,r,B,N,keys,sorted,perm,tmp,ptmp);
    RUN(ncc_e17q_agg_limit,N,B,&N,&fc,&un,&lim);
    prefix(rt,r,B,N,fc,tmp,fp);
    RUN(ncc_e17r_seed,N,B,&N,&ac,&nodes,&first,&arity,&info,&owner,&sh);
    for(int round=0;round<8;round++){
        RUN(ncc_e17r_step,N,B,&N,&nodes,&first,&rank,&info,&arrays,&lr,&fp,&perm,&lim,&sh,&sh2);
        I*z=sh;
        sh=sh2;
        sh2=z;
    }
    RUN(ncc_e17r_designators,M,B,&M,&T,&cc,&cst,&marks);
    prefix(rt,r,B,T,marks,mtmp,pref);
    RUN(ncc_e17r_leaves,N,B,&N,&T,&nodes,&terms,&arity,&first,&literal,&info,&arrays,&lim,&sh,&strip,&leaf,&bad);
    RUN(ncc_e17r_valid,N,B,&N,&M,&T,&arity,&first,&desc,&cst,&prior,&types,&info,&bad,&pref,&rows,&keys,&emit,&status);
    RUN(ncc_e17r_ignore,N,B,&N,&sh,&emit,&rows);
    sort(rt,r,B,N,keys,sorted,perm,tmp,ptmp);
    RUN(ncc_e17r_delta,N,B,&N,&perm,&emit,&lr,&delta);
    for(I step=1;step<N;step*=2){
        RUN(ncc_e17r_scan,N,B,&N,&step,&perm,&emit,&delta,&alt);
        I*z=delta;
        delta=alt;
        alt=z;
    }
    RUN(ncc_e17r_pack,N,B,&N,&DC,&perm,&emit,&info,&lr,&delta,&globals,&offset,&counts,&status);
    RUN(ncc_e17r_data,N,B,&N,&DC,&sh,&leaf,&emit,&offset,&lr,&data);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int release_static_data_analysis(const E2Runtime*r,StaticDataAnalysis*x){
    return e2_release(r,&x->storage);
}
