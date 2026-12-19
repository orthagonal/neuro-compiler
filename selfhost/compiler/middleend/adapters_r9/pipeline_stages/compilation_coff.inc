/* Rewrite whole regions and construct the COFF object from the machine view.
 * The caller owns the unwind and splice storage through this call. */
static int write_compilation_coff(const E2Runtime*rt,E2Compilation*c,
 const E2SSA*s,const E2SSA*whole_ssa,const E2SymbolInput*in,
 const BackendOptimizationAssets*a,I obj,BAUnwind*uw,MachineCodeSplice*compact,const char**stage){
    int rc=0;
    E2Machine*ma=&c->machine;
    E2Symbols*sy=&c->symbols;
    E2Result*r=&ma->storage;
    *stage="whole-region rewrite";
    if((rc=report_stage_start(rt,*stage)))return rc;
    if(a->recovery){
        rc=e10_whole_win64_k5(rt,whole_ssa,ma,uw->bytes,uw->stride,compact,a->recovery->k5);
        if(rc)return rc;
        if(a->recovery->whole_used){
            rc=rt->copy(rt->user,a->recovery->whole_used,compact->used,(size_t)s->F*4);
            if(rc)return rc;
        }
        ma=&compact->machine;
    }
    I B=s->B,F=s->F,S=sy->S,L=sy->L,N=sy->N,G=sy->G,R=sy->NR,M=ma->M,D=sy->D;
    *stage="COFF view";
    if((rc=report_stage_start(rt,*stage)))return rc;
    I *ts=PTR(I,B),*ds=PTR(I,B),*nf=PTR(I,B),*nt=PTR(I,B),*nd=PTR(I,B),*len=PTR(I,B*S),*dr=PTR(I,B*R*2);
    U*st=PTR(U,B);
    unsigned char*v=PTR(unsigned char,B);
    const I*datarel=in->datarel;
    const U*producer=s->producer;
    RUN(ncc_ba_coff_view,S>R?S:R,B,&F,&S,&L,&N,&G,&R,&M,
        &D,&sy->counts,&ma->fn_offsets,&sy->stringprefix,&ma->rel_prefix,
        &sy->head,&sy->names,&sy->map,&datarel,&producer,&c->allocated.mir_status,
        &c->allocated.ra_status,&ma->status,&sy->status,&ma->valid,
        &sy->valid,&uw->valid,&ts,&ds,&nf,&nt,&nd,&len,&dr,&st,&v);
    if(r->error){
        rc=r->error;
        return rc;
    }
    E17AXInput x={B,F,S,L,M,R,ma->TEXT,D,ts,ds,sy->alignment,nf,ma->fn_offsets,ma->fn_size,len,sy->meta,sy->head,sy->map,ma->relocations,dr,nt,nd,ma->text,sy->data,uw->bytes,sy->names,v,st,uw->stride};
    *stage="COFF writer";
    if((rc=report_stage_start(rt,*stage)))return rc;
    rc=e17ax_coff_run(rt,&x,obj,&c->object);
    return rc;
}
