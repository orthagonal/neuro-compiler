/* Device buffers remain owned by the enclosing E2Result.
 * The returned view borrows them until e2_release. */
typedef struct {
    I *rcount;
    I *begin;
    I *end;
    I *owner;
    I *bank;
    I *width;
    I *block;
    I *defpos;
    I *first;
    I *last;
    I *objsize;
    I *objowner;
    I *degrees;
    I *cursor;
    I *ptr;
    I *succ;
    U *status;
    U *use;
    U *defs;
    U *eu;
    U *li;
    U *lo;
    U *alt;
}
RegisterLiveness;

static void compute_register_liveness(
    const E2Runtime *rt, E2Result *r, I B, I C, I K, I F, I G, I P, I O, I V, I W,
    const I *counts, const I *args, const I *edges, const I *blocks,
    const I *phi, const I *rows, const unsigned char *live, const U *producer,
    I *blockoff, I *total, I *headers, I *operands, U *ms, U *errors,
    I *scanout, I *scanbuf, int win64, RegisterLiveness *out)
{
 /* RA counts are copied from the existing device AoS counts. */
    I *rcount=PTR(I,B*3);
    RUN(ncc_e2_ra_counts,B,1,&B,&counts,&rcount);
    I *begin=r->begin=PTR(I,B*V),*end=r->end=PTR(I,B*V),*owner=r->owner=PTR(I,
        B*V),*bank=r->bank=PTR(I,B*V),*width=r->width=PTR(I,B*V),*block=PTR(I,
        B*V),*defpos=PTR(I,B*V),*first=PTR(I,B*K),*last=PTR(I,B*K),*objsize=PTR(I,
        B*C),*objowner=PTR(I,B*C),*degrees=PTR(I,B*K),*cursor=PTR(I,
        B*K),*ptr=PTR(I,B*(K+1)),*succ=PTR(I,B*(G?G:1));
    U *status=r->ra_status=PTR(U,B),*use=PTR(U,B*K*W),*defs=PTR(U,
        B*K*W),*eu=PTR(U,B*K*W),*li=r->live_in=PTR(U,B*K*W),*lo=r->live_out=PTR(U,
        B*K*W),*alt=PTR(U,B*K*W);
    fill_u(rt,r,B,1,0,status);
    fill_u(rt,r,B,1,0,errors);
    fill(rt,r,B,V,LLONG_MAX,begin);
    fill(rt,r,B,V,0,end);
    fill(rt,r,B,V,-1,owner);
    fill(rt,r,B,V,-1,block);
    fill(rt,r,B,V,0,bank);
    fill(rt,r,B,V,0,width);
    RUN(ncc_e2_first_last,K,B,&K,&blockoff,&first,&last);
    fill(rt,r,B,C,0,objsize);
    fill(rt,r,B,C,-1,objowner);
    fill(rt,r,B,K,0,degrees);
    fill(rt,r,B,K,0,cursor);
    fill_u(rt,r,B,K*W,0,use);
    fill_u(rt,r,B,K*W,0,defs);
    fill_u(rt,r,B,K*W,0,eu);
    fill_u(rt,r,B,K*W,0,li);
    fill_u(rt,r,B,K*W,0,lo);
    fill_u(rt,r,B,K*W,0,alt);
    RUN(ncc_e2_ra_definitions,O,B,&O,&V,&K,&F,&total,&headers,
        &producer,&ms,&status,&begin,&end,&owner,&block,&bank,&width,
        &first,&last,&objsize,&objowner);
    if(win64&&B==1)capture_allocation_snapshot(rt,r,"defs_");
    copy(rt,r,defpos,begin,(size_t)B*V*8);
    RUN(ncc_e2_ra_uses,O*32,B,&C,&O,&V,&K,&W,&total,&headers,
        &operands,&args,&defpos,&block,&producer,&ms,&status,&begin,
        &end,&use,&defs,&objsize,&objowner,&errors);
    if(win64&&B==1)capture_allocation_snapshot(rt,r,"uses_");
    RUN(ncc_e2_ra_edge_count,G,B,&G,&K,&rcount,&edges,&blocks,&producer,&ms,&status,&degrees,&errors);
    RUN(ncc_e2_ra_merge,B,1,&B,&status,&errors);
    exclusive(rt,r,B,K,degrees,ptr,scanout,scanbuf);
    RUN(ncc_e2_ra_edge_scatter,G,B,&G,&K,&rcount,&edges,&ptr,&cursor,&succ,&producer,&ms,&status);
    RUN(ncc_e2_ra_phi_uses,P,B,&P,&C,&V,&K,&W,&rcount,&phi,&rows,&live,&defpos,&first,&last,&producer,&ms,&status,&begin,&end,&eu,&errors);
    RUN(ncc_e2_ra_merge,B,1,&B,&status,&errors);
    U *old=li,*next=alt;
    for(I i=0;i<=K;i++){
        RUN(ncc_e2_ra_live_round,K*W,B,&K,&G,&W,&ptr,&succ,&use,&defs,&eu,&producer,&ms,&status,&old,&next,&lo);
        if(i==K)RUN(ncc_e2_ra_live_check,K*W,B,&K,&W,&old,&next,&producer,&ms,&status,&errors);
        U*t=old;
        old=next;
        next=t;
    }
    if(old!=li)copy(rt,r,li,old,(size_t)B*K*W*4);
    RUN(ncc_e2_ra_merge,B,1,&B,&status,&errors);
    RUN(ncc_e2_ra_interval_hulls,V,B,&K,&V,&W,&li,&lo,&first,&last,&owner,&begin,&end);
    if(win64&&B==1)capture_allocation_snapshot(rt,r,"hull_");

 /* Snapshot the allocator inputs, not the SSA row mask. */
    if (win64 && B == 1 && !r->error && getenv("NCC_RA_CAPTURE_DIR")) {
        const size_t bytes = (size_t)K * W * sizeof(U);
        capture_allocation_buffer(rt, "live_in.u32", li, bytes);
        capture_allocation_buffer(rt, "live_out.u32", lo, bytes);
        capture_allocation_buffer(rt, "edge_uses.u32", eu, bytes);
        capture_allocation_buffer(rt, "uses.u32", use, bytes);
        capture_allocation_buffer(rt, "definitions.u32", defs, bytes);
    }
    out->rcount = rcount;
    out->begin = begin;
    out->end = end;
    out->owner = owner;
    out->bank = bank;
    out->width = width;
    out->block = block;
    out->defpos = defpos;
    out->first = first;
    out->last = last;
    out->objsize = objsize;
    out->objowner = objowner;
    out->degrees = degrees;
    out->cursor = cursor;
    out->ptr = ptr;
    out->succ = succ;
    out->status = status;
    out->use = use;
    out->defs = defs;
    out->eu = eu;
    out->li = li;
    out->lo = lo;
    out->alt = alt;
}
