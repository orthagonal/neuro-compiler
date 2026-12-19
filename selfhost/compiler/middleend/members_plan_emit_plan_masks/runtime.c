#include "memory.h"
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
int analyze_members(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const TypeAnalysis*t,const LiteralAnalysis*l,const RecordLayoutAnalysis*lay,
    MemberAnalysis*out){
    if(!rt||!i||!s||!t||!l||!lay||!out||i->B<1||i->B>65535||i->N<1||i->N>1000000||i->T<1||i->T>4000000||i->B*i->N>4000000||i->B*(i->T+1)>8000000)return 1;
    memset(out,0,sizeof *out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T,H=T+1,C=N>H?N:H;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*desc=i->desc,*terms=i->terms,*spell=i->spell,*arity=s->ast.arity,*fields=lay->fields,*layout=lay->rows,*types=t->types,*arrays=l->array;
I*sp=PTR(I,B*H),*ss=PTR(I,B*H),*p=PTR(I,B*H),*tmp=PTR(I,
        B*C),*ptmp=PTR(I,B*C),*keys=PTR(I,B*N),*index=out->index=PTR(I,
        B*N*5),*sorted=out->keys=PTR(I,B*N),*order=out->order=PTR(I,
        B*N),*unique=out->unique=PTR(I,B*N);
    RUN(ncc_e17e_spell,H,B,&T,&tc,&spell,&sp);
    sort(rt,r,B,H,sp,ss,p,tmp,ptmp);
    RUN(ncc_e17e_member_keys,N,B,&N,&T,&ac,&tc,&nodes,&desc,&terms,&spell,&ss,&arity,&fields,&layout,&types,&arrays,&index,&keys);
    sort(rt,r,B,N,keys,sorted,order,tmp,ptmp);
    RUN(ncc_e17e_member_unique,N,B,&N,&T,&tc,&sorted,&unique);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int release_member_analysis(const E2Runtime*r,MemberAnalysis*x){
    return e2_release(r,&x->storage);
}
int analyze_member_expressions(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const TypeAnalysis*t,const LiteralAnalysis*l,const MemberAnalysis*m,
    int rounds,MemberExpressionAnalysis*out){
    if(!rt||!i||!s||!t||!l||!m||!out||i->B<1||i->B>65535||i->N<1||i->N>1000000||i->T<1||i->T>4000000||i->B*i->N>4000000||rounds<1||rounds>256)return 1;
    memset(out,0,sizeof *out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T,one=1;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*terms=i->terms,*first=s->ast.first,*next=s->ast.next,*arity=s->ast.arity,*types=t->types,*refs=t->refs,*reference=s->reference,*arrays=l->array,*literal=l->literal,*index=m->index,*keys=m->keys,*order=m->order,*unique=m->unique;
I*info=out->info=PTR(I,B*N*14),*rows=out->rows=PTR(I,
        B*N*8),*member=out->member=PTR(I,B*N*2),*q=PTR(I,B*N),*q2=PTR(I,
        B*N),*ty=PTR(I,B*N),*alt=PTR(I,B*N),*zero=PTR(I,B*N),*base=PTR(I,
        B*N),*arrow=PTR(I,B*N);
    U*status=out->status=PTR(U,B),*scratch=PTR(U,B);
    U z=0;
    RUN(ncc_e2_fill_u,1,B,&one,&z,&status);
    RUN(ncc_e2_fill_u,1,B,&one,&z,&scratch);
    RUN(ncc_e17c_seed,N,B,&N,&T,&ac,&nodes,&terms,&first,&next,&arity,&types,&refs,&reference,&arrays,&literal,&info,&q,&ty);
    RUN(ncc_e17e_pointer_seed,N,B,&N,&nodes,&types,&refs,&reference,&arrays,&info,&ty,&status);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&q,&q2);
        I*x=q;
        q=q2;
        q2=x;
    }
    RUN(ncc_e17c_zero,N,B,&N,&info,&q,&zero);
    for(int j=0;j<rounds&&j<N;j++){
        RUN(ncc_e17c_step,N,B,&N,&info,&ty,&alt);
        RUN(ncc_e17e_child,N,B,&N,&info,&ty,&base,&arrow);
        RUN(ncc_e17e_member_lookup,N,B,&N,&tc,&index,&keys,&order,&unique,&base,&arrow,&member);
        RUN(ncc_e17e_pointer_step,N,B,&N,&info,&zero,&ty,&member,&alt);
        I*x=ty;
        ty=alt;
        alt=x;
    }
    RUN(ncc_e17e_child,N,B,&N,&info,&ty,&base,&arrow);
    RUN(ncc_e17e_member_lookup,N,B,&N,&tc,&index,&keys,&order,&unique,&base,&arrow,&member);
    RUN(ncc_e17c_output,N,B,&N,&info,&zero,&ty,&rows,&scratch);
    RUN(ncc_e17e_pointer_output,N,B,&N,&info,&ty,&rows,&status);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
int e17e_expressions_release(const E2Runtime*r,MemberExpressionAnalysis*x){
    return e2_release(r,&x->storage);
}
int e17e_front(const E2Runtime*r,const FrontendInput*i,FrontendResult*f,RecordLayoutAnalysis*l,FunctionSignatureAnalysis*s,MemberAnalysis*m,MemberExpressionAnalysis*x){
    if(!r||!i||!f||!l||!s||!m||!x)return 1;
    int e=analyze_frontend_signatures(r,i,f,l,s);
    if(e)return e;
    StructureAnalysisInput v={i->B,f->ast.N,f->partition.NC,i->T,f->ast.count,f->partition.count,f->lex.count,f->ast.nodes,f->ast.desc,f->partition.rows,f->meta.terms,f->meta.spell};
    e=analyze_members(r,&v,&f->structure,&f->types,&f->literals,l,m);
    if(!e){
        e=analyze_member_expressions(r,&v,&f->structure,&f->types,&f->literals,m,64,x);
        if(!e)return 0;
        release_member_analysis(r,m);
    }
    release_function_signatures(r,s);
    release_record_layout(r,l);
    release_frontend_result(r,f);
    return e;
}
int e17e_plan(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const TypeAnalysis*t,const LiteralAnalysis*l,const FunctionSignatureAnalysis*sig,
    const MemberExpressionAnalysis*x,ExpressionPlan*out){
    if(!rt||!i||!s||!t||!l||!sig||!x||!out||i->B<1||i->B>65535||i->N<1||i->N>1024||i->T<1||i->T>4000000||i->B*i->N>250000)return 1;
    memset(out,0,sizeof *out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T,E=11*N,K=5*N,one=1;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*terms=i->terms,*decl=s->decl,*reference=s->reference,*prior=s->prior,*types=t->types,*info=x->info,*expr=x->rows,*first=s->ast.first,*next=s->ast.next,*arrays=l->array,*signatures=sig->rows;
    const U*expr_status=x->status;
    U z=0,*status=out->status=PTR(U,B);
I*counts=PTR(I,B*6),*meta=PTR(I,B*N),*fk=PTR(I,B*N),*vk=PTR(I,
        B*N),*sorted=PTR(I,B*E),*tmp=PTR(I,B*E),*ptmp=PTR(I,B*E),*fp=PTR(I,
        B*N),*varp=PTR(I,B*N),*fid=PTR(I,B*N),*vid=PTR(I,B*N),*vc=PTR(I,
        B*N),*vp=PTR(I,B*(N+1)),*ref=PTR(I,B*N),*flags=PTR(I,B*N),*local=PTR(I,
        B*N),*own=PTR(I,B*N),*q=PTR(I,B*(2*N+1)),*q2=PTR(I,B*(2*N+1)),*dist=PTR(I,
        B*(2*N+1)),*d2=PTR(I,B*(2*N+1)),*dfs=PTR(I,B*N*2),*f2=PTR(I,
        B*N),*n2=PTR(I,B*N),*store=PTR(I,B*N),*returns=PTR(I,B*N),*last=PTR(I,
        B*N),*rend=PTR(I,B*N),*value=PTR(I,B*N),*slots=PTR(I,B*E*7),*keys=PTR(I,
        B*E),*perm=PTR(I,B*E),*rank=PTR(I,B*E),*blocks=PTR(I,B*K*4),*vt=PTR(I,
        B*N),*origins=PTR(I,B*N),*ev=PTR(I,B*E*7),*args=PTR(I,B*E*32),*targets=PTR(I,
        B*E*2),*mem=PTR(I,B*E),*order=PTR(I,B*E),*edges=PTR(I,B*2*E*2),*ve=out->value_event=PTR(I,B*N);
    RUN(ncc_e2_fill_u,1,B,&one,&z,&status);
    fill(rt,r,B,6,0,counts);
    fill(rt,r,B,N,0,vc);
    fill(rt,r,B,N,0,returns);
    fill(rt,r,B,N,-1,last);
    fill(rt,r,B,N,-1,rend);
    RUN(ncc_e17e_reorder,N,B,&N,&ac,&nodes,&info,&expr,&first,&next,&store,&f2,&n2);
    RUN(ncc_e17c_dfs_seed,2*N+1,B,&N,&ac,&nodes,&f2,&n2,&q,&dist);
    for(I j=1;j<=2*N+1;j*=2){
        RUN(ncc_e17c_dfs_step,2*N+1,B,&N,&q,&dist,&q2,&d2);
        I*a=q;
        q=q2;
        q2=a;
        a=dist;
        dist=d2;
        d2=a;
    }
    RUN(ncc_e17c_dfs_output,N,B,&N,&ac,&dist,&dfs);
    RUN(ncc_e17c_plan_decl,N,B,&N,&ac,&nodes,&decl,&dfs,&meta,&fk,&vk,&counts);
    sort(rt,r,B,N,fk,sorted,fp,tmp,ptmp);
    sort(rt,r,B,N,vk,sorted,varp,tmp,ptmp);
    RUN(ncc_e17c_plan_inverse,N,B,&N,&fp,&varp,&fid,&vid);
    RUN(ncc_e17c_plan_variables,N,B,&N,&meta,&decl,&fid,&vc);
    I*a=vc,*b=tmp;
    int mode=0;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&a,&b);
        I*c=a;
        a=b;
        b=c;
    }
    RUN(ncc_e2_exclusive,N+1,B,&N,&a,&vp);
    RUN(ncc_e17e_ref,N,B,&N,&ac,&decl,&reference,&expr,&meta,&ref);
RUN(ncc_e17e_plan_masks,N,B,&N,&ac,&nodes,&decl,&types,
        &reference,&prior,&arrays,&signatures,&info,&expr,&dfs,&meta,
        &ref,&fid,&vid,&vp,&store,&flags,&local,&own,&q,&returns,
        &last,&rend,&status);
    RUN(ncc_e17c_plan_gate,N>T?N:T,B,&N,&T,&tc,&terms,&counts,&returns,&last,&rend,&expr_status,&status);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&q,&q2);
        I*c=q;
        q=q2;
        q2=c;
    }
    RUN(ncc_e17c_plan_value,N,B,&N,&expr,&flags,&q,&own,&value);
    RUN(ncc_e17e_slots,N,B,&N,&info,&expr,&types,&reference,&decl,&dfs,&flags,&local,&value,&slots,&keys,&counts);
    sort(rt,r,B,E,keys,sorted,perm,tmp,ptmp);
    RUN(ncc_e17c_plan_slot_inverse,E,B,&E,&perm,&rank);
RUN(ncc_e17e_emit,2*E,B,&N,&counts,&fp,&varp,&fid,&decl,
        &types,&flags,&slots,&perm,&rank,&blocks,&vt,&origins,&ev,
        &args,&targets,&mem,&order,&edges,&status);
    RUN(ncc_e17e_value_event,N,B,&N,&value,&rank,&ve);
    RUN(ncc_e17c_plan_counts,1,B,&status,&counts);
    out->plan=(E2Plan){
        B,K,N,N,E,2*E,1,16*N,1,33*E,4*(16*N+E),counts,blocks,vp,vt,ev,args,targets,mem,edges,order,origins};
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}

int e17e_front_plan(const E2Runtime*rt,const FrontendInput*i,
    FrontendResult*f,RecordLayoutAnalysis*l,FunctionSignatureAnalysis*s,MemberAnalysis*m,
    MemberExpressionAnalysis*x,ExpressionPlan*out){
    if(!rt||!i||!f||!l||!s||!m||!x||!out)return 1;
    int e=e17e_front(rt,i,f,l,s,m,x);
    if(e)return e;
    StructureAnalysisInput v={i->B,f->ast.N,f->partition.NC,i->T,f->ast.count,f->partition.count,f->lex.count,f->ast.nodes,f->ast.desc,f->partition.rows,f->meta.terms,f->meta.spell};
    e=e17e_plan(rt,&v,&f->structure,&f->types,&f->literals,s,x,out);
    if(e)goto fail;
    E2Result*r=&out->storage;
    I B=i->B;
    const I*partition=f->partition.status;
    const U*meta=f->meta.status,*token=f->token.status,*ast=f->ast.status,*structure=f->structure.status,*layout=l->status,*signature=s->status;
    U*status=out->status;
    I*counts=(I*)out->plan.counts;
    RUN(ncc_e17c_plan_upstream,1,B,&partition,&meta,&token,&ast,&structure,&layout,&signature,&status);
    RUN(ncc_e17c_plan_counts,1,B,&status,&counts);
    if(r->error){
        e=r->error;
        release_expression_plan(rt,out);
        goto fail;
    }
    return 0;
    fail:e17e_expressions_release(rt,x);
    release_member_analysis(rt,m);
    release_function_signatures(rt,s);
    release_record_layout(rt,l);
    release_frontend_result(rt,f);
    return e;
}
