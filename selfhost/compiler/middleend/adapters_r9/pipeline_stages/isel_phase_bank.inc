/* One entry point for instruction and address selection on live MIR.
 * The existing frozen predictors and GPU legality checks remain in use.
 * Keep the capture names stable for existing qualification tools.
 */
#ifdef NCC_R20_INLINE
static void run_isel_phase_bank(const E2Runtime *rt,const E2SSA *s,E2Result *r,
    const BackendOptimizationAssets *asset,int win64,const LiveSchedulingAssets *schedule,
    const I *headers,const I *operands,const I *total,I capacity)
{
    const I *guard=schedule?schedule->region_guard:NULL;
    int enabled=win64||(schedule&&schedule->region_guard&&schedule->identity_guard);
    if(asset&&asset->recovery&&asset->recovery->address&&!r->error&&enabled)
        r->error=rewrite_address_modes(rt,s,r,asset->recovery->address,guard);
    capture_mir_stage(rt,"post_g4b16c",headers,operands,total,capacity);
    if(asset&&asset->recovery&&asset->recovery->g3c&&!r->error&&enabled)
        r->error=rewrite_instruction_selection(rt,s,r,asset->recovery->g3c,guard);
    capture_mir_stage(rt,"post_g3c",headers,operands,total,capacity);
}
#endif
