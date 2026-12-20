/* Unified RegAlloc optimization bank.
 *
 * Processing creates legal initial homes and physical MIR. The bank owns the
 * optimization dispatch around that processing: home-level actions run here,
 * then the phi-move action runs at the physical-MIR checkpoint below. All
 * actions mutate the same GPU-resident E2Result and retain their native
 * legality checks. This is one phase bank with two execution checkpoints,
 * because phi move ranking consumes physical MIR that does not exist yet.
 */
static void run_unified_regalloc_bank(
    const E2Runtime *rt,const E2SSA *s,E2Result *r,
    const BackendOptimizationAssets *asset,int win64,
    I B,I O,I V,I K,I W,I F,
    const I *counts,const I *headers,const I *operands,I *total,
    const I *rows,const I *phi,const unsigned char *live,
    I *begin,I *end,I *owner,I *bank,I *width,I *block,I *first,I *last,
    I *objsize,I *objowner,U *li,U *lo,U *use,U *defs,U *eu,I *home)
{
    const int diag=getenv("NCC_REGALLOC_BANK_TRACE")!=NULL;
 /* Python g4b17r uses the qualified R9/R10 hole transaction immediately
  * after baseline homes and before affinity/global promotion. */
    if(win64&&B==1)capture_allocation_snapshot(rt,r,"baseline_");
    if(win64&&B==1&&asset&&asset->recovery&&!r->error){
        int r9rc=rt->sync(rt->user);
        if(r9rc)r->error=r9rc;
        if(!r->error)
        r9rc=e17_r9_allocate(rt,V,K,O,W,owner,block,begin,
            end,first,last,home,bank,(const I*)li,(const I*)lo,(const I*)use,
            (const I*)defs,(const I*)eu,phi,counts,headers,operands,
            total,F,rows,live,objowner,objsize,width,NULL,NULL);
        if(r9rc)r->error=r9rc;
        if(diag&&!r->error)fprintf(stderr,"RegAlloc unified adapter=R9 status=ran\n");
        if(!r->error&&win64&&B==1)capture_allocation_snapshot(rt,r,"r9_");
    }
    if(asset&&asset->recovery&&asset->recovery->r6&&!r->error){
        I *stats=asset->recovery->r6_stats;
        if(!stats){
            stats=PTR(I,2);
        }
        if(!r->error){
            fill(rt,r,1,2,0,stats);
            if(!win64&&F<=8&&!r->error)r->error=e17bn_r6(rt,s,r,asset->recovery->r6,stats);
            if(!r->error)r->error=e17bw_r6(rt,s,r,asset->recovery->r6,stats,win64);
            if(diag&&!r->error){
                I values[2]={0,0};
                if(rt->sync&&rt->read_bytes&&!rt->sync(rt->user)&&
                   !rt->read_bytes(rt->user,values,stats,sizeof values))
                    fprintf(stderr,"RegAlloc unified adapter=R17+R6 status=ran auxiliary=%lld committed=%lld\n",
                        (long long)values[0],(long long)values[1]);
                else fprintf(stderr,"RegAlloc unified adapter=R17+R6 status=ran\n");
            }
        }}
    if (win64 && B == 1 && !r->error && asset && asset->recovery)
    capture_allocation_buffer(rt, "r6_home.i64", home, (size_t)V * sizeof(I));
    if(asset&&asset->recovery&&!r->error){
        r->error=e17bo_g2b(rt,s,r,win64);
        if(diag&&!r->error)fprintf(stderr,"RegAlloc unified adapter=G2-affinity status=ran\n");
    }
    if (win64 && B == 1 && !r->error && asset && asset->recovery)
    capture_allocation_buffer(rt, "g2_home.i64", home, (size_t)V * sizeof(I));
    if(asset&&asset->recovery&&!r->error){
  /* g4b17r-fixed maps to Python g4b13-joint -> g4b12-repack.  Preserve
   * that qualified static selector; learned G4B12 remains active elsewhere. */
        const float *g4b12=(asset->recovery->fixed?NULL:asset->recovery->g4b12_cost);
        if(g4b12||asset->recovery->fixed){
            r->error=e17bo_global_live_target(rt,s,r,g4b12,win64);
            if(diag&&!r->error)fprintf(stderr,"RegAlloc unified adapter=G4B12-global-live status=ran\n");
        }
        if(!r->error&&win64&&B==1)capture_allocation_snapshot(rt,r,"global_");
    }

}

static void run_unified_regalloc_postlayout(const E2Runtime *rt,const E2SSA *s,E2Result *r,
    const BackendOptimizationAssets *asset)
{
    if(asset&&asset->recovery&&asset->recovery->g2_ranker&&!r->error){
        r->error=e17bo_g2c(rt,s,r,asset->recovery->g2_ranker);
        if(!r->error&&getenv("NCC_REGALLOC_BANK_TRACE"))
            fprintf(stderr,"RegAlloc unified adapter=G2C-phi status=ran\n");
    }
}
