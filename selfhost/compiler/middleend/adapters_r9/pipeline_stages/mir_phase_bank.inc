/* MIR phase orchestration. ISEL runs at its existing point in this sequence.
 * The caller owns composed so the device guard remains available downstream.
 */
static void run_mir_phase_bank(const E2Runtime *rt,const E2SSA *s,E2Result *r,
    const BackendOptimizationAssets *asset,int win64,const LiveSchedulingAssets **schedule_ptr,
    LiveSchedulingAssets *composed,const RegionalCandidates *regional,InlineTileWorkspace *region_work,
    I B,I C,I O,I K,I *headers,I *operands,I *total,I *blockoff,I *rowoff,I *roworder,U *ms)
{
    const LiveSchedulingAssets *schedule=*schedule_ptr;
 /* Restore original fixed-loop MIR fusion against the CURRENT MIR. Its
  * device certificate checks every binding, exclusive use and shape before
  * committing. G4B17F independently binds against this live MIR. */
#ifdef NCC_R20_INLINE
E2Result before={0};

I *old_h=NULL,*old_o=NULL,*old_ro=NULL,*old_order=NULL,*old_n=NULL;
if(regional&&region_work&&schedule&&win64&&!r->error){
    old_h=reserve(rt,&before,O*16,8);
    old_o=reserve(rt,&before,O*14,8);
    old_ro=reserve(rt,&before,C+1,8);
    old_order=reserve(rt,&before,C,8);
    old_n=reserve(rt,&before,1,8);
    copy(rt,&before,old_h,headers,(size_t)O*16*8);
    copy(rt,&before,old_o,operands,(size_t)O*14*8);
    copy(rt,&before,old_ro,rowoff,(size_t)(C+1)*8);
    copy(rt,&before,old_order,roworder,(size_t)C*8);
    copy(rt,&before,old_n,total,8);
    if(before.error)r->error=before.error;
}
#else
(void)regional;
(void)region_work;
#endif
if(win64&&asset&&asset->recovery&&!r->error){
    const RecoveredOptimizationAssets*ar=asset->recovery;
  /* The legacy pre-bound region path still excludes these passes. The new
   * default path builds its guard after the live-MIR transactions below. */
    if(ar->fixed_good&&ar->fixed_bind&&(!schedule||!schedule->region_guard)
#ifndef NCC_R20_INLINE
        &&!ar->k5_live_stats
#endif
    ){
        I*st=PTR(I,1);
        const I*good=ar->fixed_good;
#ifdef NCC_R20_INLINE
        I*checked=PTR(I,1);
        if(!r->error)r->error=r20_fixed_gate(rt,s,good,ar->fixed_bind,checked);
        good=checked;
#endif
        if(!r->error)r->error=fuse_fixed_loop_instructions(rt,s,r,good,ar->fixed_bind,st);
        if(!r->error&&getenv("NCC_DIAGNOSTIC_STAGES")&&rt->read_capacity){
            I hs=0,hc=0;
            int e=rt->read_capacity(rt->user,&hs,st);
            if(!e&&r->count)e=rt->read_capacity(rt->user,&hc,r->count);
            if(e)r->error=e;
            else fprintf(stderr,"fixed-loop fusion: stats=%lld mir_count=%lld\n",(long long)hs,(long long)hc);
        }
    }
  /* g4b17r-fixed stops after the qualified fixed-loop transaction here.
   * The Python fixed mode does not apply the older R19 whole-region bank;
   * fixed_good is populated only for that route. */
    if(ar->whole_region&&!ar->fixed_good&&ar->rep&&ar->active&&!r->error&&(!schedule||!schedule->region_guard)){
        I*st=PTR(I,2);
        if(!r->error)r->error=dispatch_region_layouts(rt,s,ar->rep,ar->active,r,ar->whole_region,st);
    }
}
capture_mir_stage(rt,"post_fixed",headers,operands,total,O);
if(asset&&!r->error){
    MIRRewriteView m={B,O,K+1,C+1,headers,operands,total,blockoff,rowoff,ms};
    E2Result scratch;
    I*edits=0;
    int rc=rewrite_mir_compare_branches(rt,s,&m,asset->weights,asset->mir_program,asset->mir_drop,asset->lookup,&scratch,&edits);
    if(!rc)rc=release_mir_rewrite(rt,&scratch);
    if(rc)r->error=rc;
}
capture_mir_stage(rt,"post_e6",headers,operands,total,O);
#ifdef NCC_R20_INLINE
if(regional&&region_work&&schedule&&win64&&!r->error){
  /* Exclude entire functions touched by earlier MIR passes (including
   * same-size edits). Rebuild the original identity guard from surviving
   * R19 proposals; all filtering and guard decisions stay on the device. */
    I Q=3*C,cap=regional->C,*guard=PTR(I,C);
    if(!r->error)r->error=r20_region_prune(rt,s,r,old_n,old_order,old_ro,old_h,old_o,regional,region_work);
    fill(rt,r,1,C,0,guard);
    RUN(ncc_bn_protect,Q,1,&C,&Q,&cap,&regional->reason,&regional->count,&regional->ids,&region_work->length,&guard);
    *composed=*schedule;
    composed->region_guard=guard;
    composed->identity_guard=1;
    schedule=composed;
}
if(before.allocation_count){
    int e=e2_release(rt,&before);
    if(!r->error)r->error=e;
}
#endif
#ifdef NCC_R20_INLINE
 /* The unified ISEL selector is the only ISEL bank. It supplies the exact
  * template mask; the native transaction runner applies only those matches. */
run_isel_phase_bank(rt,s,r,asset,win64,schedule,headers,operands,total,O);
if(win64&&B==1&&asset&&asset->recovery&&!r->error)r->error=rewrite_mir_branch_edits(rt,s,r,schedule?schedule->region_guard:NULL);
capture_mir_stage(rt,"post_branch",headers,operands,total,O);
if(win64&&B==1&&asset&&asset->recovery&&!r->error)r->error=rewrite_mir_immediate_edits(rt,s,r,schedule?schedule->region_guard:NULL);
capture_mir_stage(rt,"post_immediate",headers,operands,total,O);
#endif

    *schedule_ptr=schedule;
}
