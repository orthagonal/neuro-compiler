/* Release a job before releasing cached assets and the CUDA context. */
static int clear_job(IO*x) {
    int rc = x->rt ? x->rt->sync(x->rt->user):0;
    while (x->n) {
        int r = x->rt->release(x->rt->user, x->owned[--x->n]);
        if (!rc) rc = r;
    }
    return rc;
}

static int close_cuda(IO*x) {
    int rc = clear_job(x);
    while (x->ncached) {
        int r = x->rt->release(x->rt->user, x->cache[--x->ncached].data);
        if (!rc) rc = r;
    }
    if (x->cuda) {
        int r = close_cuda_runtime(x->cuda);
        if (!rc) rc = r;
    }
    return rc;
}

