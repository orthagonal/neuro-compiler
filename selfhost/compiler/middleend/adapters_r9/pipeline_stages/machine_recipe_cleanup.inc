/* Apply learned recipe cleanup before instruction layout and branch relaxation. */
static I *cleanup_machine_recipes(
    const E2Runtime *rt, E2Result *r, E2Machine *m, const E2Result *src,
    const BackendOptimizationAssets *asset, const RegionalCandidates *regional, I *changed,
    I B, I M, I N, I H, I K, I F, I *h, I *a, I *n,
    I *labels, I *blockmap, I *ranges, unsigned char *valid, U *status,
    const I *ph, const I *pa, const I *pc, const I *frame, const I *saved,
    I *rowmap)
{
 /* E7 operates on native recipes before layout/relaxation. E2's current
  * integer-frame lowering has the original RBP-relative slot formula and
  * numeric instruction IDs on both targets. Preserve all label indices.
  * E12 skips functions whose recipes were edited to avoid overlapping passes. */
    if(asset&&asset->recovery&&asset->recovery->epilogue&&!r->error){
        const RecoveredOptimizationAssets*z=asset->recovery;
        if(regional&&!changed)changed=PTR(I,F);
        I *oh=NULL,*oa=NULL;
        if(changed){
            oh=PTR(I,B*M*8);
            oa=PTR(I,B*M*21);
            copy(rt,r,oh,h,(size_t)B*M*8*8);
            copy(rt,r,oa,a,(size_t)B*M*21*8);
            fill(rt,r,B,F,0,changed);
        }
        if(!r->error){
            NativeMIRView nn={B,M,4*N,K,F,h,a,n,labels,blockmap,ranges,valid,status};
            PhysicalMIRView pp={N,ph,pa,pc,frame,saved,src->phys_valid,src->ra_status};
            PostAllocationResult post={0};
            if(B!=1||N>H||!z->forward||!z->delete_program)r->error=1;
            else {
                r->error=optimize_post_allocation(rt,&nn,&pp,rowmap,asset->weights,z->epilogue,z->forward,z->delete_program,18,0,1,&post);
                if(!r->error&&z->post_stats){
                    const int lens[4]={2,4,7,1};
                    int off=0;
                    for(int k=0;k<4;k++){
                        copy(rt,r,z->post_stats+off,post.stats[k],(size_t)lens[k]*8);
                        off+=lens[k];
                    }}
                if(!r->error)r->error=fold_caller_frames(rt,&nn,&pp);
                if(post.completed){
                    int e=release_post_allocation_result(rt,&post);
                    if(!r->error)r->error=e;
                }}
        }
        if(changed)RUN(ncc_bn_changed,M,1,&M,&F,&n,&oh,&oa,&h,&a,&valid,&changed);
    }
    capture_machine_snapshot(rt,m,"post_e7_");
    return changed;
}
