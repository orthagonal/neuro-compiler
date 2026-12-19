#include "fp.h"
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
static I* scan(const E2Runtime*rt,E2Result*r,I B,I N,I*p,I*q){
    int mode=0;
    for(I w=1;w<N;w*=2){
        RUN(ncc_e2_scan,N,B,&N,&w,&mode,&p,&q);
        I*z=p;
        p=q;
        q=z;
    }
    return p;
}
int analyze_function_pointers(const E2Runtime*rt,const StructureAnalysisInput*i,const SyntaxStructure*s,const TypeAnalysis*t,FunctionPointerAnalysis*out){
    if(!rt||!i||!s||!t||!out||i->B<1||i->B>65535||i->N<1||i->N>1000000||i->B*i->N>4000000||i->M<1||i->T<1||i->T>4000000)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,M=i->M,T=i->T,R=N<1024?N:1024,C=256,one=1;
    U zero=0;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*desc=i->desc,*cst=i->cst,*terms=i->terms,*decl=s->decl,*bind=s->token_binding,*ref=s->reference,*ty=t->types,*refs=t->refs,*first=s->cst.first,*next=s->cst.next;
I*raw=PTR(I,B*N),*tmp=PTR(I,B*N),*roots=out->roots=PTR(I,
        B*R),*rawcount=PTR(I,B),*sig=out->sig=PTR(I,B*R*67),*hash=PTR(I,
        B*R),*live=out->live=PTR(I,B*R),*p=PTR(I,B*R),*q=PTR(I,B*R),*canon=PTR(I,
        B*R),*use=PTR(I,B*R),*rank=PTR(I,B*R),*code=out->codes=PTR(I,
        B*N),*alias=PTR(I,B*N),*jump=PTR(I,B*N),*jump2=PTR(I,B*N),*tuse=PTR(I,
        B*N),*outty=out->types=PTR(I,B*N*9),*outref=out->refs=PTR(I,
        B*N*2),*tab=out->table=PTR(I,B*C*34),*quals=out->qualifiers=PTR(I,
        B*C*32),*vari=out->variadic=PTR(I,B*C),*keys=out->keys=PTR(I,
        B*C),*count=out->count=PTR(I,B),*complete=out->complete=PTR(I,B);
    U*bad=PTR(U,B);
    RUN(ncc_e2_fill_u,1,B,&one,&zero,&bad);
    fill(rt,r,B,R,-1,roots);
    fill(rt,r,B,N,-1,code);
    fill(rt,r,B,C*34,-1,tab);
    fill(rt,r,B,C*32,-1,quals);
    fill(rt,r,B,C,-1,vari);
    fill(rt,r,B,C,9223372036854775807LL,keys);
    RUN(ncc_e17w_raw,N,B,&N,&M,&T,&ac,&nodes,&decl,&cst,&terms,&raw);
    copy(rt,r,jump,raw,B*N*8);
    I*sum=scan(rt,r,B,N,jump,tmp);
    RUN(ncc_e17w_pack,N,B,&N,&R,&raw,&sum,&roots,&rawcount,&bad);
    int long_bytes=t->target_long_bytes==4?4:8;
    RUN(ncc_e17w_sig,R,B,&N,&M,&T,&R,&long_bytes,&tc,&nodes,&cst,&terms,&decl,&bind,&ty,&first,&next,&roots,&sig,&hash,&live,&bad);
    RUN(ncc_e2_iota,R,B,&R,&p);
    for(I w=1;w<R;w*=2){
        RUN(ncc_e17w_merge,R,B,&R,&w,&hash,&live,&p,&q);
        I*z=p;
        p=q;
        q=z;
    }
    RUN(ncc_e17w_canon,R,B,&R,&hash,&live,&p,&sig,&canon,&use,&bad);
    copy(rt,r,rank,use,B*R*8);
    I*rs=scan(rt,r,B,R,rank,q);
    RUN(ncc_e17w_limit,1,B,&R,&rs,&bad);
    RUN(ncc_e17w_publish,R,B,&N,&R,&roots,&sig,&hash,&live,&canon,&use,&rs,&bad,&code,&tab,&quals,&vari,&keys,&count,&complete);
    RUN(ncc_e17w_alias,N,B,&N,&M,&T,&ac,&nodes,&desc,&cst,&terms,&decl,&ty,&jump,&alias);
    for(I w=1;w<=N;w*=2){
        RUN(ncc_e17w_jump,N,B,&N,&jump,&jump2);
        I*z=jump;
        jump=jump2;
        jump2=z;
    }
    RUN(ncc_e17w_types,N,B,&N,&code,&jump,&alias,&ty,&outty,&tuse);
    RUN(ncc_e17w_refs,N,B,&N,&nodes,&ref,&outty,&tuse,&refs,&outref);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int release_function_pointer_analysis(const E2Runtime*rt,FunctionPointerAnalysis*x){
    return e2_release(rt,&x->storage);
}

int analyze_function_designators(const E2Runtime*rt,const StructureAnalysisInput*i,const FunctionPointerAnalysis*fp,const FunctionSignatureAnalysis*s,E2Result*r,I**out){
    if(!rt||!i||!fp||!s||!r||!out||i->B<1||i->N<1||i->B*i->N>4000000)return 1;
    memset(r,0,sizeof*r);
    I B=i->B,N=i->N,C=256;
    const I*nodes=i->nodes,*ty=fp->types,*sig=s->rows,*tab=fp->table,*qual=fp->qualifiers,*vari=fp->variadic,*count=fp->count;
I*hash=PTR(I,B*N),*bad=PTR(I,B*N),*match=PTR(I,B*N),*valid=PTR(I,
        B*N),*diff=PTR(I,B*N),*a=PTR(I,B*C),*b=PTR(I,B*C),*p=PTR(I,
        B*C),*q=PTR(I,B*C),*result=*out=PTR(I,B*N);
    fill(rt,r,B,N,0,hash);
    fill(rt,r,B,N,0,bad);
    fill(rt,r,B,N,0,diff);
    copy(rt,r,a,fp->keys,B*C*8);
    RUN(ncc_e2_iota,C,B,&C,&p);
    for(I w=1;w<C;w*=2){
        RUN(ncc_e2_merge,C,B,&C,&w,&a,&p,&b,&q);
        I*z=a;
        a=b;
        b=z;
        z=p;
        p=q;
        q=z;
    }
    RUN(ncc_e17w_designator_hash,N,B,&N,&nodes,&ty,&sig,&hash,&bad);
    RUN(ncc_e17w_designator_match,N,B,&N,&ty,&sig,&hash,&bad,&a,&p,&tab,&vari,&count,&match,&valid);
    RUN(ncc_e17w_designator_equal,N,B,&N,&nodes,&ty,&sig,&match,&tab,&qual,&diff);
    RUN(ncc_e17w_designator_finish,N,B,&N,&match,&valid,&diff,&result);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        *out=0;
        return e;
    }
    return 0;
}
