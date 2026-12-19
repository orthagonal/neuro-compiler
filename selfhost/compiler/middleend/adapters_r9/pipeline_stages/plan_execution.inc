int e2_plan_release(const E2Runtime*rt,E2FinalSSA*s){
    return e2_release(rt,&s->storage);
}
/* Reuse the already translated E37 graph_closure.py contract. This owner
 * is sized by physical graph capacities, never by a downloaded device count. */
typedef struct {I *input,*src,*dst,*gate;
    DependencyClosure closure;
}
E15Chain;
static E15Chain allocate_dependency_closure(const E2Runtime*rt,E2Result*r,I N,I Q){
    E15Chain w={0};
    w.input=PTR(I,N);
    w.src=PTR(I,Q);
    w.dst=PTR(I,Q);
    w.gate=PTR(I,Q);
    w.closure.degree=PTR(I,N);
    w.closure.sole=PTR(I,N);
    for(int j=0;j<2;j++){
        w.closure.parent[j]=PTR(I,N);
        w.closure.seed[j]=PTR(I,N);
    }
    w.closure.status=PTR(U,1);
    return w;
}
static void run_dependency_closure(const E2Runtime*rt,E2Result*r,E15Chain*w,I kind,I N,I Q,I G,I P,I D,I DN,
    const I*counts,const I*edges,const I*pp,const I*phi,const I*dp,const I*ds,const I*dd,const unsigned char*active,U*flags,U*err,int rounds){
    if(r->error)return;
    RUN(ncc_e15_chain_seed,N,1,&N,&flags,&err,&w->input);
    RUN(ncc_e15_chain_edges,Q,1,&kind,&N,&Q,&G,&P,&D,&DN,&counts,&edges,&pp,&phi,&dp,&ds,&dd,&active,&err,&w->src,&w->dst,&w->gate);
    const I*out=NULL;
    if(!r->error)r->error=build_dependency_closure(rt,N,Q,w->input,w->src,w->dst,w->gate,rounds,&w->closure,&out);
    U bit=kind==0?4:kind==1?32:256;
    RUN(ncc_e15_chain_publish,N,1,&N,&bit,&out,&w->closure.status,&flags,&err);
}
static int execute_plan(const E2Runtime*rt,const E2Plan*p,int rr,int ur,int lr,E2FinalSSA*s,int packed_deps){
    if(!rt||!p||!s||!p->counts||!p->blocks||!p->vp||!p->vt||!p->ev||!p->args||!p->targets||!p->mem||!p->order||!p->origins||rr<1||ur<1||lr<1||rr>4096||ur>4096||lr>1000000)return 1;
    I B=p->B,K=p->K,F=p->F,V=p->V,E=p->E,G=p->G,A=p->A,LC=p->LC,P=p->P,D=p->D,O=p->O;
    if(B<1||B>65535||K<1||K>4096||F<1||F>1000000||V<1||V>1000000||E<1||E>1000000||G<0||G>1000000||A<1||A>1000000||LC<1||LC>1000000||P<0||P>1000000||D<0||D>33000000||O<1||(G&&!p->edges))return 1;
    if(rt->chain_ssa&&B!=1)return 1;
    I C=LC+E,DN=packed_deps?E:33*E,L=DN;
    if(K>L)L=K;
    if(G>L)L=G;
    if(F>L)L=F;
    if(B*L>33000000||B*C>1000000)return 1;
    memset(s,0,sizeof *s);
    E2Result*r=&s->storage;
    const I *c=p->counts,*blocks=p->blocks,*vp=p->vp,*vt=p->vt,*ev=p->ev,*args=p->args,*targets=p->targets,*mem=p->mem,*edges=p->edges,*order=p->order,*origins=p->origins;
    I *widths=PTR(I,B*K),*seen=PTR(I,B*E),*lp=s->lp=PTR(I,B*(K+1)),*ep=PTR(I,B*(G+1)),*pp=PTR(I,B*(G+1)),*dp=PTR(I,B*(DN+1));
    U*err=PTR(U,B);
    U*reach=PTR(U,B*K),*altreach=PTR(U,B*K),*accepted=PTR(U,B*A);
    I *tmp=PTR(I,B*L),*ptmp=PTR(I,B*L),*scanout=PTR(I,B*L),*scanbuf=PTR(I,B*L);
    I max=K;
    if(F>max)max=F;
    if(E>max)max=E;
    if(G>max)max=G;
    fill_u(rt,r,B,1,0,err);
    fill(rt,r,B,E,0,seen);
    fill(rt,r,B,K,0,widths);
    fill_u(rt,r,B,K,0,reach);
    fill_u(rt,r,B,A,0,accepted);
    RUN(ncc_e2_ssa_validate,max,B,&K,&F,&V,&E,&G,&A,&c,&blocks,&vp,&vt,&ev,&args,&targets,&mem,&edges,&order,&seen,&widths,&err);
    exclusive(rt,r,B,K,widths,lp,scanout,scanbuf);
    RUN(ncc_e2_ssa_init,K>A?K:A,B,&K,&A,&LC,&E,&c,&blocks,&lp,&reach,&accepted,&err);
    E15Chain chain={0};
    if(rt->chain_ssa){
        I Q=D+P;
        if(G>Q)Q=G;
        chain=allocate_dependency_closure(rt,r,C>K?C:K,Q);
    }
    U *old=reach,*next=altreach;
    if(rt->chain_ssa)run_dependency_closure(rt,r,&chain,0,K,G,G,P,D,DN,c,edges,NULL,NULL,NULL,NULL,NULL,NULL,reach,err,rr<K?rr:(int)K);
    else {
        for(int i=0;i<rr&&i<K;i++){
            copy(rt,r,next,old,(size_t)B*K*4);
            RUN(ncc_e2_ssa_reach,G,B,&K,&G,&c,&edges,&old,&next,&err);
            U*t=old;
            old=next;
            next=t;
        }
        if(old!=reach)copy(rt,r,reach,old,(size_t)B*K*4);
    }
    I *good=PTR(I,B*G),*pred=PTR(I,B*K),*lastpred=PTR(I,B*K),*packed=PTR(I,B*G*2),*pw=PTR(I,B*G);
    fill(rt,r,B,G,0,good);
    fill(rt,r,B,G,0,pw);
    fill(rt,r,B,K,0,pred);
    fill(rt,r,B,K,-1,lastpred);
    RUN(ncc_e2_ssa_edges,K>G?K:G,B,&K,&G,&A,&c,&blocks,&edges,&reach,&good,&pred,&lastpred,&accepted,&err);
    exclusive(rt,r,B,G,good,ep,scanout,scanbuf);
    RUN(ncc_e2_ssa_edgepack,G,B,&K,&G,&edges,&good,&ep,&lp,&pred,&packed,&pw,&err);
    exclusive(rt,r,B,G,pw,pp,scanout,scanbuf);
    I *keys=PTR(I,B*E),*sorted=PTR(I,B*(E>F?E:F)),*perm=PTR(I,
        B*(E>F?E:F)),*wr=PTR(I,B*E),*prefix=PTR(I,B*E),*last=PTR(I,
        B*LC),*previous=PTR(I,B*E);
    fill(rt,r,B,E,LC,keys);
    fill(rt,r,B,LC,-1,last);
    RUN(ncc_e2_ssa_keys,E,B,&K,&E,&LC,&c,&lp,&ev,&keys,&last,&err);
    sort(rt,r,B,E,keys,sorted,perm,tmp,ptmp);
    RUN(ncc_e2_ssa_writer_rank,E,B,&E,&c,&ev,&perm,&wr,&err);
    scan(rt,r,B,E,1,wr,prefix,scanbuf);
    RUN(ncc_e2_ssa_last,LC>E?LC:E,B,&E,&K,&LC,&lp,&keys,&perm,&prefix,&last,&previous,&err);
    I *rows=PTR(I,B*C*7),*rep=s->rep=PTR(I,B*C),*altrep=PTR(I,B*C);
    RUN(ncc_e2_ssa_rows,C,B,&K,&F,&V,&E,&G,&LC,&c,&blocks,&vp,&vt,&ev,&args,&lp,&pred,&lastpred,&edges,&last,&previous,&rows,&rep,&err);
    I *a=rep,*b=altrep;
    for(I step=1;step<=C;step*=2){
        RUN(ncc_e2_ssa_jump,C,B,&C,&a,&b,&err);
        I*t=a;
        a=b;
        b=t;
    }
    if(a!=rep)copy(rt,r,rep,a,(size_t)B*C*8);
    RUN(ncc_e2_ssa_alias_check,C,B,&C,&rep,&err);
    I *phi=PTR(I,B*P*3),*oa=PTR(I,B*C*32),*ot=PTR(I,B*C*2),*om=PTR(I,B*C),*oo=PTR(I,B*E),*call=PTR(I,B*C);
    unsigned char *active=s->active=PTR(unsigned char,B*C),*outlive=PTR(unsigned char,
        B*C),*outreach=s->reach=PTR(unsigned char,B*K),*outaccepted=s->accepted=PTR(unsigned char,B*A);
    RUN(ncc_e2_ssa_phi,P?P:1,B,&K,&E,&G,&LC,&P,&edges,&lp,&pp,&last,&rep,&phi,&err);
    RUN(ncc_e2_ssa_operands,C,B,&K,&E,&LC,&c,&lp,&args,&targets,&mem,&order,&rep,&oa,&ot,&om,&oo,&err);
    U *flags=PTR(U,B*C),*alt=PTR(U,B*C);
    fill_u(rt,r,B,C,0,flags);
    RUN(ncc_e2_ssa_undef_seed,C,B,&C,&K,&E,&c,&lp,&rows,&rep,&flags,&err);
    int reverse=0;
    old=flags;
    next=alt;
    if(rt->chain_ssa)run_dependency_closure(rt,r,&chain,1,C,P,G,P,D,DN,c,edges,pp,phi,NULL,NULL,NULL,NULL,flags,err,ur<=LC?ur:(int)(LC+1));
    else for(int i=0;i<ur&&i<=LC&&P;i++){
        copy(rt,r,next,old,(size_t)B*C*4);
        RUN(ncc_e2_ssa_phi_closure,P,B,&C,&P,&G,&pp,&phi,&old,&next,&active,&reverse,&err);
        U*t=old;
        old=next;
        next=t;
    }
    RUN(ncc_e2_ssa_undef_check,P>E?P:E,B,&C,&P,&G,&K,&E,&A,&c,&lp,&pp,&phi,&ev,&blocks,&reach,&rep,&old,&accepted,&err);
    I *origin_keys=PTR(I,B*F);
    RUN(ncc_e2_ssa_origin_keys,F,B,&F,&c,&origins,&origin_keys);
    sort(rt,r,B,F,origin_keys,sorted,perm,tmp,ptmp);
    fill_u(rt,r,B,C,0,flags);
    RUN(ncc_e2_ssa_active,C,B,&C,&K,&E,&F,&A,&c,&lp,&rows,&rep,&blocks,&reach,&accepted,&sorted,&perm,&call,&active,&flags,&err);
    I *depflags=PTR(I,B*DN),*ds=PTR(I,B*D),*dd=PTR(I,B*D);
    if(packed_deps){
        I *masks=PTR(I,B*E);
        RUN(ncc_e17as_ssa_masks,E,B,&C,&K,&E,&c,&lp,&oa,&om,&active,&masks,&depflags,&err);
        exclusive(rt,r,B,E,depflags,dp,scanout,scanbuf);
        RUN(ncc_e17as_ssa_pack,D?D:1,B,&C,&K,&E,&D,&lp,&oa,&om,&masks,&dp,&ds,&dd,&err);
    }
    else{
        fill(rt,r,B,DN,0,depflags);
        RUN(ncc_e2_ssa_depflags,DN,B,&C,&K,&E,&c,&lp,&oa,&om,&active,&depflags,&err);
        exclusive(rt,r,B,DN,depflags,dp,scanout,scanbuf);
        RUN(ncc_e2_ssa_deppack,DN,B,&C,&K,&E,&D,&lp,&oa,&om,&depflags,&dp,&ds,&dd,&err);
    }
    reverse=1;
    old=flags;
    next=alt;
    if(rt->chain_ssa)run_dependency_closure(rt,r,&chain,2,C,D+P,G,P,D,DN,c,edges,pp,phi,dp,ds,dd,active,flags,err,lr<C?lr:(int)C);
    else for(int i=0;i<lr&&i<C;i++){
        copy(rt,r,next,old,(size_t)B*C*4);
        if(packed_deps){
            RUN(ncc_e17as_ssa_closure,D,B,&C,&E,&D,&dp,&ds,&dd,&old,&next,&err);
        }else{
            RUN(ncc_e2_ssa_depclosure,D,B,&C,&E,&D,&dp,&ds,&dd,&old,&next,&err);
        }
        RUN(ncc_e2_ssa_phi_closure,P,B,&C,&P,&G,&pp,&phi,&old,&next,&active,&reverse,&err);
        U*t=old;
        old=next;
        next=t;
    }
    I *counts=PTR(I,B*8);
    fill(rt,r,B,8,0,counts);
    max=C;
    if(P>max)max=P;
    if(D>max)max=D;
    if(K>max)max=K;
    if(A>max)max=A;
    if(packed_deps){
        RUN(ncc_e17as_ssa_finish,max,B,&C,&K,&E,&G,&P,&A,
            &D,&c,&lp,&pp,&ep,&dp,&phi,&rows,&oa,&om,&ds,&dd,&reach,
            &accepted,&old,&outlive,&outreach,&outaccepted,&counts,&err);
    }else{
        RUN(ncc_e2_ssa_finish,max,B,&C,&K,&E,&G,&P,&A,&D,
            &c,&lp,&pp,&ep,&dp,&phi,&rows,&oa,&om,&ds,&dd,&reach,&accepted,
            &old,&outlive,&outreach,&outaccepted,&counts,&err);
    }
    E2SSA *z=&s->ssa;
    z->B=B;
    z->C=C;
    z->E=E;
    z->K=K;
    z->F=F;
    z->G=G;
    z->P=P;
    z->O=O;
    z->counts=counts;
    z->rows=rows;
    z->args=oa;
    z->targets=ot;
    z->mem=om;
    z->call=call;
    z->order=oo;
    z->edges=packed;
    z->blocks=blocks;
    z->phi=phi;
    z->live=outlive;
    z->producer=err;
    if(r->error){
        int e=r->error;
        e2_plan_release(rt,s);
        return e;
    }
    return 0;
}
int e2_plan_run(const E2Runtime*rt,const E2Plan*p,int rr,int ur,int lr,E2FinalSSA*s){
    return execute_plan(rt,p,rr,ur,lr,s,0);
}
int e15_plan_run_packed(const E2Runtime*rt,const E2Plan*p,int rr,int ur,int lr,E2FinalSSA*s){
    return execute_plan(rt,p,rr,ur,lr,s,1);
}

int e2_compile_release(const E2Runtime*rt,E2Compilation*c){
    int rc=0,x;
    if(c->completed>=5){
        x=e2_object_release(rt,&c->object);
        if(!rc)rc=x;
    }
    if(c->completed>=4){
        x=e2_machine_release(rt,&c->machine);
        if(!rc)rc=x;
    }
    if(c->completed>=3){
        x=e2_symbols_release(rt,&c->symbols);
        if(!rc)rc=x;
    }
    if(c->completed>=2){
        x=e2_release(rt,&c->allocated);
        if(!rc)rc=x;
    }
    if(c->completed>=1){
        x=e2_plan_release(rt,&c->final);
        if(!rc)rc=x;
    }
    c->completed=0;
    return rc;
}
int e2_compile_plan(const E2Runtime*rt,const E2Plan*p,const E2SymbolInput*in,I n,I m,I text,I obj,E2Compilation*c){
    if(!c)return 1;
    memset(c,0,sizeof *c);
    int rc=e2_plan_run(rt,p,256,128,128,&c->final);
    if(rc)return rc;
    c->completed=1;
    const E2SSA*s=&c->final.ssa;
    rc=e2_run(rt,s,8,&c->allocated);
    if(rc)goto fail;
    c->completed=2;
    rc=e2_symbols_run(rt,s,&c->allocated,in,n,&c->symbols);
    if(rc)goto fail;
    c->completed=3;
    E2MachineSymbols sy={c->symbols.refs,c->symbols.fnmap,c->symbols.valid,c->symbols.status};
    rc=e2_machine_run(rt,s,&c->allocated,&sy,n,m,text,16,&c->machine);
    if(rc)goto fail;
    c->completed=4;
    rc=e2_object_run(rt,&c->machine,&c->symbols,in,obj,&c->object);
    if(rc)goto fail;
    c->completed=5;
    return 0;
    fail:e2_compile_release(rt,c);
    return rc;
}

/* Same native schedule, with the two literal learned passes at their original boundaries. */
int compile_plan_with_backend_rewrites(const E2Runtime*rt,const E2Plan*p,const E2SymbolInput*in,I n,I m,I text,I obj,const BackendOptimizationAssets*a,E2Compilation*c){
    if(!c||!a||!a->ssa_program||!a->mir_program||!a->mir_drop||(!a->lookup&&!a->weights))return 1;
    memset(c,0,sizeof*c);
    int rc=e2_plan_run(rt,p,256,128,128,&c->final);
    if(rc)return rc;
    c->completed=1;
    SSARewriteResult rewritten;
    rc=rewrite_ssa_branch_conditions(rt,&c->final.ssa,a->weights,a->ssa_program,a->lookup,&rewritten);
    if(rc)goto fail;
    E2SSA*s=&c->final.ssa;
    rc=rt->copy(rt->user,(void*)s->args,rewritten.ssa.args,(size_t)s->B*s->C*32*8);
    if(!rc)rc=rt->copy(rt->user,(void*)s->live,rewritten.ssa.live,(size_t)s->B*s->C);
    {int x=release_ssa_rewrite(rt,&rewritten);
        if(!rc)rc=x;
    }
    if(rc)goto fail;
    rc=e6_run_internal(rt,s,8,&c->allocated,a,0,NULL,NULL,NULL,NULL);
    if(rc)goto fail;
    c->completed=2;
    rc=e2_symbols_run(rt,s,&c->allocated,in,n,&c->symbols);
    if(rc)goto fail;
    c->completed=3;
    E2MachineSymbols sy={c->symbols.refs,c->symbols.fnmap,c->symbols.valid,c->symbols.status};
    rc=e2_machine_run(rt,s,&c->allocated,&sy,n,m,text,16,&c->machine);
    if(rc)goto fail;
    c->completed=4;
    rc=e2_object_run(rt,&c->machine,&c->symbols,in,obj,&c->object);
    if(rc)goto fail;
    c->completed=5;
    return 0;
    fail:e2_compile_release(rt,c);
    return rc;
}

#include "compiler/middleend/inlining_tiles/runtime.h"
#include "compiler/middleend/adapters_r9/runtime.h"
int e12_compile_plan(const E2Runtime*rt,const E2Runtime*region,
    const E2Runtime*r19,const E2Plan*p,const E2SymbolInput*in,
    I n,I m,I text,I obj,const BackendOptimizationAssets*a,RegionalCandidates*cand,
    InlineTileWorkspace*inline_work,int tile,I tiles,E2Compilation*c){
    if(!c||!p||p->B!=1||!region||!r19||!cand||!inline_work||!a||!a->ssa_program||!a->mir_program||!a->mir_drop||(!a->lookup&&!a->weights))return 1;
    memset(c,0,sizeof*c);
    int rc=e2_plan_run(rt,p,256,128,128,&c->final);
    if(rc)return rc;
    c->completed=1;
    SSARewriteResult rewritten;
    rc=rewrite_ssa_branch_conditions(rt,&c->final.ssa,a->weights,a->ssa_program,a->lookup,&rewritten);
    if(rc)goto fail;
    E2SSA*s=&c->final.ssa;
    rc=rt->copy(rt->user,(void*)s->args,rewritten.ssa.args,(size_t)s->B*s->C*32*8);
    if(!rc)rc=rt->copy(rt->user,(void*)s->live,rewritten.ssa.live,(size_t)s->B*s->C);
    {int x=release_ssa_rewrite(rt,&rewritten);
        if(!rc)rc=x;
    }
    if(rc)goto fail;
    rc=e6_run_internal(rt,s,8,&c->allocated,a,0,NULL,NULL,NULL,NULL);
    if(rc)goto fail;
    c->completed=2;
    rc=e2_symbols_run(rt,s,&c->allocated,in,n,&c->symbols);
    if(rc)goto fail;
    c->completed=3;
    E2MachineSymbols sy={c->symbols.refs,c->symbols.fnmap,c->symbols.valid,c->symbols.status};
    rc=discover_regional_candidates(region,s,cand);
    if(rc)goto fail;
    rc=e12_prepare_tiles(rt,region,r19,3*s->C,cand,tile,tiles,inline_work);
    if(rc)goto fail;
    rc=e12_machine_run(rt,s,&c->allocated,&sy,n,m,text,16,cand,inline_work,&c->machine);
    if(rc)goto fail;
    c->completed=4;
    rc=e2_object_run(rt,&c->machine,&c->symbols,in,obj,&c->object);
    if(rc)goto fail;
    c->completed=5;
    return 0;
    fail:e2_compile_release(rt,c);
    return rc;
}
