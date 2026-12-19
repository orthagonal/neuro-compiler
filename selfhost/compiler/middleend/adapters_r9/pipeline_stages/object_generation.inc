int e2_object_release(const E2Runtime*rt,E2Object*o){
    return e2_release(rt,&o->storage);
}
int e2_object_run(const E2Runtime*rt,const E2Machine*m,const E2Symbols*sy,const E2SymbolInput*in,I OBJ,E2Object*o){
    if(!rt||!m||!sy||!in||!o||OBJ<1||OBJ>64000000||m->N!=sy->N||m->B*OBJ>64000000)return 1;
    memset(o,0,sizeof *o);
    E2Result*r=&o->storage;
    I B=m->B,F=m->F,M=m->M,N=m->N,TEXT=m->TEXT,S=sy->S,G=sy->G,NR=sy->NR,L=sy->L,D=sy->D;
    o->B=B;
    o->capacity=OBJ;
    I*sections=o->sections=PTR(I,B*20),*size=o->count=PTR(I,B);
    U*status=o->status=PTR(U,B);
    unsigned char *valid=o->valid=PTR(unsigned char,B),*bytes=o->bytes=PTR(unsigned char,B*OBJ);
    unsigned char zero=0;
    const I *base=m->fn_offsets,*fnsize=m->fn_size,*rp=m->rel_prefix,*rela=m->relocations,*counts=sy->counts,*sp=sy->stringprefix,*np=sy->nameprefix,*locals=sy->locals,*globals=sy->globals,*align=sy->alignment,*meta=sy->meta,*head=sy->head,*map=sy->map,*dr=in->datarel;
    const unsigned char *text=m->text,*data=sy->data,*names=sy->names;
    const U*ms=m->status,*ss=sy->status;
    const unsigned char *mv=m->valid,*sv=sy->valid;
    fill_u(rt,r,B,1,0,status);
    fill(rt,r,B,20,0,sections);
    RUN(ncc_e2_object_control,B,1,&B,&ms,&ss,&mv,&sv,&status);
    RUN(ncc_e2_fill_bytes,OBJ,B,&OBJ,&zero,&bytes);
    RUN(ncc_e2_object_layout,B,1,&B,&F,&S,&M,&D,&TEXT,&OBJ,
        &base,&counts,&sp,&np,&locals,&globals,&rp,&align,&mv,&status,
        &sections,&size,&valid,&status);
    RUN(ncc_e2_object_headers,9,B,&OBJ,&sections,&locals,&align,&S,&valid,&bytes);
    I bulk=TEXT>D?TEXT:D;
    if(bulk<77)bulk=77;
    RUN(ncc_e2_object_bulk,bulk,B,&OBJ,&TEXT,&D,&sections,&text,&data,&valid,&bytes);
    I records=S>M?S:M;
    if(records<NR)records=NR;
    RUN(ncc_e2_object_records,records,B,&OBJ,&S,&L,&F,&M,
        &N,&G,&NR,&sections,&meta,&names,&np,&head,&map,&base,&fnsize,
        &rp,&rela,&counts,&dr,&valid,&bytes);
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}
