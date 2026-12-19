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
    SSAPhaseBankState bank;
    rc=run_ssa_phase_bank(rt,c,a,cfg,history,original,source,cand,work,
        &bank,&n,&m,&text,&obj,&stage);
    if(rc)goto fail;
    a=bank.active;
    E2SSA*s=&c->final.ssa;
    E2SSA whole_ssa=bank.whole_ssa;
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
