static int optimize_ssa(const E2Runtime*rt,E2FinalSSA*f,E2Result*out){
    if(!rt||!f||!out)return 1;
    memset(out,0,sizeof *out);
    E2Result*r=out;
    E2SSA*s=&f->ssa;
    I B=s->B,C=s->C,E=s->E,P=s->P;
    I*rows=(I*)s->rows,*args=(I*)s->args,*mem=(I*)s->mem,*phi=(I*)s->phi;
    unsigned char*live=(unsigned char*)s->live,*active=f->active;
    U*status=(U*)s->producer;
    const I*counts=s->counts,*event=s->order;
    I *value=PTR(I,B*C),*rank=PTR(I,B*C),*keys=PTR(I,B*C),*sorted=PTR(I,
        B*C),*perm=PTR(I,B*C),*tmp=PTR(I,B*C),*ptmp=PTR(I,B*C),*order=PTR(I,
        B*C),*order2=PTR(I,B*C),*heads=PTR(I,B*C),*rep=PTR(I,B*C),*rep2=PTR(I,B*C);
    unsigned char*good=PTR(unsigned char,B*C),*pure=PTR(unsigned char,B*C);
    U*seed=PTR(U,B*C),*next=PTR(U,B*C),*bad=PTR(U,B);
    for(int k=0;k<3;k++){
        RUN(ncc_e2_opt_fold,C,B,&C,&counts,&rows,&args,&mem,&live,&status,&value,&good);
        RUN(ncc_e2_opt_fold_apply,C,B,&C,&good,&value,&rows,&args);
    }
    fill(rt,out,B,C,C,rank);
    RUN(ncc_e2_opt_rank,E,B,&C,&E,&counts,&event,&rank,&status);
    RUN(ncc_e2_opt_pure,C,B,&C,&counts,&rows,&args,&mem,&live,&rank,&status,&pure);
    sort(rt,out,B,C,rank,sorted,order,tmp,ptmp);
    for(I field=6;field>=0;field--){
        RUN(ncc_e2_opt_keys,C,B,&C,&field,&order,&rows,&args,&keys);
        sort(rt,out,B,C,keys,sorted,perm,tmp,ptmp);
        RUN(ncc_e2_gather,C,B,&C,&order,&perm,&order2);
        I*t=order;
        order=order2;
        order2=t;
    }
    RUN(ncc_e2_opt_heads,C,B,&C,&order,&rows,&args,&pure,&heads);
    scan(rt,out,B,C,1,heads,sorted,tmp);
    RUN(ncc_e2_opt_cse_rep,C,B,&C,&order,&sorted,&rep);
    I L=C>P?C:P,remap_mem=1;
    RUN(ncc_e2_opt_apply,L,B,&C,&P,&remap_mem,&counts,&rep,&args,&mem,&phi,&f->rep,&active,&live,&status);
    fill_u(rt,out,B,C,0,seed);
    fill_u(rt,out,B,1,0,bad);
    I M=C*32>P?C*32:P;
    RUN(ncc_e2_opt_seed,M,B,&C,&P,&counts,&args,&phi,&pure,&live,&seed,&status);
    for(I i=0;i<C&&i<128;i++){
        copy(rt,out,next,seed,(size_t)B*C*4);
        RUN(ncc_e2_opt_dep,C*2,B,&C,&counts,&args,&pure,&live,&seed,&next,&status);
        U*t=seed;
        seed=next;
        next=t;
    }
    RUN(ncc_e2_opt_residual,C*2,B,&C,&counts,&args,&pure,&live,&seed,&bad,&status);
    RUN(ncc_e2_opt_dead,C,B,&C,&pure,&seed,&bad,&live);
    RUN(ncc_e2_opt_identity,C,B,&C,&counts,&rows,&args,&mem,&live,&status,&rep);
    for(I i=1;i<=C;i*=2){
        RUN(ncc_e2_ssa_jump,C,B,&C,&rep,&rep2,&status);
        I*t=rep;
        rep=rep2;
        rep2=t;
    }
    RUN(ncc_e2_ssa_alias_check,C,B,&C,&rep,&status);
    remap_mem=0;
    RUN(ncc_e2_opt_apply,L,B,&C,&P,&remap_mem,&counts,&rep,&args,&mem,&phi,&f->rep,&active,&live,&status);
    RUN(ncc_e2_opt_verify,L,B,&C,&P,&counts,&rows,&args,&phi,&mem,&live,&status);
    int rc=out->error;
    int x=e2_release(rt,out);
    return rc?rc:x;
}
