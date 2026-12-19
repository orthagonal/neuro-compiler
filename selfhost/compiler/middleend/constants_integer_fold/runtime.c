#include "constants.h"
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
static I* scan(const E2Runtime*rt,E2Result*r,I B,I N,I*p,I*q,int mode){
    for(I w=1;w<N;w*=2){
        RUN(ncc_e2_scan,N,B,&N,&w,&mode,&p,&q);
        I*z=p;
        p=q;
        q=z;
    }
    return p;
}
static void prefix(const E2Runtime*rt,E2Result*r,I B,I N,const I*src,I*a,I*b,I*out){
    copy(rt,r,a,src,B*N*8);
    I*s=scan(rt,r,B,N,a,b,0);
    RUN(ncc_e2_exclusive,N+1,B,&N,&s,&out);
}
static I* jump(const E2Runtime*rt,E2Result*r,I B,I N,I*p,I*q){
    for(I w=1;w<=N;w*=2){
        RUN(ncc_e17c_jump,N,B,&N,&p,&q);
        I*z=p;
        p=q;
        q=z;
    }
    return p;
}
static void sort(const E2Runtime*rt,E2Result*r,I B,I N,I**keys,I**perm,I**ks,I**ps){
    I*a=*keys,*p=*perm,*b=*ks,*q=*ps;
    for(I w=1;w<N;w*=2){
        RUN(ncc_e2_merge,N,B,&N,&w,&a,&p,&b,&q);
        I*z=a;
        a=b;
        b=z;
        z=p;
        p=q;
        q=z;
    }
    *keys=a;
    *perm=p;
    *ks=b;
    *ps=q;
}
int analyze_enums(const E2Runtime*rt,const StructureAnalysisInput*i,const SyntaxStructure*s,const TypeAnalysis*t,const LiteralAnalysis*l,EnumAnalysis*out){
    if(!rt||!i||!s||!t||!l||!out||i->B<1||i->B>65535||i->N<1||i->T<1||i->B*i->N>4000000)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T;
    const I*nodes=i->nodes,*terms=i->terms,*arity=s->ast.arity,*first=s->ast.first,*ordinary=s->ordinary,*ref=s->reference,*tags=t->tags,*lit=l->literal;
    const unsigned char*act=s->ast.active;
I*en=PTR(I,B*N),*item=PTR(I,B*N),*par=PTR(I,B*N),*anc=PTR(I,
        B*N),*k=PTR(I,B*N),*ks=PTR(I,B*N),*p=PTR(I,B*N),*ps=PTR(I,
        B*N),*tmp=PTR(I,B*N),*tmp2=PTR(I,B*N),*exp=PTR(I,B*N),*ok=PTR(I,
        B*N),*bits=PTR(I,B*N),*anchor=PTR(I,B*N),*as=PTR(I,B*N),*val=PTR(I,
        B*N),*pre=PTR(I,B*N),*bad=PTR(I,B*N),*count=PTR(I,B*N),*nr=PTR(I,
        B*N),*valid=PTR(I,B*N),*good=PTR(I,B*N),*rows=out->rows=PTR(I,B*N*6);
    RUN(ncc_e17z_seed,N,B,&N,&act,&nodes,&arity,&first,&en,&item,&par,&anc,&k);
    par=jump(rt,r,B,N,par,tmp);
    anc=jump(rt,r,B,N,anc,tmp2);
    RUN(ncc_e2_iota,N,B,&N,&p);
    sort(rt,r,B,N,&k,&p,&ks,&ps);
    RUN(ncc_e17z_owner_key,N,B,&N,&nodes,&item,&p,&k);
    sort(rt,r,B,N,&k,&p,&ks,&ps);
    RUN(ncc_e17z_literal,N,B,&N,&T,&nodes,&terms,&arity,&first,&item,&par,&lit,&exp,&ok,&bits);
    RUN(ncc_e17z_anchor,N,B,&N,&nodes,&item,&p,&exp,&anchor);
    anchor=scan(rt,r,B,N,anchor,as,1);
    RUN(ncc_e17z_values,N,B,&N,&p,&anchor,&exp,&bits,&val);
    fill(rt,r,B,N,0,bad);
    fill(rt,r,B,N,0,count);
    fill(rt,r,B,N,0,nr);
    RUN(ncc_e17z_count,N,B,&N,&act,&nodes,&arity,&ordinary,&tags,&en,&item,&ok,&val,&pre,&bad,&count,&nr);
    RUN(ncc_e17z_valid,N,B,&N,&tags,&en,&bad,&count,&nr,&valid);
    RUN(ncc_e17z_good,N,B,&N,&nodes,&pre,&valid,&good);
    RUN(ncc_e17z_output,N,B,&N,&act,&nodes,&ref,&anc,&valid,&good,&val,&rows);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int release_enum_analysis(const E2Runtime*rt,EnumAnalysis*x){
    return e2_release(rt,&x->storage);
}
int analyze_static_assertions(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const LiteralAnalysis*l,const I*opcode,const I*imm,
    const I*ty,const I*en,StaticAssertionAnalysis*out){
    if(!rt||!i||!s||!l||!opcode||!imm||!out||i->B<1||i->B>65535||i->N<1||i->T<1||i->B*i->N>4000000)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T;
    const I*nodes=i->nodes,*terms=i->terms,*arity=s->ast.arity,*first=s->ast.first,*next=s->ast.next,*decl=s->decl,*lit=l->literal;
    const unsigned char*act=s->ast.active;
I*as=PTR(I,B*N),*anc=PTR(I,B*N),*q=PTR(I,B*N),*info=PTR(I,
        B*N*7),*within=PTR(I,B*N),*p=PTR(I,B*N*3),*tmp=PTR(I,B*N*3),*good=PTR(I,
        B*N),*rows=out->rows=PTR(I,B*N*2);
    RUN(ncc_e17z_assert_seed,N,B,&N,&T,&act,&nodes,&arity,&first,&next,&terms,&decl,&lit,&opcode,&imm,&as,&anc,&info,&ty,&en);
    anc=jump(rt,r,B,N,anc,q);
    RUN(ncc_e17z_assert_within,N,B,&N,&act,&nodes,&as,&anc,&info,&within,&p);
    for(I j=0;j<N&&j<33;j++){
        RUN(ncc_e17z_assert_step,N,B,&N,&within,&info,&p,&tmp);
        I*z=p;
        p=tmp;
        tmp=z;
    }
    out->values=p;
    RUN(ncc_e17z_assert_good,N,B,&N,&nodes,&arity,&as,&info,&p,&good);
    RUN(ncc_e17z_assert_output,N,B,&N,&within,&anc,&good,&rows);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int e17z_assertions_release(const E2Runtime*rt,StaticAssertionAnalysis*x){
    return e2_release(rt,&x->storage);
}
