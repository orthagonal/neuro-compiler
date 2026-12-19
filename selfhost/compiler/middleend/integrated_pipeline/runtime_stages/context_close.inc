int close_cuda_runtime(CudaRuntime*c){
    if(!c)return 0;
    if(c->lane_busy||c->lane_stream)return 1;
    int rc=same_context(c);
    if(rc)return rc;
    rc=sync(c);
    for(unsigned j=0;j<c->lane_limit;j++){
        int e=close_lane(c->lanes[j]);
        if(!rc)rc=e;
    }
    if(c->stream){
        int x=c->stream_destroy(c->stream);
        if(!rc)rc=x;
    }
    {int r=pool_flush(c);
        if(!rc)rc=r;
    }while(c->nm){
        int r=c->unload(c->modules[--c->nm]);
        if(!rc)rc=r;
    }
    if(c->owned){
        int r=c->destroy(c->context);
        if(!rc)rc=r;
    }
    library_close(c->lib);
    free(c->pool);
    free(c->functions);
    free(c->modules);
    free(c);
    return rc;
}

