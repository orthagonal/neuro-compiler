/* Run the learned SSA transactions in their original order. */
static int optimize_final_ssa(const E2Runtime*rt,E2Compilation*c,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,const char**stage){
    int rc=0;
    if(a->recovery&&a->recovery->r13){
        rc=report_function_decisions(rt,&c->final,a->recovery->r13,a->recovery->r13_used);
        if(rc)return rc;
    }
 /* g4b17r-fixed's Python transaction does not include the older E14 CFG
  * rewrite. Keep that learned transaction active for the standard native
  * route and leave the fixed parity route at the qualified SSA packet. */
    *stage="CFG";
    if((rc=report_stage_start(rt,*stage)))return rc;
    if(cfg&&!(a->recovery&&a->recovery->fixed)){
        rc=rewrite_control_flow(rt,&c->final,cfg,history);
        if(rc)return rc;
    }
    *stage="G2";
    if((rc=report_stage_start(rt,*stage)))return rc;
    if(a->recovery){
        rc=e17bo_g2a(rt,&c->final);
        if(rc)return rc;
    }
    *stage="SSA rewrite";
    if((rc=report_stage_start(rt,*stage)))return rc;
    SSARewriteResult rewritten;
    rc=rewrite_ssa_branch_conditions(rt,&c->final.ssa,a->weights,a->ssa_program,a->lookup,&rewritten);
    if(rc)return rc;
    E2SSA*s=&c->final.ssa;
    rc=rt->copy(rt->user,(void*)s->args,rewritten.ssa.args,(size_t)s->B*s->C*32*8);
    if(!rc)rc=rt->copy(rt->user,(void*)s->live,rewritten.ssa.live,(size_t)s->B*s->C);
    {int x=release_ssa_rewrite(rt,&rewritten);
        if(!rc)rc=x;
    }
    if(rc)return rc;
 /* The qualified Python path performs its scalar-phi cleanup and integer
  * optimizer after the learned SSA transaction. Reuse the existing GPU
  * transactions at that same boundary; no host graph is inspected. */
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
