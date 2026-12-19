int read_cuda_runtime_stats(CudaRuntime*c,CudaRuntimeStats*out,int reset){
    if(!c||!out)return 1;
    *out=c->stats;
    out->pool_cached_bytes=c->pool_bytes;
    for(unsigned j=0;j<c->lane_limit;j++){
        CudaRuntime*l=c->lanes[j];
        if(!l)continue;
#define ADD(f) out->f+=l->stats.f
        ADD(allocations);
        ADD(allocated_bytes);
        ADD(releases);
        ADD(d2d_calls);
        ADD(d2d_bytes);
        ADD(syncs);
        ADD(lookup_probes);
        ADD(cache_misses);
        ADD(launches);
        ADD(h2d_calls);
        ADD(h2d_bytes);
        ADD(d2h_calls);
        ADD(d2h_bytes);
        ADD(driver_allocations);
        ADD(driver_releases);
        ADD(pool_hits);
        ADD(graph_captures);
        ADD(graph_replays);
        ADD(graph_kernel_replays);
#undef ADD
        out->pool_cached_bytes+=l->pool_bytes;
        if(reset)memset(&l->stats,0,sizeof l->stats);
    }
    if(reset)memset(&c->stats,0,sizeof c->stats);
    return 0;
}

int enable_cuda_ssa_chaining(CudaRuntime*c){
    if(!c)return 1;
    c->api.chain_ssa=1;
    return 0;
}

