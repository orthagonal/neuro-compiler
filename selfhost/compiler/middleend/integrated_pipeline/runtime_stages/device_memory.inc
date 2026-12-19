static int same_context(CudaRuntime *c){
    void *ctx=0;
    int rc=c->current(&ctx);
    return rc?rc:ctx!=c->context?201:0;
}
static int driver_release(CudaRuntime*c,DP d){
    int rc=c->release(d);
    if(!rc)c->stats.driver_releases++;
    return rc;
}
static int pool_flush(CudaRuntime*c){
    int rc=0;
    for(size_t i=0;i<c->pool_len;i++){
        struct PoolBlock*b=c->pool+i;
        if(b->state>=2){
            int e=driver_release(c,b->ptr);
            if(!e){
                c->pool_bytes-=b->size;
                b->state=0;
            }else if(!rc)rc=e;
        }}
    return rc;
}
static int sync(void*u){
    CudaRuntime*c=u;
    if(c->capturing)return 900;
    int rc=same_context(c);
    if(!rc){
        rc=c->lane_stream?c->stream_sync(c->lane_stream):c->sync();
        if(!rc){
            c->stats.syncs++;
            for(size_t i=0;i<c->pool_len;i++)if(c->pool[i].state==2)c->pool[i].state=3;
        }}
    return rc;
}
int enable_cuda_memory_pool(CudaRuntime*c,size_t bytes){
    if(!c||(!c->owned&&!c->lane_stream)||!bytes||bytes>256u*1024u*1024u||c->pool)return 1;
    int rc=same_context(c);
    if(rc)return rc;
    c->pool=calloc(8192,sizeof *c->pool);
    if(!c->pool)return 2;
    c->pool_limit=bytes;
    return 0;
}
static int allocate(void *u,void **out,size_t n){
    CudaRuntime*c=u;
    if(c->capturing)return 900;
    DP d=0;
    int rc=same_context(c);
    if(rc)return rc;
    size_t slot=8192;
    if(c->pool&&n<=c->pool_limit){
        for(size_t i=0;i<c->pool_len;i++){
            struct PoolBlock*b=c->pool+i;
            if(b->state==3&&b->size==n){
                d=b->ptr;
                b->state=1;
                c->pool_bytes-=n;
                c->stats.pool_hits++;
                goto success;
            }
            if(!b->state&&slot==8192)slot=i;
        }
        if(slot==8192&&c->pool_len<8192)slot=c->pool_len;
    }
    rc=c->alloc(&d,n);
    if(rc==2&&c->pool_bytes){
        rc=sync(c);
        if(!rc)rc=pool_flush(c);
        if(!rc)rc=c->alloc(&d,n);
    }
    if(rc)return rc;
    c->stats.driver_allocations++;
    if(slot<8192){
        c->pool[slot]=(struct PoolBlock){
            d,n,1};
        if(slot==c->pool_len)c->pool_len++;
    }
    success:*out=(void*)(uintptr_t)d;
    c->stats.allocations++;
    c->stats.allocated_bytes+=n;
    return 0;
}
static int release(void*u,void*p){
    CudaRuntime*c=u;
    if(c->capturing)return 900;
    int rc=same_context(c);
    if(rc)return rc;
    DP d=(DP)(uintptr_t)p;
    for(size_t i=0;i<c->pool_len;i++){
        struct PoolBlock*b=c->pool+i;
        if(!b->state||b->ptr!=d)continue;
        if(b->state!=1)return 1;
        if(b->size<=c->pool_limit-c->pool_bytes){
            b->state=2;
            c->pool_bytes+=b->size;
            c->stats.releases++;
            return 0;
        }
        rc=driver_release(c,d);
        if(!rc){
            b->state=0;
            c->stats.releases++;
        }
        return rc;
    }
    rc=driver_release(c,d);
    if(!rc)c->stats.releases++;
    return rc;
}
static int copy(void*u,void*d,const void*s,size_t n){
    CudaRuntime*c=u;
    int rc=same_context(c);
    if(!rc){
        rc=(c->capturing||c->lane_stream)?c->copy_async((DP)(uintptr_t)d,
            (DP)(uintptr_t)s,n,c->lane_stream?c->lane_stream:c->stream):c->copy((DP)(uintptr_t)d,
            (DP)(uintptr_t)s,n);
        if(!rc){
            c->stats.d2d_calls++;
            c->stats.d2d_bytes+=n;
        }}
    return rc;
}
