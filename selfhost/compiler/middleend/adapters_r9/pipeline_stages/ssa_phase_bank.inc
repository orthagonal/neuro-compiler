/* SSA phase flow: process input tensors, apply the unified native GPU bank,
 * then expose the resulting tensors to ISEL/register allocation. */
typedef struct {
    BackendOptimizationAssets fixed_assets, inline_assets;
    RecoveredOptimizationAssets fixed_recovery, inline_recovery;
    const BackendOptimizationAssets *active;
    E2SSA whole_ssa;
} SSAPhaseBankState;

static int run_ssa_phase_bank(const E2Runtime *rt,E2Compilation *c,
    const BackendOptimizationAssets *assets,const ControlFlowRewriteAssets *cfg,
    I *history,const ResidentTensorPacket *original,const E17AUSource *source,
    RegionalCandidates *cand,InlineTileWorkspace *work,SSAPhaseBankState *bank,
    I *n,I *m,I *text,I *obj,const char **stage)
{
    int rc=0;
    const BackendOptimizationAssets *a=assets;
    memset(bank,0,sizeof(*bank));
    rc=optimize_final_ssa(rt,c,a,cfg,history,stage);
    if(rc)return rc;

    /* The K5 live graph rewrite is part of the SSA pipeline. Run it before
     * fixed-loop qualification and the unified SSA bank so those stages see
     * the edited rows and can rebuild their derived metadata. */
    if(source&&a->recovery&&a->recovery->k5&&a->recovery->k5_live_stats){
        *stage="K5 live graph rewrite";
        if((rc=report_stage_start(rt,*stage)))return rc;
        rc=rewrite_live_graphs(rt,&c->final,a->recovery->k5,
            a->recovery->k5_live_stats);
        if(rc)return rc;
    }

    /* Preserve the fixed-loop witness boundary before unified-bank edits. */
    if(a->recovery&&a->recovery->fixed&&original){
        bank->fixed_assets=*a;
        bank->fixed_recovery=*a->recovery;
        bank->fixed_assets.recovery=&bank->fixed_recovery;
        a=&bank->fixed_assets;
        rc=prepare_fixed_loop_gate(rt,&c->final,&bank->fixed_assets,original);
        if(rc)return rc;
    }
    *stage="Unified SSA bank";
    if((rc=report_stage_start(rt,*stage)))return rc;
    /* The unified bank consumes the processed SSA tensors before ISEL. */
    rc=run_unified_ssa_bank(rt,&c->final,a,cfg,history);
    if(rc)return rc;

    /* Whole-region proof consumes the pre-inlining SSA view. */
    bank->whole_ssa=c->final.ssa;
#ifdef NCC_R20_INLINE
    if(source&&a->recovery&&a->recovery->k5_live_stats&&(!cand&&!work)){
        I delta=0;
        *stage="R20 live scalar inlining";
        if((rc=report_stage_start(rt,*stage)))return rc;
        rc=r20_live_source(rt,source,&c->final,&delta);
        if(rc)return rc;
        bank->inline_assets=*a;
        bank->inline_recovery=*a->recovery;
        bank->inline_recovery.rep=c->final.rep;
        bank->inline_recovery.active=c->final.active;
        bank->inline_assets.recovery=&bank->inline_recovery;
        a=&bank->inline_assets;
        /* These scalar bounds size output storage only. */
        if(delta<0||delta>(2000000-*m)/8||delta>(32000000-*text)/120||delta>(4000000-*n)/4)
            return 1;
        *n+=4*delta;
        *m+=8*delta;
        *text+=120*delta;
        if(delta>(32000000-*obj)/240)*obj=32000000;
        else *obj+=240*delta;
    }
#else
    (void)n; (void)m; (void)text; (void)obj;
    (void)source;
    (void)cand;
    (void)work;
#endif
    bank->active=a;
    return 0;
}
