static const ResidentTensorLeaf*find_packet_leaf(const ResidentTensorPacket*p,const char*key){
    if(p)for(size_t j=0;j<p->leaf_count;j++)if(!strcmp(p->leaves[j].path,key))return p->leaves+j;
    return NULL;
}
static int lower_source_with_job(const E2Runtime*rt,const E17AUSource*x,
    const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,E2Compilation*c,
    const LiveSchedulingAssets*schedule,const E17AWJob*w){
    if(!rt||!rt->alloc||!rt->release||!rt->launch||!rt->copy||!rt->sync||!x||!c||!a||(cfg&&!history))return 1;
    memset(c,0,sizeof(*c));
    const ResidentTensorPacket*p=e17au_source_packet(x);
    const CompilationCapacity*cap=e17au_source_capacity(x);
    const ResidentTensorLeaf *t=find_packet_leaf(p,"/metadata/symbols/terms"),*n=find_packet_leaf(p,
        "/metadata/symbols/token_count"),*sp=find_packet_leaf(p,
        "/metadata/symbols/spans"),*src=find_packet_leaf(p,"/metadata/symbols/source"),*st=find_packet_leaf(p,
        "/producer_status");
    if(!cap||!t||!n||!sp||!src||!st||t->rank!=2||src->rank!=2||t->dim[1]<1||src->dim[1]<1||t->dim[1]>INT_MAX||src->dim[1]>INT_MAX)return 1;
    I T=t->dim[1],N=src->dim[1];
    void*status=NULL;
    int rc=rt->alloc(rt->user,&status,sizeof(unsigned));
    if(rc||!status)return rc?rc:1;
    rc=rt->copy(rt->user,status,st->data,sizeof(unsigned));
    if(!rc){
        const void *np=n->data,*tp=t->data,*spp=sp->data,*srcp=src->data,*stp=st->data;
        const PlannedSourceCompilation*src_comp=e17au_source_compilation(x);
        int long_bytes=src_comp?src_comp->front.types.target_long_bytes:8;
        void*aa[]={&T,&N,&long_bytes,&np,&tp,&spp,&srcp,&stp,&status};
        rc=rt->launch(rt->user,"ncc_ba_source_gate",(unsigned)T,1,aa);
    }
    if(!rc)rc=lower_final_mode(rt,rt,rt,e17au_source_final(x),
        status,e17au_source_symbols(x),cap->N,cap->M,cap->TEXT,cap->OBJ,
        a,cfg,history,w?w->candidates:NULL,w?w->inline_work:NULL,
        w?w->tile:1,w?w->tiles:1,c,1,schedule,p,x);
    int z=rt->sync(rt->user),q=rt->release(rt->user,status);
    if(!rc&&(z||q)){
        e2_compile_release(rt,c);
        rc=z?z:q;
    }
    return rc;
}

int e17bb_lower_source(const E2Runtime*rt,const E17AUSource*x,
    const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,E2Compilation*c,
    const LiveSchedulingAssets*schedule){
    return lower_source_with_job(rt,x,a,cfg,history,c,schedule,NULL);
}
int e17ca_lower_source(const E2Runtime*rt,const E17AUSource*x,
    const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,const E17AWJob*w,E2Compilation*c,
    const LiveSchedulingAssets*schedule){
    if(!w)return 1;
    return lower_source_with_job(rt,x,a,cfg,w->history,c,schedule,w);
}
int e17ba_lower_source(const E2Runtime*rt,const E17AUSource*x,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,E2Compilation*c){
    return e17bb_lower_source(rt,x,a,cfg,history,c,NULL);
}

int e17bb_lower_elf(const E2Runtime*rt,const E17AUSource*x,
    const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,const E17AWJob*w,E2Compilation*c,
    const LiveSchedulingAssets*schedule){
    if(!x||!w||!schedule)return 1;
    const CompilationCapacity*cap=e17au_source_capacity(x);
    const ResidentTensorLeaf*st=find_packet_leaf(e17au_source_packet(x),"/producer_status");
    if(!cap||!st)return 1;
    return lower_final_mode(rt,rt,rt,e17au_source_final(x),
        st->data,e17au_source_symbols(x),cap->N,cap->M,cap->TEXT,
        cap->OBJ,a,cfg,w->history,w->candidates,w->inline_work,w->tile,
        w->tiles,c,0,schedule,NULL,NULL);
}
