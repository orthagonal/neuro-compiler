static void *clone_device_buffer(const E2Runtime*rt,E2Result*r,const unsigned*status,const void*src,size_t n){
    if(r->error)return NULL;
    if(n>(size_t)INT_MAX*8u||(n&&!src)){
        r->error=1;
        return NULL;
    }
    unsigned char *dst=reserve(rt,r,n,1);
    if(r->error||!n)return dst;
    I bytes=(I)n;
    void*args[]={&bytes,&status,&src,&dst};
    launch(rt,r,"ncc_e17aw_gate_copy",(bytes+7)/8,1,args);
    return dst;
}
static int lower_final_mode(const E2Runtime*rt,const E2Runtime*region,
    const E2Runtime*r19,const E2FinalSSA*in,const unsigned*status,
    const E2SymbolInput*sy,I n,I m,I text,I obj,const BackendOptimizationAssets*a,
    const ControlFlowRewriteAssets*cfg,I*history,RegionalCandidates*cand,InlineTileWorkspace*work,
    int tile,I tiles,E2Compilation*c,int win64,const LiveSchedulingAssets*schedule,
    const ResidentTensorPacket*original,const E17AUSource*source){
    if(!c)return 1;
    memset(c,0,sizeof(*c));
    if(!rt||!rt->alloc||!rt->release||!rt->copy||!rt->launch||!rt->sync||!region||!r19||!in||!status||!sy||(!win64&&(!cand||!work))||!a||!a->ssa_program||!a->mir_program||!a->mir_drop||(!a->lookup&&!a->weights))return 1;
    const E2SSA*s=&in->ssa;
    I C=s->C,K=s->K,E=s->E,G=s->G,P=s->P,F=s->F;
    if(s->B!=1||C<1||C>1000000||K<1||K>4096||E<0||E>C||G<0||G>1000000||P<0||P>1000000||F<1||F>C)return 1;
    E2FinalSSA*f=&c->final;
    E2Result*r=&f->storage;
    f->ssa=*s;
    E2SSA*z=&f->ssa;
#define CL(field,src,count,width) (field)=clone_device_buffer(rt,r,status,(src),(size_t)(count)*(width))
    CL(z->counts,s->counts,8,8);
    CL(z->rows,s->rows,C,56);
    CL(z->args,s->args,C,256);
    CL(z->targets,s->targets,C,16);
    CL(z->mem,s->mem,C,8);
    CL(z->call,s->call,C,8);
    CL(z->order,s->order,E,8);
    CL(z->edges,s->edges,G,16);
    CL(z->blocks,s->blocks,K,32);
    CL(z->phi,s->phi,P,24);
    CL(z->live,s->live,C,1);
    CL(f->active,in->active,C,1);
    CL(f->reach,in->reach,K,1);
    BackendOptimizationAssets aa;
    RecoveredOptimizationAssets ar;
    if(win64&&a->recovery){
        aa=*a;
        ar=*a->recovery;
        aa.recovery=&ar;
        a=&aa;
        ar.active=f->active;
        if(in->rep){
            CL(f->rep,in->rep,C,8);
            ar.rep=f->rep;
        }
    }
 /* The fixed-loop adapter must match the original packet exactly. Clone only
  * the mutable fields; immutable metadata descriptors are borrowed. */
    E2SymbolInput symbols=*sy;
    CL(symbols.data_counts,sy->data_counts,3,8);
#undef CL
    unsigned*prod=PTR(unsigned,1);
    copy(rt,r,prod,status,sizeof(unsigned));
    z->producer=prod;
    if(r->error){
        int rc=r->error;
        e2_plan_release(rt,f);
        return rc;
    }
    c->completed=1;
    return win64?lower_optimized_ssa(rt,&symbols,n,m,text,
        obj,a,cfg,history,c,schedule,cand,work,tile,tiles,original,
        source):lower_prepared_plan(rt,region,r19,&symbols,n,m,text,
        obj,a,cfg,history,cand,work,tile,tiles,c,schedule);
}

int e17aw_lower_final(const E2Runtime*rt,const E2Runtime*region,
    const E2Runtime*r19,const E2FinalSSA*in,const unsigned*status,
    const E2SymbolInput*sy,I n,I m,I text,I obj,const BackendOptimizationAssets*a,
    const ControlFlowRewriteAssets*cfg,I*history,RegionalCandidates*cand,InlineTileWorkspace*work,
    int tile,I tiles,E2Compilation*c){
    return lower_final_mode(rt,region,r19,in,status,sy,n,m,text,obj,a,cfg,history,cand,work,tile,tiles,c,0,NULL,NULL,NULL);
}
