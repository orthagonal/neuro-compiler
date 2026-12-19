/* Only explicit file/asset input and final result retrieval call these. */
int cuda_upload(CudaRuntime*c,void*d,const void*s,size_t n){
    if(!c||c->capturing||(!d&&n)||(!s&&n))return 1;
    int rc=same_context(c);
    if(!rc){
        rc=c->upload((DP)(uintptr_t)d,s,n);
        if(!rc){
            c->stats.h2d_calls++;
            c->stats.h2d_bytes+=n;
        }}
    return rc;
}
int cuda_download(CudaRuntime*c,void*d,const void*s,size_t n){
    if(!c||c->capturing||(!d&&n)||(!s&&n))return 1;
    int rc=same_context(c);
    if(!rc){
        rc=c->download(d,(DP)(uintptr_t)s,n);
        if(!rc){
            c->stats.d2h_calls++;
            c->stats.d2h_bytes+=n;
        }}
    return rc;
}

