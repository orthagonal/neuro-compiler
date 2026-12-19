/* Reuse spill slots, lay out frames and materialize physical MIR.
 * Device allocations remain owned by r. The resulting views are stored in r. */
static void layout_frame_and_emit_physical_mir(
    const E2Runtime *rt, const E2SSA *s, E2Result *r, const BackendOptimizationAssets *asset,
    int win64, I B, I C, I O, I V, I K, I F, I P, I R, I G,
    const I *counts, const I *phi, const I *rows, const I *args,
    const I *edges, const I *blocks, const unsigned char *live, const U *producer,
    I *headers, I *operands, I *total, I *blockoff, I *abi, U *ms, U *errors, U *status,
    I *rcount, I *begin, I *end, I *owner, I *bank, I *width, I *block,
    I *first, I *last, I *objsize, I *objowner, I *home, I *candidate,
    I *cross, I *existing, I *keys, I *sorted, I *perm, I *tmp, I *ptmp,
    I *gather, I *scanout, I *scanbuf)
{
 /* R17 consolidated RegAlloc runs at the R6 transaction boundary. */
    I *sizes=PTR(I,B*R),*offset=PTR(I,B*(R+1)),*base=PTR(I,
        B*F),*objfirst=PTR(I,B*F),*record=r->record=PTR(I,B*R),*frame=r->frame=PTR(I,
        B*F),*saved=r->saved=PTR(I,B*F),*moves=r->moves=PTR(I,B*P*8);
    unsigned char *tied=r->tied=PTR(unsigned char,B*O),*mask=r->move_mask=PTR(unsigned char,B*P),*valid=r->valid=PTR(unsigned char,B);
 /* Round4 spill reuse and round3 phi scratch are stable GPU transactions in
  * the Python allocator.  Reuse the post-allocation RA buffers here rather
  * than introducing host-side payloads or another allocation family. */
    fill(rt,r,B,V,0,cross);
    if(P){
        RUN(ncc_e2_ra_reuse_mark,P,B,&P,&C,&phi,&rcount,&cross);
        if(win64&&B==1)capture_allocation_buffer(rt,"reuse_mark.i64",cross,(size_t)V*8);
    }
    RUN(ncc_e2_ra_reuse_keys,V,B,&O,&V,&K,&C,&P,&owner,&block,
        &begin,&end,&home,&first,&last,&cross,&rows,&bank,&width,
        &objsize,&objowner,&phi,&live,&rcount,&keys,&candidate,&existing);
    sort(rt,r,B,V,keys,sorted,perm,tmp,ptmp);
    RUN(ncc_e2_ra_reuse_heads,V,B,&V,&sorted,&perm,&candidate,&existing,&begin,&end,&gather);
    scan(rt,r,B,V,1,gather,gather,ptmp);
    RUN(ncc_e2_ra_reuse_map,V,B,&V,&perm,&gather,&candidate,&existing);
    copy(rt,r,cross,candidate,(size_t)B*V*8);
    if(P){
        RUN(ncc_e2_ra_phi_prepare,P,B,&C,&P,&K,&V,&phi,&rows,&live,&owner,&home,&rcount,&mask,&keys);
        if(win64&&B==1){
            capture_allocation_buffer(rt,"phi_good.u8",mask,(size_t)P);
            capture_allocation_buffer(rt,"phi_keys1.i64",keys,(size_t)P*8);
        }
        sort(rt,r,B,P,keys,sorted,perm,tmp,ptmp);
        RUN(ncc_e2_ra_phi_heads,P,B,&P,&sorted,&perm,&gather);
        scan(rt,r,B,P,1,gather,gather,ptmp);
        RUN(ncc_e2_ra_phi_rank,P,B,&P,&perm,&gather,&candidate);
        RUN(ncc_e2_ra_phi_keys,P,B,&C,&P,&V,&phi,&owner,&mask,&candidate,&keys);
        if(win64&&B==1){
            capture_allocation_buffer(rt,"phi_rank.i64",candidate,(size_t)P*8);
            capture_allocation_buffer(rt,"phi_keys2.i64",keys,(size_t)P*8);
        }
        sort(rt,r,B,P,keys,sorted,perm,tmp,ptmp);
        RUN(ncc_e2_ra_phi_heads,P,B,&P,&sorted,&perm,&gather);
        scan(rt,r,B,P,1,gather,gather,ptmp);
        RUN(ncc_e2_ra_phi_map,P,B,&P,&perm,&gather,&mask,&candidate,&mask);
    }
    if(win64&&B==1){
        capture_allocation_buffer(rt,"reuse_map.i64",cross,(size_t)V*8);
        capture_allocation_buffer(rt,"reuse_keep.i64",existing,(size_t)V*8);
        capture_allocation_buffer(rt,"phi_map.i64",candidate,(size_t)P*8);
        capture_allocation_buffer(rt,"phi_keep.u8",mask,(size_t)P);
    }
    RUN(ncc_e2_ra_layout_records,R,B,&C,&V,&P,&F,&R,&owner,
        &home,&bank,&width,&objsize,&objowner,&phi,&rows,&live,&rcount,
        &existing,&mask,&keys,&sizes);
    sort(rt,r,B,R,keys,sorted,perm,tmp,ptmp);
    RUN(ncc_e2_gather,R,B,&R,&sizes,&perm,&gather);
    exclusive(rt,r,B,R,gather,offset,scanout,scanbuf);
    fill(rt,r,B,F,0,base);
    fill(rt,r,B,F,-1,objfirst);
    fill(rt,r,B,F,0,frame);
    fill(rt,r,B,F,0,saved);
    fill(rt,r,B,R,-1,record);
    RUN(ncc_e2_ra_group_starts,R,B,&C,&V,&R,&F,&sorted,&offset,&base,&objfirst);
    RUN(ncc_e2_ra_layout_finish,(R>O?R:O),B,&C,&V,&P,&F,
        &R,&O,&K,&perm,&sorted,&offset,&base,&objfirst,&home,&owner,
        &bank,&width,&objsize,&objowner,&headers,&operands,&total,
        &phi,&rows,&live,&rcount,&producer,&ms,&status,&record,&frame,
        &saved,&tied,&moves,&mask);
    {I zero=0,phi_base=V+C;
        RUN(ncc_e2_ra_apply_map,V,B,&V,&R,&zero,&cross,&record);
        if(P)RUN(ncc_e2_ra_apply_map,P,B,&P,&R,&phi_base,&candidate,&record);
    }
    if(P)RUN(ncc_e2_ra_direct_mask,P,B,&C,&V,&P,&K,&R,&phi,&rows,&rcount,&home,&bank,&width,&record,&mask,&producer,&ms,&status);
    if(!win64)RUN(ncc_bs_sysv_frame,F,B,&F,&saved);
    RUN(ncc_e2_ra_valid,B,1,&B,&producer,&ms,&status,&valid);
 /* Count / scan / write physical MIR. All phi snapshots and commits are
  * ordered by the original edge/task keys. No CPU access to selected homes. */
    I GG=G?G:1,T=2*P+GG,H=8*O+104*C+4*P+GG;
    r->Gphys=GG;
 /* Keep the existing capacity contract for other runtime adapters and batched
  * paths. Win64 production uses one translation unit and exact scalar bounds. */
    int compact_physical=win64&&B==1&&rt->read_capacity!=NULL;
    if((!compact_physical&&B*H>8947848)||B*T>32000000){
        r->error=1;
    }
    I *edge_routes=r->edge_routes=PTR(I,B*GG*2),*edgekeys=PTR(I,
        B*GG),*sortededges=PTR(I,B*GG),*edgeperm=PTR(I,B*GG),*edge_active=r->edge_active=PTR(I,
        B*GG),*edgeoff=PTR(I,B*(GG+1));
    I LL=T>GG?T:GG;
    if(O>LL)LL=O;
    I *rwtmp=PTR(I,B*LL),*rwptmp=PTR(I,B*LL),*rwscan=PTR(I,
        B*LL),*rwscanbuf=PTR(I,B*LL),*rwlen=PTR(I,B*T),*taskkeys=PTR(I,
        B*T),*sortedtasks=PTR(I,B*T),*taskperm=PTR(I,B*T),*taskoff=PTR(I,
        B*(T+1)),*bodylen=PTR(I,B*O),*bodyoff=PTR(I,B*(O+1));
    I *ph=PTR(I,compact_physical?16:B*H*16),*pa=PTR(I,compact_physical?14:B*H*14),*pn=r->phys_count=PTR(I,
        B),*pb=r->phys_blocks=PTR(I,B*(K+GG+1)),*pf=r->phys_functions=PTR(I,B*(K+GG));
    unsigned char *pv=r->phys_valid=PTR(unsigned char,B),*active=r->active_blocks=PTR(unsigned char,B*(K+GG));
    I *bscratch=PTR(I,B*O*30),*escratch=PTR(I,B*T*16),*estate=PTR(I,B*T);
    fill(rt,r,B,GG*2,-1,edge_routes);
    if(G)copy(rt,r,edge_routes,edges,(size_t)B*G*2*8);
    fill(rt,r,B,GG,0,edge_active);
    fill_u(rt,r,B,1,0,errors);
    RUN(ncc_e2_rw_edge_keys,GG,B,&GG,&K,&rcount,&edge_routes,&valid,&edgekeys);
    sort(rt,r,B,GG,edgekeys,sortededges,edgeperm,rwtmp,rwptmp);
    RUN(ncc_e2_rw_edge_plan,T,B,&C,&V,&K,&GG,&P,&T,&phi,
        &rows,&rcount,&mask,&home,&sortededges,&edgeperm,&valid,
        &taskkeys,&rwlen,&edge_active,&errors);
    RUN(ncc_e2_rw_edge_jumps,GG,B,&GG,&P,&T,&edge_active,&taskkeys,&rwlen);
    sort(rt,r,B,T,taskkeys,sortedtasks,taskperm,rwtmp,rwptmp);
    RUN(ncc_e2_gather,T,B,&T,&rwlen,&taskperm,&rwtmp);
    exclusive(rt,r,B,T,rwtmp,taskoff,rwscan,rwscanbuf);
    RUN(ncc_e2_edge_offsets,GG+1,B,&GG,&P,&T,&sortedtasks,&taskoff,&edgeoff);
    for(int emit=0;emit<2;emit++){
        if(emit&&compact_physical&&!r->error){
            I bound=H;
            int rc=physical_capacity(rt,bound,bodyoff+O,taskoff+T,&H);
            if(rc||H>8947848){
                fprintf(stderr,"physical MIR allocation bounds rejected rc=%d rows=%lld bound=%lld\n",rc,H,bound);
                r->error=rc?rc:1;
            }
            else {
                ph=PTR(I,H*16);
                pa=PTR(I,H*14);
                if(!r->error&&getenv("NCC_DIAGNOSTIC_STAGES"))fprintf(stderr,"physical MIR capacity: %lld -> %lld rows\n",bound,H);
            }
        }
        RUN(ncc_e2_rw_body_pass,O,B,&C,&O,&V,&K,&GG,&R,&H,
            &total,&headers,&operands,&home,&bank,&width,&record,&rows,
            &args,&abi,&sortededges,&edgeperm,&edgeoff,&valid,&bodyoff,
            &bodylen,&ph,&pa,&errors,&emit,&bscratch);
        if(!emit)exclusive(rt,r,B,O,bodylen,bodyoff,rwscan,rwscanbuf);
    }
    r->H=H;
    r->phys_headers=ph;
    r->phys_operands=pa;
    RUN(ncc_e2_rw_edge_emit,T,B,&C,&V,&K,&GG,&P,&R,&T,&O,
        &H,&taskperm,&taskoff,&bodyoff,&phi,&rows,&edge_routes,&blocks,
        &home,&bank,&width,&record,&sortedtasks,&valid,&ph,&pa,&errors,
        &escratch,&estate,&mask);
    RUN(ncc_e2_rw_finish,(K>GG?K:GG)+1,B,&B,&O,&H,&K,&GG,
        &T,&bodyoff,&taskoff,&blockoff,&edgeoff,&edge_routes,&blocks,
        &valid,&errors,&pn,&pv,&pb,&pf,&status);
    RUN(ncc_e2_active_blocks,K+GG,B,&K,&GG,&rcount,&edge_active,&active);
    if(win64&&B==1&&!r->error)capture_allocation_snapshot(rt,r,"preframe_");
    if(asset&&asset->recovery&&asset->recovery->g2_ranker&&!r->error)r->error=e17bo_g2c(rt,s,r,asset->recovery->g2_ranker);
    if(win64&&B==1&&!r->error)capture_allocation_snapshot(rt,r,"postg2_");
    if(win64&&!r->error){
        I *res=PTR(I,B*F),*downs=PTR(I,B*F),*ups=PTR(I,B*F),*ncalls=PTR(I,B*F),*net=PTR(I,B*H),*ns=PTR(I,B*H);
        U*bad=PTR(U,B);
        if(!r->error)r->error=e17ax_outgoing(rt,B,F,H,pn,ph,pa,frame,pv,res,downs,ups,ncalls,net,ns,bad);
        RUN(ncc_ba_frame_init_fixed,F,B,&F,&counts,&frame,&saved,&bad,&status);
        RUN(ncc_ba_frame_finish,1,B,&status,&pv,&pn);
  /* Python's Win64 pipeline exposes physical MIR after reserve_outgoing has
   * converted paired 137/138 stack adjustments to omitted 134 self-copies.
   * Keep a diagnostic-only witness at the same boundary so migration audits
   * do not compare pre-normalization native rows with post-normalization
   * Python rows.  Production compilation never reads this capture. */
        if(!r->error)capture_allocation_snapshot(rt,r,"postabi_");
        if(getenv("NCC_DIAGNOSTIC_STAGES")&&rt->read_bytes){
            rt->sync(rt->user);
            for(I q=0;q<F;q++){
                I fv=0,sv=0;
                unsigned av=0;
                rt->read_bytes(rt->user,&fv,frame+q,8);
                rt->read_bytes(rt->user,&sv,saved+q,8);
                rt->read_bytes(rt->user,&av,status,4);
                if(av){
                    fprintf(stderr,"frame diagnostic f=%lld frame=%lld saved=0x%08x status=0x%08x\n",
                        (long long)q,(long long)fv,(unsigned)sv,av);
                    break;
                }}}
        if (!r->error && B == 1 && getenv("NCC_RA_CAPTURE_DIR")) {
            capture_allocation_buffer(rt, "mir_count.i64", total, sizeof(I));
            capture_allocation_buffer(rt, "physical_count.i64", pn, sizeof(I));
        }
        capture_final_allocation(rt,r);
    }
}
