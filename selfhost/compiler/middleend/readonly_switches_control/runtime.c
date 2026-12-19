#include "control.h"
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
int analyze_switches(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const LiteralAnalysis*l,const EnumAnalysis*en,
    const I*ty,const I*enter,const I*leave,SwitchAnalysis*out){
    if(!rt||!i||!s||!l||!en||!ty||!enter||!leave||!out||i->B<1||i->B>65535||i->N<1||i->T<1||i->B*i->N>4000000)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T,R=2*N+2,one=1;
    U zero=0;
    const I*nodes=i->nodes,*terms=i->terms,*arity=s->ast.arity,*first=s->ast.first,*next=s->ast.next,*lit=l->literal,*ev=en->rows;
    const unsigned char*act=s->ast.active;
I *info=PTR(I,B*N*8),*own=PTR(I,B*N),*outer=PTR(I,B*N),*par=PTR(I,
        B*N),*bo=PTR(I,B*N),*tmp=PTR(I,B*N),*rows=out->rows=PTR(I,
        B*N*18),*count=PTR(I,B*N),*tests=PTR(I,B*N),*defs=PTR(I,
        B*N),*deflab=PTR(I,B*N),*breaks=PTR(I,B*N),*ranges=PTR(I,
        B*R),*rs=PTR(I,B*R),*k=PTR(I,B*N),*ks=PTR(I,B*N),*p=PTR(I,
        B*N),*ps=PTR(I,B*N),*head=PTR(I,B*N),*cases=PTR(I,B*N),*hs=PTR(I,
        B*N),*a=PTR(I,B*N),*b=PTR(I,B*N),*pref=PTR(I,B*(N+1)),*complete=out->complete=PTR(I,B);
    U*bad=PTR(U,B);
    RUN(ncc_e2_fill_u,1,B,&one,&zero,&bad);
    RUN(ncc_e17aa_switch_seed,N,B,&N,&act,&nodes,&arity,&first,&next,&ty,&info,&own,&outer,&par,&bo);
    I *old=own;
    own=jump(rt,r,B,N,own,tmp);
    if(own!=old)tmp=old;
    old=outer;
    outer=jump(rt,r,B,N,outer,tmp);
    if(outer!=old)tmp=old;
    old=par;
    par=jump(rt,r,B,N,par,tmp);
    if(par!=old)tmp=old;
    old=bo;
    bo=jump(rt,r,B,N,bo,tmp);
    if(bo!=old)tmp=old;
    fill(rt,r,B,N,0,count);
    fill(rt,r,B,N,0,tests);
    fill(rt,r,B,N,0,defs);
    fill(rt,r,B,N,N,deflab);
    fill(rt,r,B,N,0,breaks);
    fill(rt,r,B,R,0,ranges);
RUN(ncc_e17aa_switch_shape,N,B,&N,&T,&act,&nodes,&arity,
        &terms,&first,&lit,&ev,&info,&own,&outer,&par,&bo,&enter,
        &leave,&rows,&count,&tests,&defs,&deflab,&breaks,&ranges,&bad);
    for(int mode=0;mode<2;mode++){
        RUN(ncc_e17aa_switch_keys,N,B,&N,&mode,&rows,&enter,&k);
        RUN(ncc_e2_iota,N,B,&N,&p);
        sort(rt,r,B,N,&k,&p,&ks,&ps);
        RUN(ncc_e17aa_switch_owner_key,N,B,&N,&mode,&rows,&p,&k);
        sort(rt,r,B,N,&k,&p,&ks,&ps);
        if(!mode)RUN(ncc_e17aa_switch_dup,N,B,&N,&rows,&p,&bad);
    }
    RUN(ncc_e17aa_switch_rank_seed,N,B,&N,&k,&rows,&p,&head,&cases);
    head=scan(rt,r,B,N,head,hs,1);
    prefix(rt,r,B,N,cases,a,b,pref);
    RUN(ncc_e17aa_switch_rank,N,B,&N,&p,&head,&pref,&rows);
    ranges=scan(rt,r,B,R,ranges,rs,0);
    RUN(ncc_e17aa_switch_finish,N,B,&N,&act,&first,&info,&enter,&count,&tests,&defs,&deflab,&breaks,&ranges,&rows,&bad);
    RUN(ncc_e17aa_switch_complete,1,B,&bad,&complete);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int release_switch_analysis(const E2Runtime*rt,SwitchAnalysis*x){
    return e2_release(rt,&x->storage);
}
int analyze_readonly_objects(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const TypeAnalysis*t,const I*x,const I*enter,
    const I*leave,ReadonlyAnalysis*out){
    if(!rt||!i||!s||!t||!x||!enter||!leave||!out||i->B<1||i->B>65535||i->N<1||i->T<1||i->B*i->N>4000000)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T,one=1;
    U zero=0;
    const I*nodes=i->nodes,*terms=i->terms,*first=s->ast.first,*next=s->ast.next,*ref=s->reference,*ty=t->types;
    const unsigned char*act=s->ast.active;
I*info=PTR(I,B*N*8),*root=PTR(I,B*N),*tmp=PTR(I,B*N),*k=PTR(I,
        B*N),*ks=PTR(I,B*N),*p=PTR(I,B*N),*ps=PTR(I,B*N),*seed=PTR(I,
        B*N),*a=PTR(I,B*N),*b=PTR(I,B*N),*pref=PTR(I,B*(N+1)),*rows=out->rows=PTR(I,
        B*N),*complete=out->complete=PTR(I,B);
    U*bad=PTR(U,B);
    RUN(ncc_e2_fill_u,1,B,&one,&zero,&bad);
    RUN(ncc_e17aa_ro_seed,N,B,&N,&T,&act,&nodes,&terms,&first,&next,&ref,&ty,&x,&info);
    RUN(ncc_e17aa_ro_link,N,B,&N,&act,&nodes,&info,&root);
    root=jump(rt,r,B,N,root,tmp);
    RUN(ncc_e17aa_ro_keys,N,B,&N,&root,&enter,&k);
    RUN(ncc_e2_iota,N,B,&N,&p);
    sort(rt,r,B,N,&k,&p,&ks,&ps);
    RUN(ncc_e17aa_ro_order,N,B,&N,&p,&info,&seed);
    prefix(rt,r,B,N,seed,a,b,pref);
    RUN(ncc_e17aa_ro_ranges,N,B,&N,&act,&root,&enter,&leave,&info,&k,&pref,&rows);
    RUN(ncc_e17aa_ro_verify,N,B,&N,&act,&info,&rows,&bad);
    RUN(ncc_e17aa_switch_complete,1,B,&bad,&complete);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int e17aa_readonly_release(const E2Runtime*rt,ReadonlyAnalysis*x){
    return e2_release(rt,&x->storage);
}
