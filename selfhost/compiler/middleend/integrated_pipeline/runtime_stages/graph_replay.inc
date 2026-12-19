int enable_cuda_graphs(CudaRuntime*c){
    if(!c||!c->owned||c->stream||c->api.cooperative||c->lane_limit||c->lane_stream)return 1;
    int rc=same_context(c);
    if(rc)return rc;
    LOAD(stream_create,"cuStreamCreate");
    LOAD(stream_destroy,"cuStreamDestroy_v2");
    LOAD(begin_capture,"cuStreamBeginCapture_v2");
    LOAD(end_capture,"cuStreamEndCapture");
    LOAD(instantiate,"cuGraphInstantiateWithFlags");
    LOAD(destroy_graph,"cuGraphDestroy");
    LOAD(destroy_exec,"cuGraphExecDestroy");
    LOAD(graph_launch,"cuGraphLaunch");
    LOAD(stream_sync,"cuStreamSynchronize");
    LOAD(copy_async,"cuMemcpyDtoDAsync_v2");
    return c->stream_create(&c->stream,0);
    fail:return rc;
}
static CudaRuntime* graph_context(const E2Runtime*rt){
    return rt&&rt->launch==launch&&rt->alloc==allocate?(CudaRuntime*)rt->user:0;
}
int cuda_graph_enabled(const E2Runtime*rt){
    CudaRuntime*c=graph_context(rt);
    return c&&c->stream;
}
int begin_cuda_graph(const E2Runtime*rt){
    CudaRuntime*c=graph_context(rt);
    if(!c||!c->stream||c->capturing)return 1;
    int rc=sync(c);
    if(!rc)rc=c->begin_capture(c->stream,1);
    if(!rc){
        c->capturing=1;
        c->graph_nodes=0;
    }
    return rc;
}
int abort_cuda_graph(const E2Runtime*rt){
    CudaRuntime*c=graph_context(rt);
    if(!c||!c->capturing)return 0;
    void*g=0;
    int rc=c->end_capture(c->stream,&g);
    c->capturing=0;
    if(g){
        int x=c->destroy_graph(g);
        if(!rc)rc=x;
    }
    return rc;
}
int end_cuda_graph(const E2Runtime*rt,void**out){
    CudaRuntime*c=graph_context(rt);
    if(!c||!c->capturing||!out)return 1;
    void*g=0;
    *out=0;
    int rc=c->end_capture(c->stream,&g);
    c->capturing=0;
    if(!rc&&g)rc=c->instantiate(out,g,0);
    else if(!rc)rc=1;
    if(g){
        int x=c->destroy_graph(g);
        if(!rc)rc=x;
    }
    if(!rc)c->stats.graph_captures++;
    return rc;
}
/* The window workspace lives until graph destruction. Explicit ordering
 * across legacy and capture streams; no host tensor inspection. */
int replay_cuda_graph(const E2Runtime*rt,void*exec){
    CudaRuntime*c=graph_context(rt);
    if(!c||!exec||c->capturing)return 1;
    int rc=sync(c);
    if(!rc)rc=c->graph_launch(exec,c->stream);
    if(!rc){
        rc=c->stream_sync(c->stream);
        if(!rc){
            c->stats.syncs++;
            c->stats.graph_replays++;
            c->stats.graph_kernel_replays+=c->graph_nodes;
        }}
    return rc;
}
int destroy_cuda_graph(const E2Runtime*rt,void*exec){
    CudaRuntime*c=graph_context(rt);
    if(!c||!exec)return 1;
    int rc=sync(c);
    int x=c->destroy_exec(exec);
    return rc?rc:x;
}
