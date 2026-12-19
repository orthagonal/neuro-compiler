
static int lower_prepared_plan(const E2Runtime*rt,const E2Runtime*region,
    const E2Runtime*r19,const E2SymbolInput*in,I n,I m,I text,
    I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,RegionalCandidates*cand,
    InlineTileWorkspace*inline_work,int tile,I tiles,E2Compilation*c,const LiveSchedulingAssets*schedule){
    int rc=0;
    if(a->recovery&&a->recovery->r13){
        rc=report_function_decisions(rt,&c->final,a->recovery->r13,a->recovery->r13_used);
        if(rc)goto fail;
    }
    if((rc=report_stage_start(rt,"CFG optimization")))goto fail;
    if(cfg){
        rc=rewrite_control_flow(rt,&c->final,cfg,history);
        if(rc)goto fail;
    }
    if(a->recovery){
        rc=e17bo_g2a(rt,&c->final);
        if(rc)goto fail;
    }
    if((rc=report_stage_start(rt,"SSA rewrite")))goto fail;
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
    if(a->recovery&&a->recovery->k5&&a->recovery->k5_live_stats){
        rc=rewrite_live_graphs(rt,&c->final,a->recovery->k5,a->recovery->k5_live_stats);
        if(rc)goto fail;
    }
 /* NCC_XR4_BEGIN: root-preserving learned SSA transaction. */
    rc=xr4_run(rt,&c->final);
    if(rc)goto fail;
 /* NCC_XR4_END */
 /* NCC_XR5_BEGIN: proof-linked learned CFG transaction before ISEL. */
    rc=xr5_run(rt,&c->final);
    if(rc)goto fail;
 /* NCC_XR5_END */

 /* Generate the original R19 candidates before allocation if R11 may
  * remove MIR values. Both passes remain enabled; only SSA identities consumed by generated R19 regions are
  * protected from R11 deletion. */
    LiveSchedulingAssets guarded={0};
    int prepared=0;
    if(schedule&&schedule->defuse_stats&&schedule->defuse_apply){
        rc=discover_regional_candidates(region,s,cand);
        if(rc)goto fail;
        rc=e12_prepare_tiles_k5(rt,region,r19,3*s->C,cand,tile,tiles,inline_work,a->recovery?a->recovery->k5:NULL);
        if(rc)goto fail;
        prepared=1;
        E2Result*r=&c->final.storage;
        I F=s->F,Q=3*s->C,*guard=PTR(I,s->C);
        I C=s->C,cap=cand->C;
        fill(rt,r,1,C,0,guard);
        RUN(ncc_bn_protect,Q,1,&C,&Q,&cap,&cand->reason,&cand->count,&cand->ids,&inline_work->length,&guard);
        if(r->error){
            rc=r->error;
            goto fail;
        }
        guarded=*schedule;
        guarded.region_guard=guard;
        guarded.identity_guard=1;
        schedule=&guarded;
    }
    if((rc=report_stage_start(rt,"register allocation")))goto fail;
    rc=e6_run_internal(rt,s,8,&c->allocated,a,0,schedule,NULL,NULL,NULL);
    if(rc)goto fail;
    c->completed=2;
    if((rc=report_stage_start(rt,"symbols")))goto fail;
    rc=e2_symbols_run(rt,s,&c->allocated,in,n,&c->symbols);
    if(rc)goto fail;
    c->completed=3;
    E2MachineSymbols sy={c->symbols.refs,c->symbols.fnmap,c->symbols.valid,c->symbols.status};
    if((rc=report_stage_start(rt,"regional discovery and inference")))goto fail;
    if(!prepared){
        rc=discover_regional_candidates(region,s,cand);
        if(rc)goto fail;
        rc=e12_prepare_tiles_k5(rt,region,r19,3*s->C,cand,tile,tiles,inline_work,a->recovery?a->recovery->k5:NULL);
        if(rc)goto fail;
    }
    if((rc=report_stage_start(rt,"machine encoding")))goto fail;
    rc=e12_machine_run_post(rt,s,&c->allocated,&sy,n,m,text,16,cand,inline_work,&c->machine,a);
    if(rc)goto fail;
    c->completed=4;
    if((rc=report_stage_start(rt,"ELF emission")))goto fail;
    rc=(schedule&&schedule->defuse_apply)?e10_whole_object_k5_report(rt,
        r19,s,&c->machine,&c->symbols,in,obj,&c->object,a->recovery?a->recovery->k5:NULL,
        a->recovery?a->recovery->whole_used:NULL):e2_object_run(rt,
        &c->machine,&c->symbols,in,obj,&c->object);
    if(rc)goto fail;
    c->completed=5;
    if((rc=report_stage_start(rt,"object complete")))goto fail;
    return 0;
    fail:e2_compile_release(rt,c);
    return rc;
}

static int compile_plan_with_mode(const E2Runtime*rt,const E2Runtime*region,
    const E2Runtime*r19,const E2Plan*p,const E2SymbolInput*in,
    I n,I m,I text,I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,
    I*history,RegionalCandidates*cand,InlineTileWorkspace*inline_work,int tile,
    I tiles,E2Compilation*c,int packed_deps){
    if(!c||!p||p->B!=1||!region||!r19||!cand||!inline_work||!a||!a->ssa_program||!a->mir_program||!a->mir_drop||(!a->lookup&&!a->weights))return 1;
    memset(c,0,sizeof*c);
    int rc=execute_plan(rt,p,256,128,128,&c->final,packed_deps);
    if(rc)return rc;
    c->completed=1;
    return lower_prepared_plan(rt,region,r19,in,n,m,text,obj,a,cfg,history,cand,inline_work,tile,tiles,c,NULL);
}

int compile_plan_with_control_flow_rewrites(const E2Runtime*rt,const E2Runtime*region,
    const E2Runtime*r19,const E2Plan*p,const E2SymbolInput*in,
    I n,I m,I text,I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,
    I*history,RegionalCandidates*cand,InlineTileWorkspace*inline_work,int tile,
    I tiles,E2Compilation*c){
    return compile_plan_with_mode(rt,region,r19,p,in,n,m,text,obj,a,cfg,history,cand,inline_work,tile,tiles,c,0);
}
int compile_packed_plan_with_control_flow_rewrites(const E2Runtime*rt,const E2Runtime*region,
    const E2Runtime*r19,const E2Plan*p,const E2SymbolInput*in,
    I n,I m,I text,I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,
    I*history,RegionalCandidates*cand,InlineTileWorkspace*inline_work,int tile,
    I tiles,E2Compilation*c){
    return compile_plan_with_mode(rt,region,r19,p,in,n,m,text,obj,a,cfg,history,cand,inline_work,tile,tiles,c,1);
}

/* Win64 scalar route retains the original E6 and E15 neural passes. The
 * Win64 regional splicing is opt-in and restricted to certified register-only regions. */
static int prepare_fixed_loop_gate(const E2Runtime*rt,E2FinalSSA*f,BackendOptimizationAssets*assets,const ResidentTensorPacket*original){
    if(!rt||!f||!assets||!assets->recovery||!assets->recovery->fixed||!original||!f->rep)return 0;
    RecoveredOptimizationAssets*ar=(RecoveredOptimizationAssets*)assets->recovery;
    E2SSA*z=&f->ssa;
    I C=z->C,K=z->K,P=z->P,G=z->G,E=z->E,F=z->F;
    if(C<11508||K<465||P<2844||G<556||E<2819||F<7)return 0;
    static const char*const paths[]={"/rows","/args","/live","/metadata/targets","/metadata/mem","/metadata/rep","/metadata/call","/metadata/active","/metadata/phi","/metadata/edges","/metadata/order","/metadata/reach","/metadata/blocks","/metadata/lp","/metadata/origins","/metadata/accepted","/counts/n","/counts/nl","/counts/nb","/counts/ne","/counts/nphi","/counts/nedge","/counts/nu","/counts/nf","/producer_status"};
    const void*ptrs[]={z->rows,z->args,z->live,z->targets,z->mem,f->rep,z->call,f->active,z->phi,z->edges,z->order,f->reach,z->blocks,NULL,NULL,NULL,z->counts,z->counts+1,z->counts+2,z->counts+3,z->counts+4,z->counts+5,z->counts+6,z->counts+7,z->producer};
    size_t sizes[]={C*56,C*256,C,C*16,C*8,C*8,C*8,C,P*24,G*16,E*8,K,K*32,0,0,0,8,8,8,8,8,8,8,8,4};
    ResidentTensorPacket packet=*original;
    ResidentTensorLeaf leaves[25];
    int ready=1;
    for(int i=0;i<25;i++){
        const ResidentTensorLeaf*l=NULL;
        for(size_t j=0;j<original->leaf_count;j++)if(!strcmp(original->leaves[j].path,paths[i])){
            l=original->leaves+j;
            break;
        }
        if(!l){
            ready=0;
            break;
        }
        leaves[i]=*l;
        if(ptrs[i]){
            size_t bytes=l->dtype==E17AP_I64?8:l->dtype==E17AP_U32?4:1;
            for(unsigned j=0;j<l->rank;j++){
                if(!l->dim[j]||bytes>SIZE_MAX/l->dim[j]){
                    ready=0;
                    break;
                }
                bytes*=l->dim[j];
            }
            if(bytes!=sizes[i]){
                ready=0;
                break;
            }
            leaves[i].data=(void*)ptrs[i];
            leaves[i].storage_base=ptrs[i];
            leaves[i].storage_bytes=bytes;
        }
    }
    if(!ready)return 0;
    packet.leaf_count=25;
    packet.leaves=leaves;
    I*good=(I*)reserve(rt,&f->storage,1,8),*bind=(I*)reserve(rt,&f->storage,72*6,8),*pred=(I*)reserve(rt,&f->storage,2560,8);
    if(f->storage.error)return f->storage.error;
    if(getenv("NCC_FIXED_PACKET_DUMP_DIR")){
        for(int i=0;i<25;i++){
            fprintf(stderr,"fixed packet leaf %d %s bytes=%zu\\n",i,leaves[i].path,leaves[i].storage_bytes);
            capture_fixed_packet_leaf(rt,getenv("NCC_FIXED_PACKET_DUMP_DIR"),i,&leaves[i]);
        }}
    int rc=rewrite_fixed_loop_packet(rt,&packet,ar->fixed,BU_BYTES,good,bind,pred);
    if(rc)return rc;
    ar->fixed_good=good;
    ar->fixed_bind=bind;
    if(getenv("NCC_DIAGNOSTIC_STAGES")&&rt->read_capacity){
        I hg=0;
        rc=rt->read_capacity(rt->user,&hg,good);
        if(!rc)fprintf(stderr,"fixed-loop selector: good=%lld\n",(long long)hg);
    }
    return rc;
}

