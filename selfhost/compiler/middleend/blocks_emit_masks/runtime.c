#include "structured.h"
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
int e17d_structured_plan(const E2Runtime*rt,const StructureAnalysisInput*i,const SyntaxStructure*s,const TypeAnalysis*t,const ScalarExpressionAnalysis*x,ExpressionPlan*out){
    if(!rt||!i||!s||!t||!x||!out||i->B<1||i->B>65535||i->N<1||i->N>1024||i->T<1||i->T>4000000||i->B*i->N>250000)return 1;
    memset(out,0,sizeof *out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T,E=4*N,one=1;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*terms=i->terms,*decl=s->decl,*reference=s->reference,*prior=s->prior,*types=t->types,*info=x->info,*expr=x->rows,*dfs=x->dfs;
    const U*expr_status=x->status;
    U z=0,*status=out->status=PTR(U,B);
I*counts=PTR(I,B*6),*meta=PTR(I,B*N),*fk=PTR(I,B*N),*vk=PTR(I,
        B*N),*sorted=PTR(I,B*2*E),*tmp=PTR(I,B*2*E),*ptmp=PTR(I,
        B*2*E),*fp=PTR(I,B*N),*varp=PTR(I,B*N),*fid=PTR(I,B*N),*vid=PTR(I,
        B*N),*vc=PTR(I,B*N),*vp=PTR(I,B*(N+1)),*ref=PTR(I,B*N),*flags=PTR(I,
        B*N),*local=PTR(I,B*N),*own=PTR(I,B*N),*q=PTR(I,B*N),*q2=PTR(I,
        B*N),*returns=PTR(I,B*N),*last=PTR(I,B*N),*rend=PTR(I,B*N),*value=PTR(I,
        B*N),*slots=PTR(I,B*E*6),*keys=PTR(I,B*E),*perm=PTR(I,B*E),*rank=PTR(I,
        B*E),*blocks=PTR(I,B*E*4),*vt=PTR(I,B*N),*origins=PTR(I,
        B*N),*ev=PTR(I,B*E*7),*args=PTR(I,B*E*32),*targets=PTR(I,
        B*E*2),*mem=PTR(I,B*E),*order=PTR(I,B*E),*edges=PTR(I,B*2*E*2),*ve=out->value_event=PTR(I,B*N);
    RUN(ncc_e2_fill_u,1,B,&one,&z,&status);
    fill(rt,r,B,6,0,counts);
    fill(rt,r,B,N,0,vc);
    fill(rt,r,B,N,0,returns);
    fill(rt,r,B,N,-1,last);
    fill(rt,r,B,N,-1,rend);
    fill(rt,r,B,2,-1,edges);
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
    RUN(ncc_e17c_plan_ref,N,B,&N,&ac,&nodes,&decl,&types,&reference,&info,&expr,&meta,&ref);
RUN(ncc_e17d_plan_masks,N,B,&N,&ac,&nodes,&decl,&types,
        &reference,&prior,&info,&expr,&dfs,&meta,&ref,&fid,&vid,
        &vp,&flags,&local,&own,&q,&returns,&last,&rend,&status);
    RUN(ncc_e17c_plan_gate,N>T?N:T,B,&N,&T,&tc,&terms,&counts,&returns,&last,&rend,&expr_status,&status);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&q,&q2);
        I*c=q;
        q=q2;
        q2=c;
    }
    RUN(ncc_e17c_plan_value,N,B,&N,&expr,&flags,&q,&own,&value);
    RUN(ncc_e17d_plan_slots,N,B,&N,&info,&expr,&types,&reference,&decl,&dfs,&flags,&local,&value,&slots,&keys,&counts);
    sort(rt,r,B,E,keys,sorted,perm,tmp,ptmp);
    RUN(ncc_e17c_plan_slot_inverse,E,B,&E,&perm,&rank);
I *bk=PTR(I,B*E),*bp=PTR(I,B*E),*br=PTR(I,B*E),*markers=PTR(I,
        B*3*N),*mp=PTR(I,B*3*N),*mk=PTR(I,B*3*N),*mv=PTR(I,B*3*N),*ek=PTR(I,
        B*2*E),*ep=PTR(I,B*2*E);
    RUN(ncc_e17d_block_keys,N,B,&N,&flags,&dfs,&bk,&counts);
    sort(rt,r,B,E,bk,sorted,bp,tmp,ptmp);
    RUN(ncc_e17c_plan_slot_inverse,E,B,&E,&bp,&br);
    RUN(ncc_e17d_markers,N,B,&N,&flags,&dfs,&info,&br,&markers,&mv);
    sort(rt,r,B,3*N,markers,mk,mp,tmp,ptmp);
    RUN(ncc_e17d_block_rows,E,B,&N,&counts,&bp,&fid,&decl,&blocks);
RUN(ncc_e17d_emit,E,B,&N,&counts,&fp,&varp,&fid,&decl,
        &types,&flags,&slots,&perm,&rank,&keys,&br,&mk,&mp,&mv,&blocks,
        &vt,&origins,&ev,&args,&targets,&mem,&order,&status);
    RUN(ncc_e17d_terminate,E,B,&E,&counts,&ev,&blocks);
    RUN(ncc_e17d_edge_keys,2*E,B,&E,&counts,&targets,&ek,&counts);
    sort(rt,r,B,2*E,ek,sorted,ep,tmp,ptmp);
    RUN(ncc_e17d_edges,2*E,B,&E,&counts,&ev,&targets,&ep,&edges,&blocks,&status);
    RUN(ncc_e17c_plan_value_event,N,B,&N,&value,&rank,&ve);
    RUN(ncc_e17d_counts,1,B,&status,&counts);
    out->plan=(E2Plan){
        B,E,N,N,E,2*E,1,16*N,32*N,33*E,4*(16*N+E),counts,blocks,vp,vt,ev,args,targets,mem,edges,order,origins};
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}

int e17d_front_plan(const E2Runtime*rt,const FrontendInput*i,FrontendResult*f,RecordLayoutAnalysis*l,FunctionSignatureAnalysis*s,ScalarExpressionAnalysis*x,ExpressionPlan*out){
    if(!rt||!i||!f||!l||!s||!x||!out)return 1;
    int e=e17c_front(rt,i,f,l,s,x);
    if(e)return e;
    StructureAnalysisInput v={i->B,f->ast.N,f->partition.NC,i->T,f->ast.count,f->partition.count,f->lex.count,f->ast.nodes,f->ast.desc,f->partition.rows,f->meta.terms,f->meta.spell};
    e=e17d_structured_plan(rt,&v,&f->structure,&f->types,x,out);
    if(e)goto fail;
    E2Result*r=&out->storage;
    I B=i->B;
    const I*partition=f->partition.status;
    const U*meta=f->meta.status,*token=f->token.status,*ast=f->ast.status,*structure=f->structure.status,*layout=l->status,*signature=s->status;
    U*status=out->status;
    I*counts=(I*)out->plan.counts;
    RUN(ncc_e17c_plan_upstream,1,B,&partition,&meta,&token,&ast,&structure,&layout,&signature,&status);
    RUN(ncc_e17d_counts,1,B,&status,&counts);
    if(r->error){
        e=r->error;
        release_expression_plan(rt,out);
        goto fail;
    }
    return 0;
    fail:release_scalar_expressions(rt,x);
    release_function_signatures(rt,s);
    release_record_layout(rt,l);
    release_frontend_result(rt,f);
    return e;
}
