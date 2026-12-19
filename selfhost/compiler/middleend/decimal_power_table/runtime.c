#include "decimal.h"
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
int analyze_decimal_literals_for_target(const E2Runtime*rt,I B,I T,I S,I C,
    const I*tc,const I*terms,const I*spans,const unsigned char*src,
    const I*table,int long_bytes,DecimalLiteralAnalysis*out){
    if(!rt||!tc||!terms||!spans||!src||!table||!out||B<1||B>65535||T<1||S<1||C<0||T>4000000||B*T>4000000)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I cap=C<T?C:T;
    if(cap<1)cap=1;
I*mask=PTR(I,B*T),*tmp=PTR(I,B*T),*alt=PTR(I,B*T),*ix=PTR(I,
        B*cap),*rows=out->rows=PTR(I,B*T*5),*count=out->count=PTR(I,
        B),*complete=out->complete=PTR(I,B);
    fill(rt,r,B,cap,-1,ix);
    RUN(ncc_e17x_float_seed,T,B,&T,&tc,&terms,&mask);
    copy(rt,r,tmp,mask,B*T*8);
    I*sum=scan(rt,r,B,T,tmp,alt);
    RUN(ncc_e17x_float_pack,T,B,&T,&cap,&S,&mask,&sum,&spans,&src,&ix,&rows,&count,&complete);
    RUN(ncc_e17x_float_decode,cap,B,&T,&S,&cap,&long_bytes,&ix,&spans,&src,&table,&rows);
    if(C==0){/* one physical packed lane is retained by the oracle, but logical capacity zero rejects. */I z=0;
        RUN(ncc_e17x_float_zero,1,B,&z,&count,&complete);
    }
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int analyze_decimal_literals(const E2Runtime*rt,I B,I T,I S,I C,const I*tc,
    const I*terms,const I*spans,const unsigned char*src,const I*table,
    DecimalLiteralAnalysis*out){
    return analyze_decimal_literals_for_target(rt,B,T,S,C,tc,terms,spans,src,table,8,out);
}
int release_decimal_literals(const E2Runtime*rt,DecimalLiteralAnalysis*x){
    return e2_release(rt,&x->storage);
}
