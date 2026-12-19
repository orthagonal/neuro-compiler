/* One group may borrow the persistent lanes at a time. This is the native
 * equivalent of D512's one-input-per-lane contract. No host tensor reads.
 * The producer fence is conservative (context sync); the return fence is
 * per-stream. Future event-based fences can narrow the synchronization. */
int enable_cuda_batch_lanes(CudaRuntime*c,unsigned n){
    if(!c||!c->owned||c->stream||c->lane_stream||c->lane_limit||n<1||n>8)return 1;
    int rc=same_context(c);
    if(rc)return rc;
    LOAD(stream_create,"cuStreamCreate");
    LOAD(stream_destroy,"cuStreamDestroy_v2");
    LOAD(stream_sync,"cuStreamSynchronize");
    LOAD(copy_async,"cuMemcpyDtoDAsync_v2");
    c->lane_limit=n;
    return 0;
    fail:return rc;
}
static int make_lane(CudaRuntime*c,unsigned j){
    CudaRuntime*l=calloc(1,sizeof *l);
    if(!l)return 2;
    *l=*c;
    l->api.user=l;
    l->owned=0;
    l->lane_limit=l->lane_busy=0;
    l->lane_poisoned=0;
    memset(l->lanes,0,sizeof l->lanes);
    memset(&l->stats,0,sizeof l->stats);
    l->functions=NULL;
    l->nf=l->fcap=0;
    memset(l->function_index,0,sizeof l->function_index);
    l->pool=NULL;
    l->pool_len=l->pool_bytes=l->pool_limit=0;
    l->stream=NULL;
    l->lane_stream=NULL;
    l->capturing=0;
    l->graph_nodes=0;
    int rc=l->stream_create(&l->lane_stream,1u); /* CU_STREAM_NON_BLOCKING */
    if(!rc)rc=enable_cuda_memory_pool(l,(128u*1024u*1024u)/c->lane_limit);
    if(rc){
        if(l->lane_stream)l->stream_destroy(l->lane_stream);
        free(l->pool);
        free(l);
        return rc;
    }
    c->lanes[j]=l;
    return 0;
}
int e16_batch_begin(const E2Runtime*rt,size_t count,const E2Runtime**lane){
    if(!rt||!count||!lane)return 1;
    CudaRuntime*c=graph_context(rt);
    if(!c||!c->lane_limit){
        for(size_t j=0;j<count;j++)lane[j]=rt;
        return 0;
    }
    if(c->lane_busy||c->lane_poisoned||count>c->lane_limit)return 1;
    int rc=sync(c);
    if(rc)return rc;
    for(unsigned j=0;j<count;j++){
        if(!c->lanes[j]&&(rc=make_lane(c,j)))return rc;
  /* New settings (cooperative/chain) must agree with the parent. */
        CudaRuntime*l=c->lanes[j];
        l->api.chain_ssa=c->api.chain_ssa;
        l->api.cooperative=c->api.cooperative;
        l->cooperative=c->cooperative;
        memcpy(l->agenda,c->agenda,sizeof l->agenda);
        memcpy(l->blocks,c->blocks,sizeof l->blocks);
        lane[j]=&l->api;
    }
    c->lane_busy=(unsigned)count;
    return 0;
}
int e16_batch_wait(const E2Runtime*rt){
    CudaRuntime*c=graph_context(rt);
    if(!c||!c->lane_limit)return 0;
    int rc=0;
    for(unsigned j=0;j<c->lane_busy;j++){
        int x=sync(c->lanes[j]);
        if(!rc)rc=x;
    }
    if(rc)c->lane_poisoned=1;
    return rc;
}
void e16_batch_end(const E2Runtime*rt,int failed){
    CudaRuntime*c=graph_context(rt);
    if(!c||!c->lane_limit)return;
    if(failed)c->lane_poisoned=1;
    c->lane_busy=0;
}
static int close_lane(CudaRuntime*l){
    if(!l)return 0;
    int rc=sync(l);
    if(!rc){
        int x=pool_flush(l);
        if(!rc)rc=x;
    }
 /* A live slot here means a consumer failed to release storage. The
  * parent still owns the CUDA context and will destroy it on close. */
    for(size_t j=0;j<l->pool_len;j++)if(l->pool[j].state&&!rc)rc=1;
    int x=l->stream_destroy(l->lane_stream);
    if(!rc)rc=x;
    free(l->pool);
    free(l->functions);
    free(l);
    return rc;
}
