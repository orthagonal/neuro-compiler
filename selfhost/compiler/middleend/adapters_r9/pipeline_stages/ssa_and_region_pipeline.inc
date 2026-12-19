static int lower_optimized_ssa(const E2Runtime*rt,const E2SymbolInput*in,
    I n,I m,I text,I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,
    I*history,E2Compilation*c,const LiveSchedulingAssets*schedule,RegionalCandidates*cand,
    InlineTileWorkspace*work,int tile,I tiles,const ResidentTensorPacket*original,
    const E17AUSource*source){
    const char*stage="R13";
    int rc=0;
    BAUnwind uw={0};
    MachineCodeSplice compact={0};
    RegionalPreparation regional={0};
    rc=optimize_final_ssa(rt,c,a,cfg,history,&stage);
    if(rc)goto fail;
    E2SSA*s=&c->final.ssa;
 /* The Python fixed-loop adapter observes the completed SSA optimizer before
  * native backend-only CFG transactions. Keep that ordering exact. */
    BackendOptimizationAssets fixed_assets={0};
    RecoveredOptimizationAssets fixed_recovery={0};
    if(a->recovery&&a->recovery->fixed&&original){
        fixed_assets=*a;
        fixed_recovery=*a->recovery;
        fixed_assets.recovery=&fixed_recovery;
        a=&fixed_assets;
        rc=prepare_fixed_loop_gate(rt,&c->final,&fixed_assets,original);
        if(rc)goto fail;
    }
    stage="K5 live";
    if((rc=report_stage_start(rt,stage)))goto fail;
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

 /* R19 whole-function proof uses the original monotonic SSA view. R20
  * allocates new row/operand/order storage and retains the original arena
  * in final.storage until compilation release. R19 admits only call-free
  * pure bodies, so no admitted body contains an R20 replacement site.
  * Preserve the existing proof and use the NEW machine for splice/unwind. */
    E2SSA whole_ssa=*s;
#ifdef NCC_R20_INLINE
 /* Candidate build: ordinary Win64 source path with all original optimizers
  * enabled. Advanced legacy region jobs retain their exact allocation contract. */
    BackendOptimizationAssets r20_assets;
    RecoveredOptimizationAssets r20_recovery;
    if(source&&a->recovery&&a->recovery->k5_live_stats&&(!cand&&!work)){
        I delta=0;
        stage="R20 live scalar inlining";
        if((rc=report_stage_start(rt,stage)))goto fail;
        rc=r20_live_source(rt,source,&c->final,&delta);
        if(rc)goto fail;
        s=&c->final.ssa;
        r20_assets=*a;
        r20_recovery=*a->recovery;
        r20_recovery.rep=c->final.rep;
        r20_recovery.active=c->final.active;
        r20_assets.recovery=&r20_recovery;
        a=&r20_assets;
  /* Host allocation extents only; no inspection of edits or graph rows. */
        if(delta<0||delta>(2000000-m)/8||delta>(32000000-text)/120||delta>(4000000-n)/4){
            rc=1;
            goto fail;
        }
        n+=4*delta;
        m+=8*delta;
        text+=120*delta;
        if(delta>(32000000-obj)/240)obj=32000000;
        else obj+=240*delta;
    }
#else
    (void)source;
#endif
    rc=prepare_regional_candidates(rt,c,s,a,source,&regional,&schedule,&cand,&work,&tile,&tiles,&stage);
    if(rc)goto fail;
    stage="ISEL/register allocation";
    if((rc=report_stage_start(rt,stage)))goto fail;
    rc=e6_run_internal(rt,s,8,&c->allocated,a,1,schedule,original,regional.auto_region?cand:NULL,regional.auto_region?work:NULL);
    if(rc)goto fail;
    c->completed=2;
 /* The exact physical capacity is also the bound for subsequent symbol and
  * machine scans. G2 can only remove rows; it cannot grow this allocation. */
    if(s->B==1&&rt->read_capacity)n=c->allocated.H;
    stage="symbols";
    if((rc=report_stage_start(rt,stage)))goto fail;
    rc=e2_symbols_run(rt,s,&c->allocated,in,n,&c->symbols);
    if(rc)goto fail;
    c->completed=3;
    E2MachineSymbols sym={c->symbols.refs,c->symbols.fnmap,c->symbols.valid,c->symbols.status};
    stage="machine emission/unwind";
    if((rc=report_stage_start(rt,stage)))goto fail;
    rc=machine_run_mode(rt,s,&c->allocated,&sym,n,m,text,16,&c->machine,&uw,a,NULL,cand,work);
    if(rc)goto fail;
    c->completed=4;
    rc=e2_release(rt,&regional.storage);
    if(rc)goto fail;
    rc=write_compilation_coff(rt,c,s,&whole_ssa,in,a,obj,&uw,&compact,&stage);
    if(rc)goto fail;
    if(compact.n){
        int e=e10_splice_release(rt,&compact);
        if(!rc)rc=e;
    }
    if(rc)goto fail;
    c->completed=5;
    return 0;
    fail:fprintf(stderr,"Win64 backend failed at %s (rc=%d)\n",stage,rc);
    e2_release(rt,&regional.storage);
    if(compact.n)e10_splice_release(rt,&compact);
    e2_compile_release(rt,c);
    return rc;
}

/* Borrowed finalized SSA -> independent backend result. All tensors read by
 * the backend are copied under the complete ResidentSSA status gate. The
 * packet is immutable, including when CFG/SSA edits are selected. */
