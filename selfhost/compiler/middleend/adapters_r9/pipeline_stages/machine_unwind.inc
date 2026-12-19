typedef struct {unsigned char*bytes,*valid;
    I stride;
}
BAUnwind;
/* Produce target-specific unwind metadata after final instruction layout. */
static void emit_machine_unwind(
    const E2Runtime *rt, E2Result *r, BAUnwind *uw, const BackendOptimizationAssets *asset,
    I B, I F, I M, int probes, const I *frame, const I *saved, I *nf,
    I *h, I *a, I *ranges, I *offset, I *flag, I *n,
    I *ll, I *sl, unsigned char *iswide, unsigned char *valid)
{
    if(uw&&!r->error){
        uw->stride=asset&&asset->recovery?64:20;
        uw->bytes=PTR(unsigned char,B*F*uw->stride);
        uw->valid=PTR(unsigned char,B);
        U*bad=PTR(U,B);
        RUN(ncc_ba_mask_nf,1,B,&valid,&nf);
        RUN(ncc_e2_encode_lengths,M,B,&M,&n,&ll,&sl,&iswide,&valid,&flag);
        if(!r->error)r->error=uw->stride==64?e17bs_unwind(rt,
            B,F,M,probes,frame,saved,nf,h,a,ranges,offset,flag,n,uw->bytes,
            bad,uw->valid):e17ax_unwind(rt,B,F,M,probes,frame,saved,
            nf,h,a,ranges,offset,flag,n,uw->bytes,bad,uw->valid);
    }
}
