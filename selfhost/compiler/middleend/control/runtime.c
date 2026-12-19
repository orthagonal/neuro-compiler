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
int release_control_analysis(const E2Runtime*rt,ControlStatementAnalysis*out){
    int e=0,k;
    if(out->completed>=3){
        k=e17aa_readonly_release(rt,&out->readonly);
        if(!e)e=k;
    }
    if(out->completed>=2){
        k=release_switch_analysis(rt,&out->switches);
        if(!e)e=k;
    }
    if(out->completed>=1){
        k=e17z_assertions_release(rt,&out->assertions);
        if(!e)e=k;
    }
    k=e2_release(rt,&out->storage);
    if(!e)e=k;
    memset(out,0,sizeof*out);
    return e;
}
int analyze_control_statements(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const TypeAnalysis*t,const LiteralAnalysis*l,const SemanticAnalysis*x,
    I S,const I*lex,const unsigned char*src,ControlStatementAnalysis*out){
    if(!rt||!i||!s||!t||!l||!x||x->completed!=10||!out||i->B<1||i->B>65535||i->N<1||i->T<1||i->B*i->N>4000000)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T,M=i->M,R=2*N+1;
    const I*cst=i->cst,*decl=s->decl,*nodes=i->nodes,*ac=i->ac,*terms=i->terms,*arity=s->ast.arity,*first=s->ast.first,*next=s->ast.next,*rows=x->expr.rows,*member=x->expr.member,*types=x->fp.types,*array=l->array,*mtab=x->arrays.table,*msize=x->arrays.size,*mcount=x->arrays.count;
    const unsigned char*active=s->ast.active;
I*strip=PTR(I,B*N),*scratch=PTR(I,B*N),*shape=PTR(I,
        B*N*7),*f=PTR(I,B*N),*nx=PTR(I,B*N),*q=PTR(I,B*R),*q2=PTR(I,
        B*R),*dist=PTR(I,B*R),*d2=PTR(I,B*R),*dfs=PTR(I,B*N*2),*ty=PTR(I,
        B*N),*op=PTR(I,B*N),*imm=PTR(I,B*N),*ro=PTR(I,B*N*5),*enter=out->enter=PTR(I,
        B*N),*leave=out->leave=PTR(I,B*N),*term=out->terminates=PTR(I,
        B*N),*nr=out->noreturn_calls=PTR(I,B*N),*count=PTR(I,B*N),*key=PTR(I,
        B*N),*ks=PTR(I,B*N),*perm=PTR(I,B*N),*ps=PTR(I,B*N),*bad=PTR(I,
        B*N),*p=PTR(I,B*(N+1)),*a=PTR(I,B*N),*b=PTR(I,B*N);
    RUN(ncc_e17ac_parens,N,B,&N,&active,&nodes,&arity,&first,&strip);
    strip=jump(rt,r,B,N,strip,scratch);
    RUN(ncc_e17ac_shape,N,B,&N,&T,&active,&nodes,&terms,&arity,&first,&next,&strip,&shape);
    RUN(ncc_e17ac_reorder,N,B,&N,&nodes,&first,&next,&shape,&f,&nx);
    RUN(ncc_e17c_dfs_seed,R,B,&N,&ac,&nodes,&f,&nx,&q,&dist);
    for(I w=1;w<=R;w*=2){
        RUN(ncc_e17c_dfs_step,R,B,&N,&q,&dist,&q2,&d2);
        I*z=q;
        q=q2;
        q2=z;
        z=dist;
        dist=d2;
        d2=z;
    }
    RUN(ncc_e17c_dfs_output,N,B,&N,&ac,&dist,&dfs);
    RUN(ncc_e17ac_project,N,B,&N,&nodes,&first,&rows,&member,&types,&array,&mtab,&msize,&mcount,&dfs,&ty,&op,&imm,&ro,&enter,&leave);
    int e=r->error;
    if(e)goto fail;
    e=analyze_static_assertions(rt,i,s,l,op,imm,ty,x->enums.rows,&out->assertions);
    if(e)goto fail;
    out->completed=1;
    e=analyze_switches(rt,i,s,l,&x->enums,ty,enter,leave,&out->switches);
    if(e)goto fail;
    out->completed=2;
    TypeAnalysis patch=*t;
    patch.types=x->fp.types;
    patch.refs=x->fp.refs;
    e=analyze_readonly_objects(rt,i,s,&patch,ro,enter,leave,&out->readonly);
    if(e)goto fail;
    out->completed=3;
    const I*sw=out->switches.rows;
    fill(rt,r,B,N,0,count);
    I*root=a,*other=b;
    RUN(ncc_e17ac_term_seed,N,B,&N,&active,&nodes,&arity,&first,&next,&shape,&sw,&root,&count);
    root=jump(rt,r,B,N,root,other);
    RUN(ncc_e17aa_ro_keys,N,B,&N,&root,&enter,&key);
    RUN(ncc_e2_iota,N,B,&N,&perm);
    sort(rt,r,B,N,&key,&perm,&ks,&ps);
    const I*info=x->expr.info,*reference=s->reference,*sig=x->sig.rows,*pp=x->sig.parameter_ptr,*po=x->sig.parameter_order;
RUN(ncc_e17ac_term_order,N,B,&N,&active,&nodes,&count,
        &perm,&bad,&T,&S,&info,&shape,&reference,&sig,&types,&pp,
        &po,&lex,&src,&nr,&M,&cst,&decl,&terms);
    prefix(rt,r,B,N,bad,strip,ty,p);
    RUN(ncc_e17ac_term_finish,N,B,&N,&active,&root,&enter,&leave,&key,&p,&term);
    e=r->error;
    if(e)goto fail;
    return 0;
    fail:release_control_analysis(rt,out);
    return e;
}
