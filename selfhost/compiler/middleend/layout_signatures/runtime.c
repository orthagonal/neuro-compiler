#include "layout.h"
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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
static void sig_debug_dump(const E2Runtime*rt,const char*name,const void*p,size_t bytes){
    const char*d=getenv("NCC_SIGNATURE_DEBUG");
    if(!d||!*d||!rt->read_bytes||!p||!bytes)return;
    char path[4096];
    snprintf(path,sizeof path,"%s/%s.bin",d,name);
    void*h=malloc(bytes);
    if(!h)return;
    if(!rt->read_bytes(rt->user,h,(const void*)p,bytes)){
        FILE*f=fopen(path,"wb");
        if(f){
            fwrite(h,1,bytes,f);
            fclose(f);
        }}
    free(h);
}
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
int analyze_record_layout(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const LiteralAnalysis*l,const TypeAnalysis*t,int rounds,
    I max_bytes,RecordLayoutAnalysis*out){
    if(!rt||!i||!s||!l||!t||!out||i->B<1||i->B>65535||i->N<1||i->N>1000000||i->M<1||i->T<1||i->B*i->N>4000000||rounds<1||rounds>256||max_bytes<8||max_bytes>1125899906842624LL)return 1;
    memset(out,0,sizeof *out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,M=i->M,T=i->T;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*desc=i->desc,*cst=i->cst,*terms=i->terms,*spell=i->spell,*decl=s->decl,*tags=t->tags,*ty=t->types,*arrays=l->array;
I*f=out->fields=PTR(I,B*N*11),*keys=PTR(I,B*N),*names=PTR(I,
        B*N),*sorted=PTR(I,B*N),*perm=PTR(I,B*N),*tmp=PTR(I,B*N),*ptmp=PTR(I,
        B*N),*cnt=out->counts=PTR(I,B*N*5),*extent=PTR(I,B*N*4),*delta=PTR(I,
        B*N*8),*alt=PTR(I,B*N*8),*record=PTR(I,B*N*3),*reduce=PTR(I,
        B*N*3),*rows=out->rows=PTR(I,B*N*11);
    U*status=out->status=PTR(U,B);
    U zero=0;
    RUN(ncc_e2_fill_u,1,B,&(I){1},&zero,&status);
    fill(rt,r,B,N*5,0,cnt);
    fill(rt,r,B,N*3,0,record);
    RUN(ncc_e17b_field,N,B,&N,&M,&T,&ac,&tc,&nodes,&desc,&cst,&terms,&spell,&decl,&tags,&ty,&arrays,&f,&keys,&names,&cnt);
    RUN(ncc_e17b_defs,N,B,&N,&M,&ac,&nodes,&desc,&cst,&tags,&cnt);
    sort(rt,r,B,N,names,sorted,perm,tmp,ptmp);
    RUN(ncc_e17b_unique,N,B,&N,&sorted,&perm,&f);
    sort(rt,r,B,N,keys,sorted,perm,tmp,ptmp);
    for(int j=0;j<=rounds&&j<=N;j++){
        int final=j==rounds||j==N;
        RUN(ncc_e17b_extent,N,B,&N,&max_bytes,&f,&record,&extent);
        RUN(ncc_e17b_scan_seed,N,B,&N,&max_bytes,&final,&perm,&f,&extent,&delta);
        for(I step=1;step<N;step*=2){
            RUN(ncc_e17b_scan_step,N,B,&N,&step,&perm,&f,&delta,&alt);
            I*x=delta;
            delta=alt;
            alt=x;
        }
        if(final){
            RUN(ncc_e17b_output,N,B,&N,&perm,&f,&extent,&delta,&cnt,&record,&rows,&status);
            break;
        }
        fill(rt,r,B,N*3,0,reduce);
        RUN(ncc_e17b_reduce,N,B,&N,&perm,&f,&extent,&delta,&cnt,&reduce);
        RUN(ncc_e17b_record,N,B,&N,&max_bytes,&cnt,&reduce,&record);
    }
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int release_record_layout(const E2Runtime*r,RecordLayoutAnalysis*x){
    return e2_release(r,&x->storage);
}
int analyze_frontend_layout(const E2Runtime*r,const FrontendInput*i,FrontendResult*f,RecordLayoutAnalysis*out){
    int e=run_resident_frontend(r,i,f);
    if(e)return e;
    StructureAnalysisInput s={i->B,f->ast.N,f->partition.NC,i->T,f->ast.count,f->partition.count,f->lex.count,f->ast.nodes,f->ast.desc,f->partition.rows,f->meta.terms,f->meta.spell};
    e=analyze_record_layout(r,&s,&f->structure,&f->literals,&f->types,16,1099511627776LL,out);
    if(e)release_frontend_result(r,f);
    return e;
}
int analyze_function_signatures_with_arrays(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const TypeAnalysis*t,int rec,I cap,FunctionSignatureAnalysis*out,
    const I*arrays){
    if(!rt||!i||!s||!t||!out||i->B<1||i->B>65535||i->N<1||i->N>1000000||i->M<1||i->T<1||i->T>4000000||i->B*i->N>4000000||i->B*(i->T+1)>8000000||(cap!=32&&cap!=64)||(rec!=0&&rec!=1))return 1;
    memset(out,0,sizeof *out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,M=i->M,T=i->T;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*cst=i->cst,*terms=i->terms,*decl=s->decl,*ordinary=s->ordinary,*ty=t->types,*arity=s->ast.arity,*rank=s->ast.rank,*prior=s->prior;
I*prefix=PTR(I,B*(T+1)*3),*alt=PTR(I,B*(T+1)*3),*info=PTR(I,
        B*N*8),*keys=PTR(I,B*N),*names=PTR(I,B*N),*counts=PTR(I,
        B*N*4),*count=PTR(I,B*N),*sorted=PTR(I,B*N),*perm=PTR(I,
        B*N),*tmp=PTR(I,B*N),*ptmp=PTR(I,B*N),*canon=PTR(I,B*N),*defs=PTR(I,
        B*N),*target=PTR(I,B*N),*order=out->parameter_order=PTR(I,
        B*N),*ptr=out->parameter_ptr=PTR(I,B*(N+1)),*ranks=PTR(I,
        B*N),*shape=PTR(I,B*N),*rows=out->rows=PTR(I,B*N*10);
    U*status=out->status=PTR(U,B);
    U zero=0;
    int mode=0;
    I one=1;
    RUN(ncc_e2_fill_u,1,B,&one,&zero,&status);
    fill(rt,r,B,N*4,0,counts);
    fill(rt,r,B,N,0,defs);
    fill(rt,r,B,N,0,target);
    RUN(ncc_e17b_sig_tokens,T+1,B,&T,&tc,&terms,&prefix);
    for(I step=1;step<=T;step*=2){
        RUN(ncc_e17b_sig_prefix,T+1,B,&T,&step,&prefix,&alt);
        I*x=prefix;
        prefix=alt;
        alt=x;
    }
    RUN(ncc_e17b_sig_seed,N,B,&N,&M,&T,&rec,&ac,&nodes,&cst,&decl,&ordinary,&ty,&arity,&rank,&prefix,&info,&keys,&names,&counts,&arrays,&terms);
    sort(rt,r,B,N,names,sorted,perm,tmp,ptmp);
    RUN(ncc_e17b_sig_canon,N,B,&N,&sorted,&perm,&info,&canon,&defs,&target);
    sort(rt,r,B,N,keys,sorted,order,tmp,ptmp);
    RUN(ncc_e17b_sig_counts,N,B,&N,&counts,&count);
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&count,&tmp);
        I*x=count;
        count=tmp;
        tmp=x;
    }
    RUN(ncc_e2_exclusive,N+1,B,&N,&count,&ptr);
    RUN(ncc_e17b_sig_rank,N,B,&N,&order,&ptr,&info,&ranks);
    RUN(ncc_e17b_sig_compare,N,B,&N,&info,&ty,&canon,&order,&ptr,&ranks,&counts);
    RUN(ncc_e17b_sig_shape,N,B,&N,&rec,&cap,&info,&ty,&arity,&counts,&shape,&arrays);
    RUN(ncc_e17b_sig_output,N,B,&N,&info,&ty,&canon,&shape,&counts,&defs,&target,&prior,&ranks,&rows,&status);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int release_function_signatures(const E2Runtime*r,FunctionSignatureAnalysis*x){
    return e2_release(r,&x->storage);
}
int analyze_frontend_signatures(const E2Runtime*r,const FrontendInput*i,FrontendResult*f,RecordLayoutAnalysis*l,FunctionSignatureAnalysis*out){
    if(!r||!i||!f||!l||!out)return 1;
    int e=analyze_frontend_layout(r,i,f,l);
    if(e)return e;
    StructureAnalysisInput s={i->B,f->ast.N,f->partition.NC,i->T,f->ast.count,f->partition.count,f->lex.count,f->ast.nodes,f->ast.desc,f->partition.rows,f->meta.terms,f->meta.spell};
    e=analyze_function_signatures(r,&s,&f->structure,&f->types,1,64,out);
    if(e){
        release_record_layout(r,l);
        release_frontend_result(r,f);
    }
    return e;
}

int analyze_function_signatures(const E2Runtime*rt,const StructureAnalysisInput*i,const SyntaxStructure*s,const TypeAnalysis*t,int rec,I cap,FunctionSignatureAnalysis*out){
    return analyze_function_signatures_with_arrays(rt,i,s,t,rec,cap,out,0);
}
