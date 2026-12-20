/* Baseline placement followed by the unified RegAlloc bank's home actions.
 * All returned pointers borrow device storage owned by E2Result. */
typedef struct {
    I *calls;
    I *home;
    I *endkeys;
    I *candidate;
    I *cross;
    I *existing;
    I *prefix;
    I *suffix;
}
RegisterAssignments;

static void assign_registers(
    const E2Runtime *rt, const E2SSA *s, E2Result *r, const BackendOptimizationAssets *asset,
    int win64, int passes, I B, I O, I V, I K, I W, I F,
    const I *counts, const I *headers, const I *operands, I *total,
    const I *rows, const I *args, const I *phi, const unsigned char *live,
    const U *producer, U *ms, U *status,
    I *begin, I *end, I *owner, I *bank, I *width, I *block, I *first, I *last,
    I *objsize, I *objowner, U *li, U *lo, U *use, U *defs, U *eu,
    I *keys, I *sorted, I *perm, I *tmp, I *ptmp, I *gather,
    I *scanout, I *scanbuf, RegisterAssignments *out)
{
    I *calls=PTR(I,B*(O+1)),*home=r->home=PTR(I,B*V),*endkeys=PTR(I,
        B*V),*candidate=PTR(I,B*V),*cross=PTR(I,B*V),*existing=PTR(I,
        B*V),*prefix=PTR(I,B*V),*suffix=PTR(I,B*V);
    RUN(ncc_e2_call_flags,O,B,&O,&total,&headers,&gather);
    exclusive(rt,r,B,O,gather,calls,scanout,scanbuf);
    fill(rt,r,B,V,-1,home);
    for(I i=0;i<2*passes;i++){
        I pass=i%passes;
        RUN(ncc_e2_ra_candidates,V,B,&pass,&O,&V,&begin,
            &end,&owner,&bank,&home,&calls,&producer,&ms,&status,&keys,
            &endkeys,&candidate,&cross,&existing);
        sort(rt,r,B,V,keys,sorted,perm,tmp,ptmp);
        RUN(ncc_e2_gather,V,B,&V,&endkeys,&perm,&gather);
        if(i>=passes){
            RUN(ncc_e2_ra_filter_prepare,V,B,&V,&sorted,&perm,&gather,&home,&suffix);
            scan(rt,r,B,V,2,suffix,prefix,scanbuf);
            RUN(ncc_e2_ra_filter_apply,V,B,&V,&sorted,&perm,&gather,&prefix,&home,&candidate);
        }
        scan(rt,r,B,V,1,gather,prefix,scanbuf);
        RUN(ncc_e2_gather,V,B,&V,&existing,&perm,&gather);
        scan(rt,r,B,V,2,gather,suffix,scanbuf);
        RUN(ncc_e2_ra_choose,V,B,&O,&V,&perm,&sorted,&prefix,&suffix,&endkeys,&begin,&owner,&candidate,&home);
    }
    run_unified_regalloc_bank(rt,s,r,asset,win64,B,O,V,K,W,F,
        counts,headers,operands,total,rows,phi,live,begin,end,owner,bank,width,
        block,first,last,objsize,objowner,li,lo,use,defs,eu,home);
    out->calls = calls;
    out->home = home;
    out->endkeys = endkeys;
    out->candidate = candidate;
    out->cross = cross;
    out->existing = existing;
    out->prefix = prefix;
    out->suffix = suffix;
}
