#include "array.h"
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
static I* sort(const E2Runtime*rt,E2Result*r,I B,I K,int mode,const I*keys,I*p,I*q){
    RUN(ncc_e2_iota,K,B,&K,&p);
    for(I w=1;w<K;w*=2){
        RUN(ncc_e17t_merge,K,B,&K,&w,&mode,&keys,&p,&q);
        I*t=p;
        p=q;
        q=t;
    }
    return p;
}
static I* scan(const E2Runtime*rt,E2Result*r,I B,I K,int mode,I*p,I*q){
    for(I w=1;w<K;w*=2){
        RUN(ncc_e2_scan,K,B,&K,&w,&mode,&p,&q);
        I*t=p;
        p=q;
        q=t;
    }
    return p;
}
int analyze_arrays(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const LiteralAnalysis*l,const TypeAnalysis*t,const RecordLayoutAnalysis*lay,
    ArrayAnalysis*out){
    if(!rt||!i||!s||!l||!t||!lay||!out||i->B<1||i->B>65535||i->N<1||i->M<1||i->T<1||i->T>4000000||i->N>250000/i->B||i->B*(i->T+1)>8000000)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,M=i->M,T=i->T,K=2*N,one=1,C=1024;
    U zero=0;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*decl=s->decl,*cst=i->cst,*terms=i->terms,*arity=s->ast.arity,*types=t->types,*arrays=l->array,*layout=lay->rows,*fields=lay->fields,*lit=l->literal;
I*pre=PTR(I,3*B*(T+1)),*pre2=PTR(I,3*B*(T+1)),*keys=PTR(I,
        6*B*K),*r2=PTR(I,B*N),*has=PTR(I,B*N),*has2=PTR(I,B*N),*p=PTR(I,
        B*K),*q=PTR(I,B*K),*head=PTR(I,B*K),*tmp=PTR(I,B*K),*canon=PTR(I,
        B*K),*use=PTR(I,B*K),*rank=PTR(I,B*K),*count=out->count=PTR(I,
        B),*complete=out->complete=PTR(I,B),*rows=out->rows=PTR(I,
        3*B*N),*tab=out->table=PTR(I,2*B*C),*size=out->size=PTR(I,
        B*C),*td=out->typedefs=PTR(I,5*B*N);
    U*bad=PTR(U,B);
    fill(rt,r,B,N,0,has);
    RUN(ncc_e2_fill_u,1,B,&one,&zero,&bad);
    fill(rt,r,B,2*C,-1,tab);
    fill(rt,r,B,C,-1,size);
    RUN(ncc_e17b_sig_tokens,T+1,B,&T,&tc,&terms,&pre);
    for(I w=1;w<=T;w*=2){
        RUN(ncc_e17b_sig_prefix,T+1,B,&T,&w,&pre,&pre2);
        I*z=pre;
        pre=pre2;
        pre2=z;
    }
    RUN(ncc_e17t_seed,N,B,&N,&M,&T,&ac,&nodes,&decl,&cst,&terms,&arity,&pre,&types,&arrays,&layout,&fields,&lit,&keys,&r2,&has,&td,&bad);
    for(int round=0;round<8;round++){
        copy(rt,r,has2,has,B*N*8);
        RUN(ncc_e17t_record_step,N,B,&N,&types,&fields,&has,&has2);
        I*z=has;
        has=has2;
        has2=z;
    }
    RUN(ncc_e17t_record_gate,N,B,&N,&ac,&nodes,&arity,&types,&has,&bad);
    I*perm=sort(rt,r,B,K,0,keys,p,q);
    RUN(ncc_e17t_heads,K,B,&K,&keys,&perm,&head);
    I*h=scan(rt,r,B,K,1,head,tmp);
    RUN(ncc_e17t_canon,K,B,&K,&keys,&perm,&h,&canon,&use);
    perm=sort(rt,r,B,K,1,keys,p,q);
    RUN(ncc_e17t_encounter,K,B,&K,&perm,&use,&head);
    I*sum=scan(rt,r,B,K,0,head,tmp);
    RUN(ncc_e17t_ranks,K,B,&K,&perm,&sum,&rank,&count,&bad);
    RUN(ncc_e17t_publish,K,B,&N,&keys,&canon,&use,&rank,&r2,&bad,&count,&rows,&tab,&size,&complete);
    RUN(ncc_e17t_typedef_publish,N,B,&N,&canon,&rank,&bad,&td);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int release_array_analysis(const E2Runtime*r,ArrayAnalysis*x){
    return e2_release(r,&x->storage);
}

int resolve_array_typedefs(const E2Runtime*rt,const StructureAnalysisInput*i,const SyntaxStructure*s,const ArrayAnalysis*a,I*types,I*refs,I*layout){
    if(!rt||!i||!s||!a||!a->typedefs||!types||!refs)return 1;
    I N=i->N,M=i->M,T=i->T;
    const I*ac=i->ac,*nodes=i->nodes,*cst=i->cst,*decl=s->decl,*terms=i->terms,*binding=s->token_binding,*td=a->typedefs,*ref=s->reference;
    void*args[]={&N,&M,&T,&ac,&nodes,&cst,&decl,&terms,&binding,&td,&types,&layout};
    int e=rt->launch(rt->user,"ncc_e17t_typedef_types",(unsigned)N,(unsigned)i->B,args);
    if(e)return e;
    void*ar[]={&N,&ac,&nodes,&ref,&types,&td,&refs};
    return rt->launch(rt->user,"ncc_e17t_typedef_refs",(unsigned)N,(unsigned)i->B,ar);
}
