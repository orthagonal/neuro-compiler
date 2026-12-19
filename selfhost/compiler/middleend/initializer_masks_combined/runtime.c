#include "combined.h"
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
int e17v_plan(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const TypeAnalysis*t,const LiteralAnalysis*l,const FunctionSignatureAnalysis*sig,
    const RecordLayoutAnalysis*layout,const MemberExpressionAnalysis*x,const StaticDataAnalysis*st,
    const ArrayAnalysis*mat,I S,const I*lex,const unsigned char*src,
    ExpressionPlan*out){
    if(!rt||!i||!s||!t||!l||!sig||!layout||!x||!out||i->B<1||i->B>65535||i->N<1||i->N>1024||i->T<1||i->T>4000000||i->B*i->N>250000)return 1;
    memset(out,0,sizeof *out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T,M=i->M,IC=64,E=11*N+6*IC,K=5*N,one=1;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*terms=i->terms,*decl=s->decl,*reference=s->reference,*prior=s->prior,*types=t->types,*info=x->info,*expr=x->rows,*member=x->member,*first=s->ast.first,*next=s->ast.next,*arrays=l->array,*lr=layout->rows,*desc=i->desc,*cst=i->cst,*signatures=sig->rows,*parameter_order=sig->parameter_order,*parameter_ptr=sig->parameter_ptr;
    const U*expr_status=x->status,*static_status=st->status;
    const I*glob=st->rows,*matrix=mat->rows,*mtab=mat->table,*msize=mat->size,*mcount=mat->count;
    U z=0,*status=out->status=PTR(U,B);
I*counts=PTR(I,B*6),*meta=PTR(I,B*N),*fk=PTR(I,B*N),*vk=PTR(I,
        B*N),*sorted=PTR(I,B*2*E),*tmp=PTR(I,B*2*E),*ptmp=PTR(I,
        B*2*E),*fp=PTR(I,B*N),*varp=PTR(I,B*N),*fid=PTR(I,B*N),*vid=PTR(I,
        B*N),*vc=PTR(I,B*N),*vp=PTR(I,B*(N+1)),*ref=PTR(I,B*N),*ctx=PTR(I,
        B*N),*flags=PTR(I,B*N),*local=PTR(I,B*N),*own=PTR(I,B*N),*q=PTR(I,
        B*(2*N+1)),*q2=PTR(I,B*(2*N+1)),*dist=PTR(I,B*(2*N+1)),*d2=PTR(I,
        B*(2*N+1)),*dfs=PTR(I,B*N*2),*f2=PTR(I,B*N),*n2=PTR(I,B*N),*store=PTR(I,
        B*N),*kids=PTR(I,B*2*N),*returns=PTR(I,B*N),*last=PTR(I,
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
    RUN(ncc_e17s_context_seed,N,B,&N,&ac,&nodes,&q);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&q,&q2);
        I*a=q;
        q=q2;
        q2=a;
    }
    RUN(ncc_e17s_context,N,B,&N,&ac,&nodes,&info,&q,&ctx);
    RUN(ncc_e17s_reorder,N,B,&N,&ac,&nodes,&info,&expr,&first,&next,&store,&f2,&n2,&kids);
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
    RUN(ncc_e17s_plan_decl,N,B,&N,&ac,&nodes,&decl,&dfs,&glob,&meta,&fk,&vk,&counts);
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
    RUN(ncc_e17s_ref,N,B,&N,&ac,&decl,&reference,&expr,&meta,&nodes,&info,&types,&lr,&ctx,&glob,&ref);
I*sep=PTR(I,B*N),*owner=PTR(I,B*N),*argc=PTR(I,B*N),*start=PTR(I,
        B*N),*ordinal=PTR(I,B*N),*cast=PTR(I,B*N*2),*aperm=PTR(I,
        B*N),*arank=PTR(I,B*N);
    fill(rt,r,B,N,0,argc);
    fill(rt,r,B,N,-1,start);
    RUN(ncc_e17i_call_seed,N,B,&N,&M,&ac,&nodes,&info,&desc,&cst,&sep,&q);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&q,&q2);
        I*c=q;
        q=q2;
        q2=c;
    }
    RUN(ncc_e17i_call_owner,N,B,&N,&ac,&nodes,&info,&reference,&dfs,&sep,&q,&owner,&fk);
    sort(rt,r,B,N,fk,sorted,aperm,tmp,ptmp);
    RUN(ncc_e17c_plan_slot_inverse,N,B,&N,&aperm,&arank);
    RUN(ncc_e17i_call_count,N,B,&N,&sep,&owner,&aperm,&argc,&start);
RUN(ncc_e17n_call_check,N,B,&N,&sep,&owner,&arank,&start,
        &argc,&info,&expr,&types,&reference,&signatures,&parameter_order,
        &parameter_ptr,&ordinal,&cast,&status);
    I*strip=PTR(I,B*N),*target=PTR(I,B*N),*stored=PTR(I,B*N),*addr=PTR(I,B*N),*addr_ref=PTR(I,B*N);
    fill(rt,r,B,N,0,addr_ref);
    RUN(ncc_e17q_strip,N,B,&N,&ac,&info,&strip);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&strip,&q2);
        I*c=strip;
        strip=q2;
        q2=c;
    }
    RUN(ncc_e17q_addr_keys,N,B,&N,&T,&ac,&info,&decl,&reference,&strip,&fk,&target);
    sort(rt,r,B,N,fk,sorted,arank,tmp,ptmp);
    RUN(ncc_e17q_storage_join,N,B,&N,&T,&meta,&decl,&types,&arrays,&lr,&sorted,&stored,&status);
    RUN(ncc_e17s_addr_refs,N,B,&N,&target,&reference,&decl,&types,&lr,&arrays,&stored,&glob,&addr,&addr_ref);
    I*ic=PTR(I,B*N),*icp=PTR(I,B*(N+1)),*initowners=PTR(I,B*IC*2);
    RUN(ncc_e17v_init_counts,N,B,&N,&meta,&info,&types,&arrays,&lr,&matrix,&ic);
I *fc=PTR(I,B*N),*un=PTR(I,B*N),*limit=PTR(I,B*N),*afp=PTR(I,
        B*(N+1)),*afperm=PTR(I,B*N),*afrank=PTR(I,B*N),*leafcount=PTR(I,
        B*N),*leafok=PTR(I,B*N),*sum=PTR(I,B*N),*bad=PTR(I,B*N),*aprefix=PTR(I,
        B*(N+1)),*general=PTR(I,B*N),*shape=PTR(I,B*N*3),*shape2=PTR(I,
        B*N*3),*aggbrace=PTR(I,B*N),*aggleaf=PTR(I,B*N);
    const I*fields=layout->fields,*tags=t->tags,*arity=s->ast.arity,*trank=s->ast.rank,*inv=s->ast.sorted;
    fill(rt,r,B,N,0,fc);
    fill(rt,r,B,N,0,un);
    RUN(ncc_e17q_agg_keys,N,B,&N,&M,&ac,&nodes,&desc,&cst,&tags,&fields,&fk,&fc,&un);
    sort(rt,r,B,N,fk,sorted,afperm,tmp,ptmp);
    RUN(ncc_e17c_plan_slot_inverse,N,B,&N,&afperm,&afrank);
    RUN(ncc_e17q_agg_limit,N,B,&N,&fc,&un,&limit);
    I *aa=fc,*ab=tmp;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&aa,&ab);
        I*c=aa;
        aa=ab;
        ab=c;
    }
    RUN(ncc_e2_exclusive,N+1,B,&N,&aa,&afp);
    fill(rt,r,B,N,0,leafcount);
    fill(rt,r,B,N,0,leafok);
    for(int round=0;round<8;round++){
        fill(rt,r,B,N,0,sum);
        fill(rt,r,B,N,0,bad);
        RUN(ncc_e17q_agg_reduce,N,B,&N,&fields,&types,&arrays,&lr,&afp,&afrank,&limit,&leafcount,&leafok,&sum,&bad);
        RUN(ncc_e17q_agg_finish,N,B,&N,&lr,&sum,&bad,&leafcount,&leafok);
    }
    RUN(ncc_e17q_agg_weights,N,B,&N,&fields,&types,&arrays,&afp,&afperm,&limit,&leafcount,&fk);
    aa=fk;
    ab=tmp;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&aa,&ab);
        I*c=aa;
        aa=ab;
        ab=c;
    }
    RUN(ncc_e2_exclusive,N+1,B,&N,&aa,&aprefix);
    RUN(ncc_e17q_agg_candidate,N,B,&N,&meta,&info,&types,&arrays,&lr,&leafcount,&leafok,&general,&ic);
    RUN(ncc_e17q_agg_seed,N,B,&N,&ac,&nodes,&first,&arrays,&general,&shape);
    for(int round=0;round<9;round++){
        RUN(ncc_e17q_agg_step,N,B,&N,&T,&S,&ac,&nodes,&first,&arity,&trank,&types,&arrays,&afp,&afperm,&limit,&lex,&src,&shape,&shape2);
        I*c=shape;
        shape=shape2;
        shape2=c;
    }
    RUN(ncc_e17q_agg_check,N,B,&N,&ac,&nodes,&arity,&types,&arrays,&limit,&expr,&shape,&aggbrace,&aggleaf,&status);
    copy(rt,r,sorted,ic,(size_t)B*N*8);
    I*ia=sorted,*ib=tmp;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&ia,&ib);
        I*c=ia;
        ia=ib;
        ib=c;
    }
    RUN(ncc_e2_exclusive,N+1,B,&N,&ia,&icp);
    const I*cc=i->cc;
    const I*literal=l->literal;
    I*has=0;
    RUN(ncc_e17q_designator,M,B,&M,&cc,&cst,&status,&N,&T,&ac,&nodes,&desc,&arrays,&ic,&general,&matrix,&terms,&literal,&has);
RUN(ncc_e17v_plan_masks,N,B,&N,&ac,&nodes,&decl,&types,
        &reference,&prior,&arrays,&lr,&member,&ctx,&signatures,&info,
        &expr,&dfs,&meta,&ref,&fid,&vid,&vp,&store,&kids,&argc,&sep,
        &owner,&stored,&addr,&addr_ref,&ic,&aggbrace,&shape,&glob,
        &matrix,&mtab,&msize,&mcount,&flags,&local,&own,&q,&returns,
        &last,&rend,&status);
    I spw=T+1,*marks=PTR(I,B*spw),*cover=PTR(I,B*spw);
    fill(rt,r,B,spw,0,marks);
    RUN(ncc_e17s_spec_marks,N,B,&N,&M,&T,&signatures,&glob,&decl,&cst,&marks);
    for(I j=1;j<spw;j*=2){
        RUN(ncc_e2_scan,spw,B,&spw,&j,&mode,&marks,&cover);
        I*c=marks;
        marks=cover;
        cover=c;
    }
    RUN(ncc_e17s_gate,N>T?N:T,B,&N,&T,&tc,&terms,&counts,&returns,&last,&rend,&expr_status,&static_status,&marks,&status);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&q,&q2);
        I*c=q;
        q=q2;
        q2=c;
    }
    RUN(ncc_e17c_plan_value,N,B,&N,&expr,&flags,&q,&own,&value);
RUN(ncc_e17u_slots,N,B,&N,&E,&info,&expr,&types,&reference,
        &decl,&dfs,&flags,&local,&value,&kids,&signatures,&arrays,
        &lr,&member,&glob,&matrix,&msize,&slots,&keys,&counts);
    RUN(ncc_e17q_cast_slot,N,B,&N,&E,&cast,&ordinal,&dfs,&value,&slots,&keys,&counts,&status);
RUN(ncc_e17v_aux,IC,B,&N,&E,&IC,&icp,&nodes,&info,&types,
        &expr,&first,&trank,&inv,&dfs,&value,&general,&arrays,&lr,
        &leafcount,&afp,&aprefix,&afperm,&shape,&aggleaf,&matrix,
        &initowners,&slots,&keys,&counts,&status,&M,&T,&desc,&cst,
        &terms,&literal,&next,&has);
    sort(rt,r,B,E,keys,sorted,perm,tmp,ptmp);
    RUN(ncc_e17c_plan_slot_inverse,E,B,&E,&perm,&rank);
I *bk=PTR(I,B*K),*bp=PTR(I,B*K),*br=PTR(I,B*K),*markers=PTR(I,
        B*4*N),*mp=PTR(I,B*4*N),*mk=PTR(I,B*4*N),*mv=PTR(I,B*4*N),*ek=PTR(I,
        B*2*E),*ep=PTR(I,B*2*E);
    RUN(ncc_e17i_block_keys,N,B,&N,&flags,&dfs,&info,&decl,&fid,&bk,&counts);
    sort(rt,r,B,K,bk,sorted,bp,tmp,ptmp);
    RUN(ncc_e17c_plan_slot_inverse,K,B,&K,&bp,&br);
    RUN(ncc_e17i_markers,N,B,&N,&flags,&dfs,&info,&kids,&br,&markers,&mv);
    sort(rt,r,B,4*N,markers,mk,mp,tmp,ptmp);
    RUN(ncc_e17i_block_rows,K,B,&N,&counts,&bp,&fid,&decl,&blocks);
RUN(ncc_e17s_emit,2*E,B,&N,&E,&IC,&initowners,&counts,
        &fp,&varp,&fid,&decl,&types,&flags,&slots,&perm,&rank,&keys,
        &br,&mk,&mp,&mv,&blocks,&vt,&origins,&ev,&args,&targets,
        &mem,&order,&edges,&status);
    RUN(ncc_e17q_call_scatter,N,B,&N,&E,&owner,&ordinal,&cast,&flags,&value,&slots,&rank,&ev,&args,&status);
    RUN(ncc_e17i_terminate,E,B,&E,&K,&counts,&ev,&blocks);
    RUN(ncc_e17i_edge_keys,2*E,B,&E,&counts,&targets,&ek,&counts);
    sort(rt,r,B,2*E,ek,sorted,ep,tmp,ptmp);
    RUN(ncc_e17i_edges,2*E,B,&E,&K,&counts,&ev,&targets,&ep,&edges,&blocks,&status);
    RUN(ncc_e17q_value_event,N,B,&N,&E,&value,&rank,&ve);
    RUN(ncc_e17i_counts,1,B,&status,&counts);
    out->plan=(E2Plan){
        B,K,N,N,E,2*E,1,16*N,32*N,33*E,4*(16*N+E),counts,blocks,vp,vt,ev,args,targets,mem,edges,order,origins};
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}

static int e17v_expressions(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const TypeAnalysis*t,const LiteralAnalysis*l,const MemberAnalysis*m,
    const ArrayAnalysis*mat,int rounds,MemberExpressionAnalysis*out){
    if(!rt||!i||!s||!t||!l||!m||!out||i->B<1||i->B>65535||i->N<1||i->N>1000000||i->T<1||i->T>4000000||i->B*i->N>4000000||rounds<1||rounds>256)return 1;
    memset(out,0,sizeof *out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T,one=1;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*terms=i->terms,*first=s->ast.first,*next=s->ast.next,*arity=s->ast.arity,*types=t->types,*refs=t->refs,*reference=s->reference,*arrays=l->array,*literal=l->literal,*index=m->index,*keys=m->keys,*order=m->order,*unique=m->unique;
    const I*matrix=mat->rows,*mtab=mat->table,*msize=mat->size,*mcount=mat->count;
I*info=out->info=PTR(I,B*N*14),*rows=out->rows=PTR(I,
        B*N*8),*member=out->member=PTR(I,B*N*2),*q=PTR(I,B*N),*q2=PTR(I,
        B*N),*ty=PTR(I,B*N),*alt=PTR(I,B*N),*zero=PTR(I,B*N),*base=PTR(I,
        B*N),*arrow=PTR(I,B*N);
    U*status=out->status=PTR(U,B),*scratch=PTR(U,B);
    U z=0;
    RUN(ncc_e2_fill_u,1,B,&one,&z,&status);
    RUN(ncc_e2_fill_u,1,B,&one,&z,&scratch);
    RUN(ncc_e17c_seed,N,B,&N,&T,&ac,&nodes,&terms,&first,&next,&arity,&types,&refs,&reference,&arrays,&literal,&info,&q,&ty);
    RUN(ncc_e17u_pointer_seed,N,B,&N,&nodes,&types,&refs,&reference,&arrays,&matrix,&info,&ty,&status);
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
        RUN(ncc_e17u_matrix_step,N,B,&N,&info,&ty,&mtab,&msize,&mcount,&alt);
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
int e17v_front_plan(const E2Runtime*rt,const FrontendInput*i,
    FrontendResult*f,RecordLayoutAnalysis*l,FunctionSignatureAnalysis*s,MemberAnalysis*m,
    MemberExpressionAnalysis*x,StaticDataAnalysis*st,I DC,ExpressionPlan*out){
    if(!rt||!i||!f||!l||!s||!m||!x||!out)return 1;
    int e=analyze_frontend_signatures(rt,i,f,l,s);
    if(e)return e;
    StructureAnalysisInput v={i->B,f->ast.N,f->partition.NC,i->T,f->ast.count,f->partition.count,f->lex.count,f->ast.nodes,f->ast.desc,f->partition.rows,f->meta.terms,f->meta.spell};
    ArrayAnalysis mat={0};
    e=analyze_arrays(rt,&v,&f->structure,&f->literals,&f->types,l,&mat);
    if(e)goto fail_base;
    e=analyze_members(rt,&v,&f->structure,&f->types,&f->literals,l,m);
    if(e)goto fail_mat;
    {E2Result*r=&m->storage;
        I N=v.N,B=v.B;
        const I*matrix=mat.rows,*layout=l->rows,*fields=l->fields,*types=f->types.types;
        I*index=m->index;
        RUN(ncc_e17u_member_matrix,N,B,&N,&matrix,&layout,&fields,&types,&index);
        if(r->error){
            e=r->error;
            goto fail_member;
        }}
    e=e17v_expressions(rt,&v,&f->structure,&f->types,&f->literals,m,&mat,64,x);
    if(e)goto fail_member;
    e=analyze_static_data(rt,&v,&f->structure,&f->literals,&f->types,l,DC,st);
    if(e)goto fail;
    e=e17v_plan(rt,&v,&f->structure,&f->types,&f->literals,s,l,x,st,&mat,i->N,f->lex.rows,i->source,out);
    if(e){
        release_static_data_analysis(rt,st);
        goto fail;
    }
    release_array_analysis(rt,&mat);
    memset(&mat,0,sizeof mat);
    E2Result*r=&out->storage;
    I B=i->B;
    const I*partition=f->partition.status;
    const U*meta=f->meta.status,*token=f->token.status,*ast=f->ast.status,*structure=f->structure.status,*layout=l->status,*signature=s->status;
    U*status=out->status;
    I*counts=(I*)out->plan.counts;
    RUN(ncc_e17c_plan_upstream,1,B,&partition,&meta,&token,&ast,&structure,&layout,&signature,&status);
    RUN(ncc_e17i_counts,1,B,&status,&counts);
    if(r->error){
        e=r->error;
        release_expression_plan(rt,out);
        release_static_data_analysis(rt,st);
        goto fail;
    }
    return 0;
    fail:e17e_expressions_release(rt,x);
    fail_member:release_member_analysis(rt,m);
    fail_mat:release_array_analysis(rt,&mat);
    fail_base:release_function_signatures(rt,s);
    release_record_layout(rt,l);
    release_frontend_result(rt,f);
    return e;
}
