/* Native SSA-bank dispatch. Each adapter consumes and updates the same
 * device-resident E2 SSA tensors before ISEL. */
extern int ncc_unified_ssa_cfg_literal_run(E2I C,E2I K,E2I *rows,
    E2I *args,E2I *targets,const unsigned char *live);
extern int ncc_unified_ssa_r13_flags_run(E2I F,const E2I *meta,E2I *accepted);
extern int ncc_unified_scalar_rules_apply(const E2SSA *s);
extern int ncc_unified_r10_cfg_apply(E2FinalSSA *f);

static int unified_r13_exact_apply(const E2Runtime *rt,E2FinalSSA *f)
{
    E2SSA *s=&f->ssa;E2I C=s->C,K=s->K,F=s->F,E=s->E,G=s->G,P=s->P;
    E2I *meta=NULL,*accepted=NULL;int rc=0,e=0;
    if(F<1||F>4096)return 1;
    rc=rt->alloc(rt->user,(void**)&meta,(size_t)F*16*sizeof(E2I));if(rc||!meta)return rc?rc:1;
    rc=rt->alloc(rt->user,(void**)&accepted,(size_t)F*sizeof(E2I));if(rc||!accepted){rt->release(rt->user,meta);return rc?rc:1;}
    void *discover[]={&C,&K,&E,&G,&P,&F,&s->counts,&s->rows,&s->args,&s->mem,
        &s->targets,&s->order,&s->edges,&s->blocks,&s->phi,&s->live,&f->reach,
        &s->producer,&meta};
    rc=rt->launch(rt->user,"ncc_bw_r13_discover",(unsigned)F,1,discover);
    if(!rc)rc=ncc_unified_ssa_r13_flags_run(F,meta,accepted);
    if(!rc&&getenv("NCC_SSA_UNIFIED_DIAGNOSTICS")&&rt->read_bytes){
        E2I *host_meta=malloc((size_t)F*16*sizeof(E2I));
        E2I *host_accepted=malloc((size_t)F*sizeof(E2I));
        if(host_meta&&host_accepted&&
           !rt->read_bytes(rt->user,host_meta,meta,(size_t)F*16*sizeof(E2I))&&
           !rt->read_bytes(rt->user,host_accepted,accepted,(size_t)F*sizeof(E2I))){
            E2I patterns[4]={0},matched=0,certified=0;
            for(E2I fidx=0;fidx<F;fidx++){
                E2I p=host_meta[16*fidx];
                if(p>=0&&p<4){patterns[p]++;matched++;}
                if(host_accepted[fidx])certified++;
            }
            fprintf(stderr,"R13 exact-source matches=%lld [136=%lld 155=%lld 241=%lld 323/729=%lld] accepted=%lld\n",
                (long long)matched,(long long)patterns[0],(long long)patterns[1],
                (long long)patterns[2],(long long)patterns[3],(long long)certified);
        }
        free(host_meta);free(host_accepted);
    }
    E2I *counts=(E2I*)s->counts,*rows_ptr=(E2I*)s->rows,*blocks=(E2I*)s->blocks;
    E2I *edges=(E2I*)s->edges,*phi=(E2I*)s->phi,*args=(E2I*)s->args,*mem=(E2I*)s->mem;
    unsigned char *live=(unsigned char*)s->live;
    if(!rc){void *tables[]={&F,&G,&P,&K,&C,&counts,&rows_ptr,&blocks,
        &meta,&accepted,&edges,&phi};
        rc=rt->launch(rt->user,"ncc_bw_r13_tables",1,1,tables);}
    if(!rc){E2I grid=C>K?C:K;void *row_args[]={&C,&K,&F,&counts,
        &rows_ptr,&args,&mem,&live,&f->active,&blocks,&f->reach,&meta,&accepted};
        rc=rt->launch(rt->user,"ncc_bw_r13_rows",(unsigned)grid,1,row_args);}
    e=rt->release(rt->user,accepted);if(!rc)rc=e;
    e=rt->release(rt->user,meta);if(!rc)rc=e;
    return rc;
}

static void unified_ssa_capture(const E2Runtime *rt,const E2FinalSSA *f,
    const char *dir,const char *prefix)
{
    if(!rt||!rt->read_bytes||!f||!dir||!*dir)return;
    const E2SSA *s=&f->ssa;
    struct {const char *name;const void *ptr;size_t bytes;} fields[]={
        {"counts.i64",s->counts,8*sizeof(E2I)},
        {"rows.i64",s->rows,(size_t)s->C*7*sizeof(E2I)},
        {"args.i64",s->args,(size_t)s->C*32*sizeof(E2I)},
        {"targets.i64",s->targets,(size_t)s->C*2*sizeof(E2I)},
        {"mem.i64",s->mem,(size_t)s->C*sizeof(E2I)},
        {"call.i64",s->call,(size_t)s->C*sizeof(E2I)},
        {"order.i64",s->order,(size_t)s->E*sizeof(E2I)},
        {"edges.i64",s->edges,(size_t)s->G*2*sizeof(E2I)},
        {"blocks.i64",s->blocks,(size_t)s->K*4*sizeof(E2I)},
        {"phi.i64",s->phi,(size_t)s->P*3*sizeof(E2I)},
        {"live.u8",s->live,(size_t)s->C},
        {"active.u8",f->active,(size_t)s->C}
    };
    for(size_t i=0;i<sizeof fields/sizeof fields[0];i++){
        if(!fields[i].ptr||!fields[i].bytes)continue;
        char path[4096];
        int n=snprintf(path,sizeof path,"%s\\unit0_%s_%s",dir,prefix,fields[i].name);
        if(n<0||(size_t)n>=sizeof path)continue;
        void *host=malloc(fields[i].bytes);
        if(!host)continue;
        if(!rt->read_bytes(rt->user,host,fields[i].ptr,fields[i].bytes)){
            FILE *out=fopen(path,"wb");
            if(out){fwrite(host,1,fields[i].bytes,out);fclose(out);}
        }
        free(host);
    }
}

static int run_unified_ssa_bank(const E2Runtime *rt,E2FinalSSA *f,
    const BackendOptimizationAssets *assets,const ControlFlowRewriteAssets *cfg,
    E2I *history)
{
    /* Matched benchmark control: preserve the same compiler and inputs while
     * bypassing only this unified SSA rewrite bank. */
    if(getenv("NCC_DISABLE_UNIFIED_SSA"))return 0;
    if(!rt||!f||!assets||!assets->ssa_program)return 1;
    int diagnostic=getenv("NCC_SSA_UNIFIED_DIAGNOSTICS")!=NULL;
    const char *trace_dir=getenv("NCC_SSA_UNIFIED_TRACE_DIR");
    unified_ssa_capture(rt,f,trace_dir,"before");
    if(diagnostic)fprintf(stderr,"SSA unified native dispatch entered C=%lld K=%lld E6_lookup=1 E14=%d\n",
        (long long)f->ssa.C,(long long)f->ssa.K,cfg&&cfg->bank!=NULL);

    /* E6's unified-table entry is a deterministic branch/bool rewrite.
     * The native adapter clones only args/live on the device, applies its
     * exact lookup recipe, and copies the result back into the SSA packet. */
    SSARewriteResult e6={0};
    int rc=rewrite_ssa_branch_conditions(rt,&f->ssa,NULL,assets->ssa_program,1,&e6);
    if(rc)return rc;
    E2I C=f->ssa.C;
    if(rt->copy(rt->user,(void*)f->ssa.args,e6.ssa.args,(size_t)C*32*sizeof(E2I)) ||
       rt->copy(rt->user,(void*)f->ssa.live,e6.ssa.live,(size_t)C) ||
       (f->active&&rt->copy(rt->user,f->active,e6.ssa.live,(size_t)C))) {
        release_ssa_rewrite(rt,&e6);
        return 1;
    }
    if(diagnostic&&rt->read_bytes){E2I stats[2]={0};if(!rt->read_bytes(rt->user,stats,e6.stats,sizeof stats))fprintf(stderr,"SSA unified E6 candidates=%lld dead=%lld\n",(long long)stats[0],(long long)stats[1]);}
    rc=release_ssa_rewrite(rt,&e6);
    if(rc)return rc;

    /* E14's exact native contract is the deterministic CFG entry in the
     * unified table. Force deterministic selection even when the optional
     * legacy learned CFG assets are present. */
    if(cfg&&cfg->bank){
        ControlFlowRewriteAssets exact=*cfg;
        exact.neural=0;
        E2I *owned_history=NULL;
        E2I *use_history=history;
        if(!use_history){
            size_t n=(size_t)f->ssa.F*(size_t)exact.rounds;
            if(!n||n>SIZE_MAX/sizeof(E2I))return 1;
            rc=rt->alloc(rt->user,(void**)&owned_history,n*sizeof(E2I));
            if(rc||!owned_history)return rc?rc:1;
            E2I count=(E2I)n,minus_one=-1;
            void *args[]={&count,&minus_one,&owned_history};
            rc=rt->launch(rt->user,"ncc_e2_fill",(unsigned)count,1,args);
            if(rc){rt->release(rt->user,owned_history);return rc;}
            use_history=owned_history;
        }
        rc=rewrite_control_flow(rt,f,&exact,use_history);
        if(diagnostic&&rt->read_bytes){size_t n=(size_t)f->ssa.F*(size_t)exact.rounds;E2I*values=malloc(n*sizeof(E2I));if(values&&!rt->read_bytes(rt->user,values,use_history,n*sizeof(E2I))){E2I changed=0;for(size_t i=0;i<n;i++)changed+=values[i]>=0;fprintf(stderr,"SSA unified E14 commits=%lld\n",(long long)changed);}free(values);}
        if(owned_history){int e=rt->release(rt->user,owned_history);if(!rc)rc=e;}
        if(rc)return rc;
    }
    rc=unified_r13_exact_apply(rt,f);
    if(rc)return rc;
    rc=ncc_unified_r10_cfg_apply(f);
    if(rc)return rc;
    /* The two R7/cfg stable IDs share this exact literal-branch contract.
     * This kernel consumes the post-E14 SSA tensors and commits the selected
     * branch target edit in place on the GPU. */
    if(f->ssa.C>0){
        E2I C=f->ssa.C,K=f->ssa.K;
        rc=ncc_unified_scalar_rules_apply(&f->ssa);
        if(rc)return rc;
        rc=ncc_unified_ssa_cfg_literal_run(C,K,(E2I*)f->ssa.rows,
            (E2I*)f->ssa.args,(E2I*)f->ssa.targets,f->ssa.live);
        if(rc)return rc;
    }
    unified_ssa_capture(rt,f,trace_dir,"after");
    return 0;
}
