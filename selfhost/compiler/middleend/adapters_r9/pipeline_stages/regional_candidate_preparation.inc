/* Own regional scratch until machine emission has consumed the schedule. */
typedef struct {
    E2Result storage;
    RegionalCandidates auto_cand;
    InlineTileWorkspace auto_work;
    LiveSchedulingAssets guarded;
    int auto_region;
}
RegionalPreparation;

static int prepare_regional_candidates(const E2Runtime*rt,E2Compilation*c,E2SSA*s,
    const BackendOptimizationAssets*a,const E17AUSource*source,RegionalPreparation*prep,
    const LiveSchedulingAssets**schedule_out,RegionalCandidates**cand_out,InlineTileWorkspace**work_out,
    int*tile_out,I*tiles_out,const char**stage){
    const LiveSchedulingAssets*schedule=*schedule_out;
    RegionalCandidates*cand=*cand_out;
    InlineTileWorkspace*work=*work_out;
    int tile=*tile_out,rc=0;
    I tiles=*tiles_out;
    *stage="regional candidate preparation";
    if((rc=report_stage_start(rt,*stage)))return rc;
#ifdef NCC_R20_INLINE
 /* Ordinary Win64: allocate from the post-R20 SSA capacity, not the stale
  * frontend extent. Schedule only the GPU-compacted, structurally eligible
  * graph extent; all original R19 model/proof/splice steps remain unchanged. */
    if(source&&!cand&&!work&&schedule&&a->recovery&&a->recovery->k5){
        E2Result*r=&prep->storage;
        I Q=3*s->C;
        int cap=12;
        prep->auto_cand.C=cap;
        prep->auto_cand.op=PTR(int,Q*cap);
        prep->auto_cand.width=PTR(int,Q*cap);
        prep->auto_cand.value=PTR(I,Q*cap);
        prep->auto_cand.ref=PTR(int,Q*cap*2);
        prep->auto_cand.count=PTR(int,Q);
        prep->auto_cand.ids=PTR(I,Q*cap);
        prep->auto_cand.leaf=PTR(I,Q*2);
        prep->auto_cand.reason=PTR(I,Q);
        prep->auto_cand.meta=PTR(I,Q*7);
        prep->auto_cand.keep=PTR(I,Q*cap);
        prep->auto_cand.prefix=PTR(I,Q);
        prep->auto_work.length=PTR(I,Q);
        prep->auto_work.code=PTR(unsigned char,Q*cap*64);
        prep->auto_work.proposal=PTR(I,Q*5);
        prep->auto_work.chosen=PTR(I,Q);
        if(r->error){
            rc=r->error;
            return rc;
        }
        rc=discover_regional_candidates(rt,s,&prep->auto_cand);
        if(rc)return rc;
        rc=r20_region_filter(rt,s,&prep->auto_cand);
        if(rc)return rc;
        I count=Q; /* scalar compacted allocation extent, never a graph or decision */
        if(rt->read_capacity){
            rc=rt->read_capacity(rt->user,&count,prep->auto_cand.prefix+Q-1);
            if(rc)return rc;
            if(count<0||count>Q){
                rc=1;
                return rc;
            }}
        if(getenv("NCC_DIAGNOSTIC_STAGES"))fprintf(stderr,"R19 regional admitted capacity: %lld\n",count);
        if(count){
            tile=24;
            tiles=(count+tile-1)/tile;
            rc=e12_prepare_tiles_target(rt,rt,rt,Q,&prep->auto_cand,tile,tiles,&prep->auto_work,a->recovery->k5,1);
            if(rc)return rc;
            cand=&prep->auto_cand;
            work=&prep->auto_work;
            prep->auto_region=1;
        }
    }else
#endif
 /* Retain explicit legacy path and its original capacity contract. */
    if(cand&&work&&a->recovery&&a->recovery->k5&&s->C<640&&schedule){
        rc=discover_regional_candidates(rt,s,cand);
        if(!rc)rc=e12_prepare_tiles_target(rt,rt,rt,3*s->C,cand,tile,tiles,work,a->recovery->k5,1);
        if(rc)return rc;
        E2Result*r=&c->final.storage;
        I C=s->C,Q=3*C,cap=cand->C,*guard=PTR(I,C);
        fill(rt,r,1,C,0,guard);
        RUN(ncc_bn_protect,Q,1,&C,&Q,&cap,&cand->reason,&cand->count,&cand->ids,&work->length,&guard);
        if(r->error){
            rc=r->error;
            return rc;
        }
        prep->guarded=*schedule;
        prep->guarded.region_guard=guard;
        prep->guarded.identity_guard=1;
        schedule=&prep->guarded;
    }else{
        cand=NULL;
        work=NULL;
    }
    *schedule_out=schedule;
    *cand_out=cand;
    *work_out=work;
    *tile_out=tile;
    *tiles_out=tiles;
    return 0;
}
