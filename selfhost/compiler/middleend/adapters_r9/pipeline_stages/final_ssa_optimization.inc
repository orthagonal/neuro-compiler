/* Deterministic SSA cleanup before the unified optimization bank. */
static int optimize_final_ssa(const E2Runtime*rt,E2Compilation*c,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,const char**stage){
    int rc=0;
    (void)cfg;
    (void)history;
    *stage="G2";
    if((rc=report_stage_start(rt,*stage)))return rc;
    if(a->recovery){
        rc=e17bo_g2a(rt,&c->final);
        if(rc)return rc;
    }
 /* Representation cleanup is part of SSA processing. The unified bank runs
  * after this function returns and before ISEL. */
    if(a->recovery){
        rc=e17bo_r3(rt,&c->final);
        if(rc)return rc;
    }
    if(!getenv("NCC_SKIP_E15_OPT")){
        E2Result opt={0};
        rc=optimize_ssa(rt,&c->final,&opt);
        if(rc)return rc;
    }
    return 0;
}
