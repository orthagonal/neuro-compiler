#include "plan.h"
#include <string.h>
#include <stdint.h>
typedef E2I I;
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
static void prefix(const E2Runtime*rt,E2Result*r,I N,I*in,I*tmp,I*out){
    I B=1;
    int mode=0;
    for(I w=1;w<N;w*=2){
        RUN(ncc_e2_scan,N,B,&N,&w,&mode,&in,&tmp);
        I*q=in;
        in=tmp;
        tmp=q;
    }
    RUN(ncc_e2_exclusive,N+1,B,&N,&in,&out);
}
int finish_source_plan(const E2Runtime*rt,const FrontendInput*i,const CompilationCapacity*cap,PlannedSourceCompilation*c,E2Plan*out,E2SymbolInput*syout){
    if(!rt||!i||!cap||!c||!out||!syout||i->B!=1||cap->K<1||cap->F<0||cap->V<1||cap->E<1||cap->G<1||cap->LC<1||cap->P<1||cap->O<1||cap->N<1||cap->M<1||cap->TEXT<1||cap->OBJ<1||cap->L<8||cap->L>4096)return 1;
    if(c->completed!=6)return 1;
    int e=0;
    E2Plan p=c->plan.plan;
    I K=cap->K,F=cap->F,V=cap->V,E=cap->E,G=cap->G,L=cap->L,T=i->T,S=i->N,N=c->front.ast.N,B=1;
    if(K>p.K||F>p.F||V>p.V||E>p.E||G>p.G||E>1000000||F>1000000||F*L>64000000){
        e=1;
        goto fail;
    }
 /* Prefix views are valid for B=1. All logical bounds are checked by a kernel;
  * the E2 finalizer checks LC, P, and dependency capacities separately. */
    E2Result*r=&c->symbols;
    c->completed=7;
    I NF=F?F:1;
    I *counts=PTR(I,6),*bind=PTR(I,NF),*dc=PTR(I,3),*ids=PTR(I,N),*local=PTR(I,N);
    unsigned char *names=PTR(unsigned char,NF*L),*origin_names=PTR(unsigned char,N*L);
    const I*in=p.counts,*orig=p.origins,*desc=c->front.ast.desc,*lex=c->front.lex.rows;
    const unsigned char*src=i->source;
    RUN(ncc_e17d_capacity,1,B,&K,&F,&V,&E,&G,&in,&counts);
    const I*sig=c->analysis.sig.rows;
    RUN(ncc_e17n_names,NF,B,&N,&T,&S,&F,&L,&sig,&counts,&orig,&desc,&lex,&src,&names,&bind,&dc);
    const I*glob=c->static_data.rows,*globals=c->static_data.globals,*sc=c->static_data.counts;
    I zero=0;
    RUN(ncc_e2_fill,N,B,&N,&zero,&local);
    RUN(ncc_e17s_static_names,N,B,&N,&globals,&sc,&local);
    RUN(ncc_e17s_origin_names,N,B,&N,&T,&S,&L,&sig,&glob,&local,&desc,&lex,&src,&ids,&origin_names);
I DC=e17ad_static_capacity(i->N),P=c->analysis.strings.P,*emit=PTR(I,
        N),*sz=PTR(I,N),*gs=PTR(I,N),*szp=PTR(I,N+1),*gp=PTR(I,N+1),*tmp=PTR(I,
        N),*packed=PTR(I,5*N),*off=PTR(I,N),*marks=PTR(I,P),*starts=PTR(I,
        P),*scratch=PTR(I,P);
    unsigned char*data=PTR(unsigned char,DC);
    const I*strings=c->analysis.strings.rows,*expr=c->expressions.rows,*decl=c->front.structure.decl,*nr=sc+2,*relocs=sc+3;
    const unsigned char*strdata=c->analysis.strings.data;
    I neg=-1,n5=5*N;
    RUN(ncc_e2_fill,n5,B,&n5,&neg,&packed);
    RUN(ncc_e2_fill,P,B,&P,&neg,&marks);
    RUN(ncc_e2_fill,P,B,&P,&neg,&starts);
    if(!r->error)r->error=rt->copy(rt->user,data,c->static_data.data,DC);
    RUN(ncc_e17ai_runtime_weights,N,B,&N,&strings,&glob,&expr,&decl,&emit,&sz,&gs);
    prefix(rt,r,N,sz,tmp,szp);
    prefix(rt,r,N,gs,tmp,gp);
    RUN(ncc_e17ai_runtime_pack,N,B,&N,&DC,&sc,&nr,&strings,&emit,&szp,&gp,&globals,&packed,&off,&dc);
    RUN(ncc_e17ai_mark_strings,N,B,&N,&P,&strings,&emit,&off,&marks,&starts);
    int mode=1;
    for(I w=1;w<P;w*=2){
        RUN(ncc_e2_scan,P,B,&P,&w,&mode,&starts,&scratch);
        I*q=starts;
        starts=scratch;
        scratch=q;
    }
    RUN(ncc_e17ai_scatter_strings,P,B,&N,&P,&DC,&strings,&off,&marks,&starts,&strdata,&data);
    if(r->error){
        e=r->error;
        goto fail;
    }
    p.K=K;
    p.F=F;
    p.V=V;
    p.E=E;
    p.G=G;
    p.LC=cap->LC;
    p.P=cap->P;
    p.D=33*E;
    p.O=cap->O;
    p.counts=counts;
    E2SymbolInput sy={N,N,0,S,N,L,DC,DC,1,dc,packed,orig,relocs,bind,ids,src,src,names,origin_names,data};
    *out=p;
    *syout=sy;
    return 0;
    fail:e17ad_release(rt,c);
    return e;
}
int prepare_planned_source(const E2Runtime*rt,const FrontendInput*i,
    const CompilationCapacity*cap,const I*pow,PlannedSourceCompilation*c,E2Plan*out,
    E2SymbolInput*syout){
    if(!rt||!i||!cap||!c||!out||!syout||!pow)return 1;
    int e=build_frontend_plan(rt,i,pow,c);
    if(e)return e;
    e=finish_source_plan(rt,i,cap,c,out,syout);
    if(e&&c->completed)e17ad_release(rt,c);
    return e;
}

int compile_planned_source(const E2Runtime*rt,const FrontendInput*i,const CompilationCapacity*cap,const BackendOptimizationAssets*a,const I*pow,PlannedSourceCompilation*c){
    if(!a)return 1;
    E2Plan p;
    E2SymbolInput sy;
    int e=prepare_planned_source(rt,i,cap,pow,c,&p,&sy);
    if(e)return e;
    e=compile_plan_with_backend_rewrites(rt,&p,&sy,cap->N,cap->M,cap->TEXT,cap->OBJ,a,&c->compiled);
    if(e){
        e17ad_release(rt,c);
        return e;
    }
    c->completed=8;
    return 0;
}
