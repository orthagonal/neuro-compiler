/* Resolve branch widths using the existing device scan and relaxation rounds. */
static I *relax_machine_branches(
    const E2Runtime *rt, E2Result *r, I B, I M, int rounds,
    I *n, I *h, I *ll, I *sl, I *target, I *offset,
    unsigned char *iswide, unsigned char *valid, U *status,
    I *scanout, I *scanbuf)
{
    I *inc=scanout;
    for(int round=0;round<=rounds;round++){
        RUN(ncc_e2_encode_lengths,M,B,&M,&n,&ll,&sl,&iswide,&valid,&scanout);
        I *x=scanout,*y=scanbuf;
        for(I step=1;step<M;step*=2){
            RUN(ncc_e2_encode_scan,M,B,&M,&step,&n,&h,&x,&y);
            I *v=x;
            x=y;
            y=v;
        }
        inc=x;
        RUN(ncc_e2_encode_offsets,M,B,&M,&n,&ll,&sl,&iswide,&inc,&offset);
        int final=round==rounds;
        RUN(ncc_e2_encode_relax,M,B,&M,&n,&h,&ll,&sl,&target,&offset,&valid,&iswide,&status,&final);
    }
    return inc;
}
