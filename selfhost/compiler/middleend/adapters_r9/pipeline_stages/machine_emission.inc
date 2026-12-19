static int machine_run_mode(const E2Runtime*rt,const E2SSA*s,
    const E2Result*src,const E2MachineSymbols*sy,I N,I M,I TEXT,
    int rounds,E2Machine*m,BAUnwind*uw,const BackendOptimizationAssets*asset,
    I*changed,const RegionalCandidates*regional,InlineTileWorkspace*work){
    if(!rt||!s||!src||!sy||!sy->references||!sy->functions||!m||N<1||N>src->H||M<1||M>2000000||TEXT<1||TEXT>32000000||rounds<1||rounds>128)return 1;
    memset(m,0,sizeof *m);
    E2Result*r=&m->storage;
    I B=src->B,H=src->H,F=src->F,K=src->K+src->Gphys,K0=src->K,T=N+F,L=T>M?T:M;
    if(F>L)L=F;
    if(B*L>8000000||B*TEXT>64000000)return 1;
    m->B=B;
    m->N=N;
    m->M=M;
    m->F=F;
    m->K=K;
    m->TEXT=TEXT;
    I *keys=PTR(I,B*T),*length=PTR(I,B*T),*sorted=PTR(I,
        B*T),*perm=PTR(I,B*T),*tmp=PTR(I,B*L),*ptmp=PTR(I,B*L),*gather=PTR(I,
        B*L),*scanout=PTR(I,B*L),*scanbuf=PTR(I,B*L),*offs=PTR(I,B*(T+1));
    I *h=m->headers=PTR(I,B*M*8),*a=m->operands=PTR(I,B*M*21),*n=m->count=PTR(I,
        B),*rowmap=PTR(I,B*(N+1)),*labels=PTR(I,B*N*4),*blockmap=PTR(I,
        B*K),*ranges=PTR(I,B*(F+1)),*entry=PTR(I,B*F),*first=PTR(I,
        B*F),*firstblock=PTR(I,B*F),*nf=PTR(I,B),*scratch=PTR(I,B*T*5);
    U*status=m->status=PTR(U,B);
    unsigned char *valid=m->valid=PTR(unsigned char,B);
    const I *pc=src->phys_count,*ph=src->phys_headers,*pa=src->phys_operands,*frame=src->frame,*saved=src->saved,*blocks=s->blocks,*counts=s->counts,*physblocks=src->phys_blocks,*refs=sy->references,*fnmap=sy->functions;
    fill_u(rt,r,B,1,0,status);
    copy(rt,r,valid,src->phys_valid,B);
    if(sy->valid&&sy->status){
        const U*ss=sy->status;
        const unsigned char*sv=sy->valid;
        RUN(ncc_e2_symbol_valid,B,1,&B,&ss,&sv,&valid,&status);
    }
    RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);
    RUN(ncc_e2_machine_counts,B,1,&B,&counts,&nf);
    fill(rt,r,B,F,K0,entry);
    fill(rt,r,B,F,N,first);
    RUN(ncc_e2_machine_entry,K0,B,&K0,&F,&counts,&blocks,&valid,&entry);
    RUN(ncc_e2_machine_first,N,B,&N,&H,&F,&pc,&ph,&valid,&first);
    RUN(ncc_e2_machine_first_block,F,B,&N,&H,&K0,&F,&first,&ph,&entry,&firstblock);
    I *mutable_ph=src->phys_headers;
    if(uw&&B==1)RUN(ncc_r16_lower_mask,N,B,&N,&H,&pc,&mutable_ph,&pa,&valid,&status);
    int probes=uw!=NULL;
    for(int emit=0;emit<2;emit++){
        RUN(ncc_e2_lower_pass_scalar,T,B,&N,&H,&F,&T,&M,
            &pc,&ph,&pa,&nf,&frame,&saved,&refs,&fnmap,&valid,&keys,
            &length,&perm,&offs,&h,&a,&rowmap,&labels,&status,&entry,
            &firstblock,&emit,&scratch,&probes);
        if(!emit){
            sort(rt,r,B,T,keys,sorted,perm,tmp,ptmp);
            RUN(ncc_e2_gather,T,B,&T,&length,&perm,&gather);
            exclusive(rt,r,B,T,gather,offs,scanout,scanbuf);
            RUN(ncc_e2_machine_ranges,F+1,B,&N,&T,&F,&sorted,&offs,&ranges,&n);
            RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);
            fill(rt,r,B,N+1,-1,rowmap);
            fill(rt,r,B,N*4,-1,labels);
        }
    }
    if(uw&&B==1)RUN(ncc_r16_lower_restore,N,B,&N,&H,&M,&pc,&mutable_ph,&pa,&rowmap,&n,&h,&a,&valid,&status);
    RUN(ncc_e2_machine_sentinel,B,1,&B,&N,&pc,&n,&rowmap,&valid);
    RUN(ncc_e2_machine_blockmap,K,B,&N,&K,&physblocks,&rowmap,&blockmap);
    RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);
    capture_machine_snapshot(rt,m,"pre_e7_");
    changed=cleanup_machine_recipes(rt,r,m,src,asset,regional,changed,
        B,M,N,H,K,F,h,a,n,labels,blockmap,ranges,valid,status,ph,pa,pc,frame,saved,rowmap);
    unsigned char *wide=PTR(unsigned char,B*M*15),*shorter=PTR(unsigned char,B*M*15),*iswide=PTR(unsigned char,B*M);
    I *ll=PTR(I,B*M),*sl=PTR(I,B*M),*target=PTR(I,B*M),*sym=PTR(I,B*M),*reloc=PTR(I,B*M),*fix=PTR(I,B*M),*flag=PTR(I,B*M),*offset=PTR(I,B*M);
    int *cursor=PTR(int,B*M);
    if(uw&&B==1&&regional&&work&&!r->error){
        if(!changed){
            changed=PTR(I,F);
            fill(rt,r,B,F,0,changed);
        }
        RUN(ncc_r16_rotate_changed,M,1,&M,&F,&n,&h,&valid,&changed);
    }
    if(uw&&B==1)RUN(ncc_r16_encode_mask,M,B,&M,&n,&h,&valid);
    RUN(ncc_e2_encode_rows,M,B,&M,&K,&N,&n,&h,&a,&blockmap,
        &labels,&valid,&wide,&shorter,&ll,&sl,&target,&sym,&reloc,
        &fix,&iswide,&flag,&status,&cursor);
    if(uw&&B==1){
        RUN(ncc_r16_encode_restore,M,B,&M,&n,&h,&a,&valid,&wide,&shorter,&ll,&sl,&status,&cursor);
        RUN(ncc_r16_encoded_report,1,1,&M,&n,&h,&valid,&status);
    }
    if(uw&&regional&&work&&!r->error){
        I S=s->C,Q=3*S;
        int C=regional->C;
        if(changed)RUN(ncc_bn_mask_region,Q,1,&Q,&F,&regional->meta,&changed,&work->length);
        I *rf=PTR(I,S),*rl=PTR(I,S),*targeted=PTR(I,M),*winner=PTR(I,M);
        unsigned char*body=PTR(unsigned char,Q*(64*C+32));
        RUN(ncc_e12_init,S>M?S:M,1,&S,&M,&rf,&rl,&targeted,&winner);
        RUN(ncc_e12_map,M,1,&S,&M,&N,&H,&n,&pc,&h,&ph,&target,&valid,&rf,&rl,&targeted);
        RUN(ncc_ca_win_propose,Q,1,&S,&M,&N,&H,&F,&C,&n,
            &pc,&h,&ph,&ll,&sl,&target,&sym,&targeted,&valid,&rf,&rl,
            &s->rows,&src->home,&src->record,&src->owner,&src->bank,
            &src->width,&frame,&saved,&regional->op,&regional->count,
            &regional->ids,&regional->leaf,&regional->reason,&regional->meta,
            &regional->keep,&work->length,&work->code,&work->proposal,&body);
        RUN(ncc_e12_vote,Q,1,&Q,&work->proposal,&winner);
        RUN(ncc_e12_apply,Q,1,&Q,&C,&work->proposal,&winner,&body,&ll,&sl,&wide,&shorter,&work->chosen);
    }
    RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);
    capture_machine_snapshot(rt,m,"pre_relax_");
    I *inc=relax_machine_branches(rt,r,B,M,rounds,n,h,ll,sl,target,offset,
        iswide,valid,status,scanout,scanbuf);
    RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);
    I *size=m->fn_size=PTR(I,B*F),*padded=PTR(I,B*F),*base=m->fn_offsets=PTR(I,
        B*(F+1)),*prefix=m->rel_prefix=PTR(I,B*(M+1)),*rela=m->relocations=PTR(I,B*M*4);
    unsigned char*text=m->text=PTR(unsigned char,B*TEXT);
    RUN(ncc_e2_encode_sizes,F,B,&M,&F,&ranges,&inc,&valid,&size,&padded);
    exclusive(rt,r,B,F,padded,base,scanout,scanbuf);
    exclusive(rt,r,B,M,flag,prefix,scanout,scanbuf);
    unsigned char nop=uw?0:0x90;
    RUN(ncc_e2_fill_bytes,TEXT,B,&TEXT,&nop,&text);
    RUN(ncc_e2_encode_text,M*15,B,&M,&F,&TEXT,&n,&h,&ll,
        &sl,&iswide,&wide,&shorter,&target,&offset,&base,&sym,&reloc,
        &fix,&prefix,&valid,&text,&rela,&status);
    RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);
    capture_machine_snapshot(rt,m,"final_");
    emit_machine_unwind(rt,r,uw,asset,B,F,M,probes,frame,saved,nf,h,a,
        ranges,offset,flag,n,ll,sl,iswide,valid);
    if(r->error){
        int err=r->error;
        e2_release(rt,r);
        return err;
    }
    return 0;
}
int e2_machine_run(const E2Runtime*rt,const E2SSA*s,const E2Result*src,const E2MachineSymbols*sy,I N,I M,I TEXT,int rounds,E2Machine*m){
    return machine_run_mode(rt,s,src,sy,N,M,TEXT,rounds,m,NULL,NULL,NULL,NULL,NULL);
}
int e17bn_machine_run(const E2Runtime*rt,const E2SSA*s,const E2Result*src,
    const E2MachineSymbols*sy,I N,I M,I TEXT,int rounds,E2Machine*m,
    const BackendOptimizationAssets*asset,I*changed){
    return machine_run_mode(rt,s,src,sy,N,M,TEXT,rounds,m,NULL,asset,changed,NULL,NULL);
}
