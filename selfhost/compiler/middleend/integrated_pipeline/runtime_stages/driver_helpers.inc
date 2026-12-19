#define LOAD(member,name) do {void *sym=library_symbol(c->lib,name);if(!sym){rc=500;goto fail;}memcpy(&c->member,&sym,sizeof sym);}while(0)
int enable_cuda_agendas(CudaRuntime*c){
    int (CALL *device)(int*);
    int (CALL *attribute)(int*,int,int);
    int (CALL *occupancy)(int*,void*,int,size_t);
    int rc=0,dev=0,sm=0,supported=0;
    if(!c||c->stream||c->api.cooperative)return 1;
    rc=same_context(c);
    if(rc)return rc;
#define ALOAD(dst,name) do {void*ptr=library_symbol(c->lib,name);if(!ptr)return 500;memcpy(&(dst),&ptr,sizeof ptr);}while(0)
    ALOAD(device,"cuCtxGetDevice");
    ALOAD(attribute,"cuDeviceGetAttribute");
    ALOAD(occupancy,"cuOccupancyMaxActiveBlocksPerMultiprocessor");
    ALOAD(c->cooperative,"cuLaunchCooperativeKernel");
#undef ALOAD
    if((rc=device(&dev))||(rc=attribute(&supported,95,dev))||(rc=attribute(&sm,16,dev)))return rc;
    if(!supported||sm<1)return 801;
    for(int i=0;i<3;i++){
        int per=0;
        rc=resolve(c,i==2?"ncc_live_chunk":i?"ncc_forest_chunk":"ncc_chart_chunk",&c->agenda[i]);
        if(rc)return rc;
        rc=occupancy(&per,c->agenda[i],128,0);
        if(rc||per<1)return rc?rc:1;
        c->blocks[i]=(unsigned)sm*per;
    }
    c->api.cooperative=1;
    return 0;
}
static int read_capacity(void*u,E2I*out,const E2I*dev){
    int rc=sync(u);
    return rc?rc:cuda_download((CudaRuntime*)u,out,dev,sizeof *out);
}
static int read_bytes(void*u,void*out,const void*dev,size_t n){
    int rc=sync(u);
    return rc?rc:cuda_download((CudaRuntime*)u,out,dev,n);
}
