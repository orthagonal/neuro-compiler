int e2_symbols_release(const E2Runtime*rt,E2Symbols*s){
    return e2_release(rt,&s->storage);
}
int e2_symbols_run(const E2Runtime*rt,const E2SSA*s,const E2Result*src,const E2SymbolInput*in,I N,E2Symbols*sy){
    if(!rt||!s||!src||!in||!sy||N<1||N>src->H||in->G<0||in->NR<0||in->AC<0||in->SC<0||in->Q<0||in->L<8||in->L>4096||in->DC<0||in->D<1||in->DC>in->D||in->D>32000000||!in->data_counts||!in->origins||(!in->has_names&&(!in->ast||!in->source||!in->AC||!in->SC))||(in->G&&!in->globals)||(in->NR&&!in->datarel)||(in->DC&&!in->raw_data)||(in->has_names&&(!in->fn_names||!in->fn_bind))||(in->Q&&(!in->origin_ids||!in->origin_names)))return 1;
    memset(sy,0,sizeof *sy);
    E2Result*r=&sy->storage;
    I B=src->B,H=src->H,F=src->F,G=in->G,NR=in->NR,AC=in->AC,SC=in->SC,Q=in->Q,L=in->L,DC=in->DC,D=in->D,S=F+G+N+NR,max=S>G?S:G;
    if(NR>max)max=NR;
    if(B*max>8000000||B*S*L>64000000||B*D>64000000)return 1;
    sy->S=S;
    sy->N=N;
    sy->G=G;
    sy->NR=NR;
    sy->L=L;
    sy->D=D;
    I *counts=sy->counts=PTR(I,B*5),*meta=sy->meta=PTR(I,
        B*S*8),*len=PTR(I,B*S),*hash=PTR(I,B*S),*sorted=PTR(I,B*max),*perm=PTR(I,
        B*max),*tmp=PTR(I,B*max),*ptmp=PTR(I,B*max),*work=PTR(I,
        B*max),*scanout=PTR(I,B*max),*scanbuf=PTR(I,B*max),*infos=PTR(I,
        B*7),*canon=PTR(I,B*S),*head=sy->head=PTR(I,B*S),*locals=sy->locals=PTR(I,
        B*(S+1)),*globals=sy->globals=PTR(I,B*(S+1)),*str=sy->stringprefix=PTR(I,
        B*(S+1)),*namesp=sy->nameprefix=PTR(I,B*(S+1)),*map=sy->map=PTR(I,
        B*S),*fnmap=sy->fnmap=PTR(I,B*F),*refs=sy->refs=PTR(I,B*N),*align=sy->alignment=PTR(I,B);
    unsigned char *names=sy->names=PTR(unsigned char,B*S*L),*data=sy->data=PTR(unsigned char,B*D),*valid=sy->valid=PTR(unsigned char,B);
    U*status=sy->status=PTR(U,B);
    const I *scount=s->counts,*pc=src->phys_count,*ph=src->phys_headers,*pa=src->phys_operands,*dc=in->data_counts,*g=in->globals,*origins=in->origins,*dr=in->datarel,*fb=in->fn_bind,*ids=in->origin_ids;
    const unsigned char *ast=in->ast,*source=in->source,*fn=in->fn_names,*on=in->origin_names,*raw=in->raw_data;
    I hn=in->has_names;
    unsigned char zero=0;
    fill_u(rt,r,B,1,0,status);
    copy(rt,r,valid,src->phys_valid,B);
    RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);
    RUN(ncc_e2_symbol_counts,B,1,&B,&scount,&dc,&pc,&counts);
    RUN(ncc_e2_ast_info,B,1,&B,&AC,&ast,&infos,&status);
    RUN(ncc_e2_fill_bytes,D,B,&D,&zero,&data);
    RUN(ncc_e2_symbol_candidates,S,B,&N,&H,&F,&G,&NR,&S,
        &L,&AC,&SC,&Q,&hn,&DC,&counts,&g,&origins,&dr,&ast,&source,
        &infos,&fn,&fb,&ids,&on,&ph,&pa,&valid,&names,&meta,&len,
        &hash,&status);
    RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);
    if(NR){
        RUN(ncc_e2_symbol_reloc_keys,NR,B,&NR,&counts,&dr,&work);
        sort(rt,r,B,NR,work,sorted,perm,tmp,ptmp);
        RUN(ncc_e2_symbol_reloc_check,NR,B,&NR,&counts,&sorted,&valid,&status);
    }
    if(G){
        RUN(ncc_e2_symbol_alignment,G,B,&G,&counts,&g,&work);
        scan(rt,r,B,G,1,work,scanout,scanbuf);
        RUN(ncc_e2_symbol_last,B,1,&B,&G,&scanout,&align);
    }else fill(rt,r,B,1,1,align);
    sort(rt,r,B,S,hash,sorted,perm,tmp,ptmp);
    RUN(ncc_e2_symbol_canonical,S,B,&S,&L,&sorted,&perm,&hash,&names,&meta,&len,&valid,&canon,&head,&status);
    RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);
    for(I mode=0;mode<4;mode++){
        I*out=mode==0?locals:mode==1?globals:mode==2?str:namesp;
        RUN(ncc_e2_symbol_weights,S,B,&S,&head,&meta,&len,&mode,&work);
        exclusive(rt,r,B,S,work,out,scanout,scanbuf);
    }
    RUN(ncc_e2_symbol_maps,(S>D?S:D),B,&N,&F,&G,&NR,&S,&L,
        &AC,&SC,&DC,&D,&counts,&canon,&head,&meta,&locals,&globals,
        &str,&map,&fnmap,&refs,&raw,&data,&ast,&source,&infos,&valid,&status);
    RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
