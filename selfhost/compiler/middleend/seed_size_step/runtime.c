#include "analysis.h"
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
static int expr(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const TypeAnalysis*t,const LiteralAnalysis*l,I S,
    const I*lex,const unsigned char*src,SemanticAnalysis*a){
    ExpressionAnalysisRows*out=&a->expr;
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,M=i->M,T=i->T,one=1;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*desc=i->desc,*cst=i->cst,*terms=i->terms,*first=s->ast.first,*next=s->ast.next,*arity=s->ast.arity,*types=t->types,*refs=t->refs,*reference=s->reference,*decl=s->decl,*arrays=l->array,*literal=l->literal,*index=a->members.index,*keys=a->members.keys,*order=a->members.order,*unique=a->members.unique,*matrix=a->arrays.rows,*mtab=a->arrays.table,*msize=a->arrays.size,*mcount=a->arrays.count,*layout=a->layout.rows,*floats=a->floats.rows,*strings=a->strings.rows,*en=a->enums.rows,*fn=a->designator,*fp=a->fp.table;
I*info=out->info=PTR(I,B*N*14),*rows=out->rows=PTR(I,
        B*N*8),*member=out->member=PTR(I,B*N*2),*extra=out->extra=PTR(I,
        B*N*4),*complete=out->complete=PTR(I,B),*q=PTR(I,B*N),*q2=PTR(I,
        B*N),*ty=PTR(I,B*N),*alt=PTR(I,B*N),*zero=PTR(I,B*N),*base=PTR(I,
        B*N),*arrow=PTR(I,B*N),*sz=PTR(I,B*N*3),*anc=PTR(I,B*N),*anc2=PTR(I,B*N);
    U z=0,*status=PTR(U,B),*scratch=PTR(U,B);
    RUN(ncc_e2_fill_u,1,B,&one,&z,&status);
    RUN(ncc_e2_fill_u,1,B,&one,&z,&scratch);
    RUN(ncc_e17c_seed,N,B,&N,&T,&ac,&nodes,&terms,&first,&next,&arity,&types,&refs,&reference,&arrays,&literal,&info,&q,&ty);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&q,&q2);
        I*x=q;
        q=q2;
        q2=x;
    }
RUN(ncc_e17ab_size,N,B,&N,&M,&T,&ac,&nodes,&desc,&cst,
        &decl,&types,&reference,&arrays,&layout,&literal,&info,&q,
        &sz,&anc,&mtab,&msize,&mcount,&tc,&index,&keys,&order,&unique);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&anc,&anc2);
        I*x=anc;
        anc=anc2;
        anc2=x;
    }
    int long_bytes=t->target_long_bytes==4?4:8;
RUN(ncc_e17ab_seed,N,B,&N,&T,&S,&long_bytes,&ac,&nodes,
        &types,&refs,&reference,&arrays,&matrix,&literal,&floats,
        &strings,&en,&fn,&lex,&src,&sz,&anc,&info,&extra,&ty);
    RUN(ncc_e17c_zero,N,B,&N,&info,&q,&zero);
    for(int j=0;j<64&&j<N;j++){
        RUN(ncc_e17c_step,N,B,&N,&info,&ty,&alt);
        RUN(ncc_e17e_child,N,B,&N,&info,&ty,&base,&arrow);
        RUN(ncc_e17e_member_lookup,N,B,&N,&tc,&index,&keys,&order,&unique,&base,&arrow,&member);
        RUN(ncc_e17e_pointer_step,N,B,&N,&info,&zero,&ty,&member,&alt);
        RUN(ncc_e17u_matrix_step,N,B,&N,&info,&ty,&mtab,&msize,&mcount,&alt);
        RUN(ncc_e17ab_step,N,B,&N,&info,&extra,&ty,&fp,&alt);
        I*x=ty;
        ty=alt;
        alt=x;
    }
    RUN(ncc_e17e_child,N,B,&N,&info,&ty,&base,&arrow);
    RUN(ncc_e17e_member_lookup,N,B,&N,&tc,&index,&keys,&order,&unique,&base,&arrow,&member);
    RUN(ncc_e17c_output,N,B,&N,&info,&zero,&ty,&rows,&scratch);
    RUN(ncc_e17e_pointer_output,N,B,&N,&info,&ty,&rows,&scratch);
    RUN(ncc_e17ab_complete,N,B,&N,&info,&ty,&status);
    RUN(ncc_e17aa_switch_complete,1,B,&status,&complete);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int release_semantic_analysis(const E2Runtime*rt,SemanticAnalysis*a){
    int e=0,k;
#define DROP(n,call) if(a->completed>=n){k=(call);if(!e)e=k;}
    DROP(10,e2_release(rt,&a->expr.storage));
    DROP(9,e2_release(rt,&a->designators));
    DROP(8,release_enum_analysis(rt,&a->enums));
    DROP(7,release_string_literals(rt,&a->strings));
    DROP(6,release_decimal_literals(rt,&a->floats));
    DROP(5,release_member_analysis(rt,&a->members));
    DROP(4,release_function_signatures(rt,&a->sig));
    DROP(3,release_array_analysis(rt,&a->arrays));
    DROP(2,release_record_layout(rt,&a->layout));
    DROP(1,release_function_pointer_analysis(rt,&a->fp));
#undef DROP
    memset(a,0,sizeof*a);
    return e;
}
int analyze_semantics(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const TypeAnalysis*t,const LiteralAnalysis*l,I S,
    const I*lex,const unsigned char*src,const I*pow,SemanticAnalysis*a){
    if(!rt||!i||!s||!t||!l||!lex||!src||!pow||!a||S<1||i->B<1||i->B>65535||i->N<1||i->T<1||i->M<1||i->B*i->N>4000000)return 1;
    memset(a,0,sizeof*a);
    int e=analyze_function_pointers(rt,i,s,t,&a->fp);
    if(e)return e;
    a->completed=1;
    TypeAnalysis patch=*t;
    patch.types=a->fp.types;
    patch.refs=a->fp.refs;
    e=analyze_record_layout(rt,i,s,l,&patch,16,1099511627776LL,&a->layout);
    if(e)goto fail;
    a->completed=2;
    e=analyze_arrays(rt,i,s,l,&patch,&a->layout,&a->arrays);
    if(e)goto fail;
    a->completed=3;
    e=resolve_array_typedefs(rt,i,s,&a->arrays,a->fp.types,a->fp.refs,a->layout.rows);
    if(e)goto fail;
    e=analyze_function_signatures_with_arrays(rt,i,s,&patch,1,32,&a->sig,a->arrays.count);
    if(e)goto fail;
    a->completed=4;
    e=analyze_members(rt,i,s,&patch,l,&a->layout,&a->members);
    if(e)goto fail;
    a->completed=5;
    {E2Result*r=&a->members.storage;
        I N=i->N,B=i->B;
        const I*matrix=a->arrays.rows,*layout=a->layout.rows,*fields=a->layout.fields,*types=patch.types;
        I*index=a->members.index;
        RUN(ncc_e17u_member_matrix,N,B,&N,&matrix,&layout,&fields,&types,&index);
        if(r->error){
            e=r->error;
            goto fail;
        }}
    e=analyze_decimal_literals_for_target(rt,i->B,i->T,S,i->T,i->tc,i->terms,lex,src,pow,t->target_long_bytes,&a->floats);
    if(e)goto fail;
    a->completed=6;
    e=analyze_string_literals(rt,i,S,lex,src,S,&a->strings);
    if(e)goto fail;
    a->completed=7;
    e=analyze_enums(rt,i,s,&patch,l,&a->enums);
    if(e)goto fail;
    a->completed=8;
    e=analyze_function_designators(rt,i,&a->fp,&a->sig,&a->designators,&a->designator);
    if(e)goto fail;
    a->completed=9;
    e=expr(rt,i,s,&patch,l,S,lex,src,a);
    if(e)goto fail;
    a->completed=10;
    return 0;
    fail:release_semantic_analysis(rt,a);
    return e;
}
