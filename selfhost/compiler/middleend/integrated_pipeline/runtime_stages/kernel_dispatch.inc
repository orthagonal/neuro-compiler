static unsigned name_slot(const char*name){
    uint32_t h=2166136261u;
    for(;*name;name++)h=(h^(unsigned char)*name)*16777619u;
    return h&16383u;
}
static int resolve(CudaRuntime*c,const char*name,void**out){
    if(!c||!name||!out||!*name||strlen(name)>=96)return 1;
    int guard=same_context(c);
    if(guard)return guard;
    unsigned slot=name_slot(name);
    while(c->function_index[slot]){
        size_t i=c->function_index[slot]-1u;
        c->stats.lookup_probes++;
        if(!strcmp(name,c->functions[i].name)){
            *out=c->functions[i].function;
            return 0;
        }
        slot=(slot+1)&16383u;
    }
    c->stats.lookup_probes++;
    if(c->capturing)return 900;
    if(c->nf==c->fcap){
        size_t cap=c->fcap?c->fcap*2:256;
        if(cap>8192)return 1;
        void*p=realloc(c->functions,cap*sizeof *c->functions);
        if(!p)return 2;
        c->functions=p;
        c->fcap=cap;
    }
    void*f=0;
    int rc=500;
    for(size_t i=0;i<c->nm;i++){
        rc=c->function(&f,c->modules[i],name);
        if(!rc)break;
        if(rc!=500)return rc;
    }
    if(rc)return rc;
    strcpy(c->functions[c->nf].name,name);
    c->functions[c->nf].function=f;
    c->function_index[slot]=(unsigned short)(++c->nf);
    c->stats.cache_misses++;
    *out=f;
    return 0;
}
int resolve_cuda_kernel(CudaRuntime*c,const char*name){
    void*f=0;
    return resolve(c,name,&f);
}
static int launch(void*u,const char*name,unsigned n,unsigned b,void**args){
    CudaRuntime*c=u;
    if(!n||!b||!args||n>2147483647u||b>65535)return 1;
    void*f=0;
    int rc=resolve(c,name,&f);
    if(rc)return rc;
    if(c->api.cooperative) for(int i=0;i<3;i++) if(f==c->agenda[i]){
        if(b!=1||c->capturing)return 1;
        rc=c->cooperative(f,c->blocks[i],1,1,128,1,1,0,c->lane_stream,args);
        if(!rc)c->stats.launches++;
        return rc;
    }
    rc=c->launch(f,(n+127)/128,b,1,128,1,1,0,c->lane_stream?c->lane_stream:(c->capturing?c->stream:0),args,0);
    if(!rc){
        c->stats.launches++;
        if(c->capturing)c->graph_nodes++;
    }
    return rc;
}
