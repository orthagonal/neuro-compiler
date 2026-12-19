#include "strings.h"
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
int analyze_string_literals(const E2Runtime*rt,const StructureAnalysisInput*i,I S,const I*spans,const unsigned char*src,I C,StringLiteralAnalysis*out){
    if(!rt||!i||!spans||!src||!out||i->B<1||i->B>65535||i->T<1||i->N<1||i->M<1||S<1||C<0||i->B*i->T>4000000||i->B*i->N>4000000||i->B*S>8000000)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,M=i->M,T=i->T,P=C<S?C:S,one=1;
    U zero=0;
    if(P<1)P=1;
    out->P=P;
    I L=P>T?P:T;
    L=L>N?L:N;
    L++;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*desc=i->desc,*cst=i->cst,*terms=i->terms;
I*a=PTR(I,B*L),*b=PTR(I,B*L),*raw=PTR(I,B*T),*rp=PTR(I,
        B*(T+1)),*owner=PTR(I,B*P),*bytes=PTR(I,B*P),*body=PTR(I,
        B*P),*slash=PTR(I,B*P),*hex=PTR(I,B*P),*nz=PTR(I,B*P),*nzp=PTR(I,
        B*(P+1)),*starter=PTR(I,B*P),*valid=PTR(I,B*P),*value=PTR(I,
        B*P),*delta=PTR(I,B*(P+1)),*plain=PTR(I,B*P),*bad=PTR(I,
        B*T),*tokok=PTR(I,B*T),*tokbad=PTR(I,B*T),*emit=PTR(I,B*P),*sizes=PTR(I,
        B*T),*pref=PTR(I,B*(T+1)),*pbad=PTR(I,B*(T+1)),*start=PTR(I,
        B*N),*end=PTR(I,B*N),*nodevalid=PTR(I,B*N),*counts=PTR(I,
        B*N),*marks=PTR(I,B*(T+1)),*cover=PTR(I,B*(T+1)),*key=PTR(I,
        B*T),*belongs=PTR(I,B*T),*base=PTR(I,B*T),*ns=PTR(I,B*N),*na=PTR(I,
        B*N),*bp=PTR(I,B*(P+1)),*pool=PTR(I,B*P),*rows=out->rows=PTR(I,
        B*N*3),*count=out->count=PTR(I,B),*complete=out->complete=PTR(I,B);
    unsigned char*data=out->data=PTR(unsigned char,B*P);
    U*gate=PTR(U,B);
    RUN(ncc_e2_fill_u,1,B,&one,&zero,&gate);
    fill(rt,r,B,P+1,0,delta);
    fill(rt,r,B,T,0,bad);
    fill(rt,r,B,T,0,sizes);
    fill(rt,r,B,T+1,-1,marks);
    fill(rt,r,B,T+1,0,cover);
    fill(rt,r,B,P,0,pool);
    RUN(ncc_e17y_raw,T,B,&T,&tc,&terms,&spans,&raw);
    prefix(rt,r,B,T,raw,a,b,rp);
    RUN(ncc_e17y_bytes,P,B,&T,&S,&P,&tc,&terms,&spans,&rp,&src,&owner,&bytes,&body,&slash,&hex,&nz);
    I*sl=scan(rt,r,B,P,slash,a,1),*hx=scan(rt,r,B,P,hex,b,2);/* a/b may hold live scans; use separate prefix scratch. */I*sa=PTR(I,B*L),*sb=PTR(I,B*L);
    prefix(rt,r,B,P,nz,sa,sb,nzp);
    RUN(ncc_e17y_escape,P,B,&T,&P,&rp,&owner,&bytes,&body,&sl,&hx,&nzp,&starter,&valid,&value,&delta);
    I*used=scan(rt,r,B,P+1,delta,a,0);
    RUN(ncc_e17y_plain,P,B,&T,&P,&owner,&bytes,&body,&starter,&valid,&used,&plain,&bad);
    RUN(ncc_e17y_tokok,T,B,&T,&S,&C,&tc,&terms,&spans,&src,&rp,&bad,&tokok,&tokbad);
    RUN(ncc_e17y_emit,P,B,&T,&P,&owner,&plain,&valid,&tokok,&emit,&sizes);
    prefix(rt,r,B,T,sizes,a,b,pref);
    prefix(rt,r,B,T,tokbad,a,b,pbad);
    RUN(ncc_e17y_nodes,N,B,&N,&M,&T,&ac,&nodes,&desc,&cst,&pref,&pbad,&start,&end,&nodevalid,&counts,&marks,&cover);
    RUN(ncc_e17y_mark,T,B,&T,&marks,&key);
    I*ks=scan(rt,r,B,T,key,a,1);
    copy(rt,r,ns,counts,B*N*8);
    I*sum=scan(rt,r,B,N,ns,na,0);
    RUN(ncc_e17y_group,T,B,&N,&T,&marks,&ks,&start,&end,&nodevalid,&pref,&counts,&sum,&belongs,&base);
    prefix(rt,r,B,P,emit,a,b,bp);
    RUN(ncc_e17y_scatter,P,B,&T,&P,&owner,&bytes,&valid,&value,&emit,&belongs,&base,&rp,&bp,&pool);
    I*cv=scan(rt,r,B,T+1,cover,a,0);
    RUN(ncc_e17y_complete,T,B,&N,&T,&P,&C,&rp,&cv,&sum,&count,&gate);
    I lanes=N>P?N:P;
    RUN(ncc_e17y_publish,lanes,B,&N,&P,&nodevalid,&counts,&sum,&pool,&gate,&rows,&data,&complete);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int release_string_literals(const E2Runtime*rt,StringLiteralAnalysis*x){
    return e2_release(rt,&x->storage);
}
