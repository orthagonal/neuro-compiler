/* Data-only translation units still need the normal device symbol and COFF
 * contracts, but have no SSA, registers, or machine functions. Keep the
 * empty graph explicit and let the existing GPU symbol/COFF stages emit the
 * object; no synthetic function is introduced. */
int e17aw_lower_data_only(const E2Runtime*rt,const E2SymbolInput*in,I n,I m,I obj,E2Compilation*out){
    fprintf(stderr,"data-only helper entered\n");
    if(!rt||!in||!out||in->L<2||in->L>4096||in->D<1||n<1||m<0||obj<184){
        fprintf(stderr,"data-only arguments rejected L=%lld D=%lld n=%lld m=%lld obj=%lld\n",
            in?(long long)in->L:-1,in?(long long)in->D:-1,(long long)n,
            (long long)m,(long long)obj);
        return 1;
    }
    memset(out,0,sizeof *out);
    E2Result empty={0};
    E2Result*r=&empty;
    E2SSA s={0};
    I iz[8]={0};
    U uz=0;
    B one=1;
    int stage=0;
    empty.B=1;
    empty.H=1;
    empty.F=0;
    empty.K=1;
    empty.O=1;
    empty.phys_count=(I*)reserve(rt,&empty,1,8);
    empty.phys_headers=(I*)reserve(rt,&empty,16,8);
    empty.phys_operands=(I*)reserve(rt,&empty,14,8);
    empty.phys_valid=(B*)reserve(rt,&empty,1,1);
    empty.mir_status=(U*)reserve(rt,&empty,1,4);
    empty.ra_status=(U*)reserve(rt,&empty,1,4);
    if(!empty.phys_count||!empty.phys_headers||!empty.phys_operands||!empty.phys_valid||!empty.mir_status||!empty.ra_status){
        stage=1;
        goto fail_empty;
    }
    fill(rt,&empty,1,1,0,empty.phys_count);
    RUN(ncc_e2_fill,16,1,&(I){16},&(I){0},&empty.phys_headers);
    RUN(ncc_e2_fill,14,1,&(I){14},&(I){0},&empty.phys_operands);
    RUN(ncc_e2_fill_bytes,1,1,&(I){1},&(B){1},&empty.phys_valid);
    fill_u(rt,&empty,1,1,0,empty.mir_status);
    fill_u(rt,&empty,1,1,0,empty.ra_status);
    if(empty.error){
        stage=2;
        goto fail_empty;
    }
    s.B=1;
    s.C=1;
    s.K=1;
    s.F=0;
    s.E=s.G=s.P=0;
    s.O=1;
    s.counts=(const I*)reserve(rt,&empty,8,8);
    s.producer=(const U*)reserve(rt,&empty,1,4);
    if(!s.counts||!s.producer){
        stage=3;
        goto fail_empty;
    }
    fill(rt,&empty,1,8,0,(I*)s.counts);
    fill_u(rt,&empty,1,1,0,(U*)s.producer);
    if(empty.error){
        stage=4;
        goto fail_empty;
    }
    if(e2_symbols_run(rt,&s,&empty,in,1,&out->symbols)){
        fprintf(stderr,"data-only symbols failed\n");
        goto fail_empty;
    }
    int rc=e2_release(rt,&empty);
    if(rc){
        fprintf(stderr,"data-only empty release failed %d\n",rc);
        return rc;
    }
    r=&out->allocated;
    E2Machine*ma=&out->machine;
    r->B=1;
    r->F=0;
    r->H=1;
    r->mir_status=(U*)reserve(rt,r,1,4);
    r->ra_status=(U*)reserve(rt,r,1,4);
    U*producer=(U*)reserve(rt,r,1,4);
    if(!r->mir_status||!r->ra_status||!producer){
        stage=10;
        goto fail;
    }
    ma->storage.B=1;
    ma->B=1;
    ma->N=1;
    ma->F=0;
    ma->M=0;
    ma->TEXT=0;
    ma->fn_offsets=(I*)reserve(rt,&ma->storage,1,8);
    ma->fn_size=(I*)reserve(rt,&ma->storage,1,8);
    ma->rel_prefix=(I*)reserve(rt,&ma->storage,1,8);
    ma->status=(U*)reserve(rt,&ma->storage,1,4);
    ma->valid=(B*)reserve(rt,&ma->storage,1,1);
    if(!ma->fn_offsets||!ma->fn_size||!ma->rel_prefix||!ma->status||!ma->valid){
        stage=11;
        goto fail;
    }
    fill_u(rt,r,1,1,0,r->mir_status);
    fill_u(rt,r,1,1,0,r->ra_status);
    fill_u(rt,r,1,1,0,producer);
    fill(rt,&ma->storage,1,1,0,ma->fn_offsets);
    fill(rt,&ma->storage,1,1,0,ma->fn_size);
    fill(rt,&ma->storage,1,1,0,ma->rel_prefix);
    fill_u(rt,&ma->storage,1,1,0,ma->status);
    RUN(ncc_e2_fill_bytes,1,1,&(I){1},&(B){1},&ma->valid);
    if(r->error||ma->storage.error){
        stage=12;
        goto fail;
    }
    I F=0,S=out->symbols.S,L=in->L,M=0,R=in->NR,N=1,G=in->G,D=in->D;
    I*ts=(I*)reserve(rt,r,1,8),*ds=(I*)reserve(rt,r,1,8),*nf=(I*)reserve(rt,
        r,1,8),*nt=(I*)reserve(rt,r,1,8),*nd=(I*)reserve(rt,r,1,
        8),*len=(I*)reserve(rt,r,(size_t)S,8),*dr=(I*)reserve(rt,
        r,(size_t)(R?R:1)*2,8);
    U*st=(U*)reserve(rt,r,1,4);
    B*v=(B*)reserve(rt,r,1,1);
    B*uv=(B*)reserve(rt,r,1,1);
    B*uw=(B*)reserve(rt,r,1,1);
    if(!ts||!ds||!nf||!nt||!nd||!len||!dr||!st||!v||!uv||!uw)goto fail;
    fill(rt,r,1,1,0,ts);
    fill(rt,r,1,1,0,nf);
    fill(rt,r,1,1,0,nt);
    fill(rt,r,1,1,0,nd);
    fill_u(rt,r,1,1,0,st);
    RUN(ncc_e2_fill_bytes,1,1,&(I){1},&(B){1},&uv);
    RUN(ncc_e2_fill_bytes,1,1,&(I){1},&(B){0},&uw);
    if(r->error)goto fail;
    void*view[]={&F,&S,&L,&N,&G,&R,&M,&D,&out->symbols.counts,&ma->fn_offsets,&out->symbols.stringprefix,&ma->rel_prefix,&out->symbols.head,&out->symbols.names,&out->symbols.map,&in->datarel,&producer,&r->mir_status,&r->ra_status,&ma->status,&out->symbols.status,&ma->valid,&out->symbols.valid,&uv,&ts,&ds,&nf,&nt,&nd,&len,&dr,&st,&v};
    launch(rt,r,"ncc_ba_coff_view",S>R?S:R,1,view);
    if(r->error){
        stage=13;
        fprintf(stderr,"data-only COFF view launch failed %d\n",r->error);
        goto fail;
    }
    E17AXInput x={1,F,S,L,M,R,0,D,ts,ds,out->symbols.alignment,nf,ma->fn_offsets,ma->fn_size,len,out->symbols.meta,out->symbols.head,out->symbols.map,NULL,dr,nt,nd,NULL,out->symbols.data,uw,out->symbols.names,v,st,20};
    fprintf(stderr,"data-only writer inputs F=%lld S=%lld L=%lld M=%lld R=%lld D=%lld\n",
        (long long)F,(long long)S,(long long)L,(long long)M,(long long)R,
        (long long)D);
    int wrc=e17ax_coff_run(rt,&x,obj,&out->object);
    fprintf(stderr,"data-only COFF writer return=%d\n",wrc);
    if(wrc){
        stage=14;
        fprintf(stderr,"data-only COFF writer failed\n");
        goto fail;
    }
    if(getenv("NCC_DATA_ONLY_DIAG")&&rt->read_bytes&&!rt->sync(rt->user)){
        unsigned os=0;
        B ov=0;
        I oc=0,q[6]={0};
        rt->read_bytes(rt->user,&os,out->object.status,4);
        rt->read_bytes(rt->user,&ov,out->object.valid,1);
        rt->read_bytes(rt->user,&oc,out->object.count,8);
        rt->read_bytes(rt->user,q,ts,8);
        rt->read_bytes(rt->user,q+1,ds,8);
        rt->read_bytes(rt->user,q+2,out->symbols.alignment,8);
        rt->read_bytes(rt->user,q+3,nf,8);
        rt->read_bytes(rt->user,q+4,nt,8);
        rt->read_bytes(rt->user,q+5,nd,8);
        fprintf(stderr,"data-only COFF diag status=0x%x valid=%u count=%lld ts=%lld ds=%lld align=%lld nf=%lld nt=%lld nd=%lld\n",
            os,ov,(long long)oc,(long long)q[0],(long long)q[1],(long long)q[2],
            (long long)q[3],(long long)q[4],(long long)q[5]);
        I*hh=(I*)malloc((size_t)S*8),*hm=(I*)malloc((size_t)S*8),*hp=(I*)malloc((size_t)S*8),*hl=(I*)malloc((size_t)S*8);
        if(hh&&hm&&hp&&hl&&!rt->read_bytes(rt->user,hh,out->symbols.head,(size_t)S*8)&&!rt->read_bytes(rt->user,hm,out->symbols.map,(size_t)S*8)&&!rt->read_bytes(rt->user,hp,out->symbols.meta,(size_t)S*8)&&!rt->read_bytes(rt->user,hl,len,(size_t)S*8)){
            I nsy=3;
            for(I j=0;j<S;j++)if(hh[j])nsy++;
            fprintf(stderr,"data-only COFF diag counted symbols=%lld\n",(long long)nsy);
            for(I j=0;j<S;j++)if(hh[j]){
                I id=hm[j],sec=hp[8*j+3],off=hp[8*j+4],sz=hp[8*j+5],bind=hp[8*j+1];
                fprintf(stderr,"data-only COFF diag symbol j=%lld id=%lld sec=%lld off=%lld size=%lld bind=%lld len=%lld\n",
                    (long long)j,(long long)id,(long long)sec,(long long)off,
                    (long long)sz,(long long)bind,(long long)hl[j]);
                if(id<3||id>=nsy||hl[j]<=0||hl[j]>=L||sec<0||sec>2||(bind!=0&&bind!=1)||(sec==0&&bind!=1)||(sec==2&&(sz<=0||off<0||off+sz>q[1])))fprintf(stderr,
                    "data-only COFF diag bad symbol j=%lld\n",(long long)j);
            }}
        free(hh);
        free(hm);
        free(hp);
        free(hl);
    }
    out->completed=5;
    return 0;
    fail: fprintf(stderr,"data-only generic backend failure stage=%d allocations=%zu error=%d\n",
        stage,out->allocated.allocated,out->allocated.error);
    e2_release(rt,&out->allocated);
    e2_release(rt,&out->machine.storage);
    e2_symbols_release(rt,&out->symbols);
    return 1;
    fail_empty: fprintf(stderr,"data-only empty setup failure stage=%d allocations=%zu error=%d\n",stage,empty.allocated,empty.error);
    e2_release(rt,&empty);
    return 1;
}
