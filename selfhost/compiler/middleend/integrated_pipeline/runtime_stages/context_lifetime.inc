int open_cuda_runtime(CudaRuntime **out,const char*const*paths,size_t count,const char*override,int device){
    if(!out||!paths||!count||count>1024||sizeof(void*)!=8)return 1;
    *out=0;
    CudaRuntime*c=calloc(1,sizeof *c);
    if(!c)return 2;
    int rc=1;
    c->modules=calloc(count,sizeof(void*));
    if(!c->modules){
        free(c);
        return 2;
    }
    c->lib=library_open(override);
    if(!c->lib)goto fail;
    LOAD(init,"cuInit");
    LOAD(current,"cuCtxGetCurrent");
    LOAD(upload,"cuMemcpyHtoD_v2");
    LOAD(download,"cuMemcpyDtoH_v2");
    if(device>=0){
        LOAD(get,"cuDeviceGet");
        LOAD(create,"cuCtxCreate_v2");
        LOAD(destroy,"cuCtxDestroy_v2");
    }
    LOAD(alloc,"cuMemAlloc_v2");
    LOAD(release,"cuMemFree_v2");
    LOAD(copy,"cuMemcpyDtoD_v2");
    LOAD(sync,"cuCtxSynchronize");
    LOAD(load,"cuModuleLoad");
    LOAD(unload,"cuModuleUnload");
    LOAD(function,"cuModuleGetFunction");
    LOAD(launch,"cuLaunchKernel");
    rc=c->init(0);
    if(rc)goto fail;
    rc=c->current(&c->context);
    if(rc)goto fail;
    if(device>=0){
        if(c->context){
            rc=201;
            goto fail;
        }
        int dev=0;
        rc=c->get(&dev,device);
        if(rc)goto fail;
        rc=c->create(&c->context,0,dev);
        if(rc)goto fail;
        c->owned=1;
    }
    if(!c->context){
        rc=201;
        goto fail;
    }
    for(size_t i=0;i<count;i++){
        rc=c->load(&c->modules[c->nm],paths[i]);
        if(rc)goto fail;
        c->nm++;
    }
    c->api.user=c;
    c->api.alloc=allocate;
    c->api.release=release;
    c->api.copy=copy;
    c->api.launch=launch;
    c->api.sync=sync;
    c->api.read_capacity=read_capacity;
    c->api.read_bytes=read_bytes;
    *out=c;
    return 0;
    fail:while(c->nm)c->unload(c->modules[--c->nm]);
    if(c->owned)c->destroy(c->context);
    if(c->lib)library_close(c->lib);
    free(c->pool);
    free(c->functions);
    free(c->modules);
    free(c);
    return rc;
}
const E2Runtime *cuda_device_runtime(CudaRuntime*c){
    return c?&c->api:0;
}
