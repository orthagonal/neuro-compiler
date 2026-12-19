static int report_stage_start(const E2Runtime *rt,const char *name){
    const char *v=getenv("NCC_DIAGNOSTIC_STAGES");
    if(!v||strcmp(v,"1"))return 0;
    fprintf(stderr,"stage: %s begin\n",name);
    fflush(stderr);
    int rc=rt->sync(rt->user);
    fprintf(stderr,"stage: %s prior work synchronized rc=%d\n",name,rc);
    fflush(stderr);
    return rc;
}
typedef E2I I;
typedef unsigned U;
typedef unsigned char B;
/* Physical rows have already been counted by device recipes and exclusive
 * scans. Read ONLY their two scalar allocation totals. The GPU still owns
 * validity, placement, register homes, edge moves and all instructions. */
static int physical_capacity(const E2Runtime*rt,I bound,const I*body_end,const I*edge_end,I*out){
    I b=0,e=0;
    int rc=rt->read_capacity(rt->user,&b,body_end);
    if(rc)return rc;
    rc=rt->read_capacity(rt->user,&e,edge_end);
    if(rc)return rc;
    if(bound<1||b<0||e<0||b>bound||e>bound-b)return 1;
    *out=b+e?b+e:1;
    return 0;
}
#define PTR(T,n) ((T*)reserve(rt,r,(size_t)(n),sizeof(T)))
static void capture_allocation_snapshot(const E2Runtime*t,const E2Result*r,const char*tag){
    const char*d=getenv("NCC_RA_CAPTURE_DIR");
    if(!d||!*d||!t||!t->read_bytes||!r||r->B!=1)return;
    if(t->sync(t->user))return;
    struct {const char*n;
        const void*p;
        size_t z;
    }
    a[]={
        {"home.i64",r->home,(size_t)r->V*8},{"bank.i64",r->bank,(size_t)r->V*8},
        {"owner.i64",r->owner,(size_t)r->V*8},{"width.i64",r->width,(size_t)r->V*8},{"begin.i64",r->begin,(size_t)r->V*8},
        {"end.i64",r->end,(size_t)r->V*8},{"record.i64",r->record,(size_t)r->R*8},
        {"frame.i64",r->frame,(size_t)r->F*8},{"saved.i64",r->saved,(size_t)r->F*8},
        {"phys_count.i64",r->phys_count,8},
        {"phys_blocks.i64",r->phys_blocks,(size_t)(r->K+r->Gphys+1)*8},{"phys_functions.i64",r->phys_functions,(size_t)(r->K+r->Gphys)*8},
        {"edge_active.i64",r->edge_active,(size_t)r->Gphys*8},{"active_blocks.u8",r->active_blocks,(size_t)(r->K+r->Gphys)},
        {"physical_headers.i64",r->phys_headers,(size_t)r->H*16*8},
        {"physical_operands.i64",r->phys_operands,(size_t)r->H*14*8},
        {"moves.i64",r->moves,(size_t)r->P*8*8},
        {"move_mask.u8",r->move_mask,(size_t)r->P}
    };
    for(size_t i=0;i<sizeof(a)/sizeof(a[0]);i++){
        if(!a[i].p||!a[i].z)continue;
        void*x=malloc(a[i].z);
        if(!x)continue;
        if(!t->read_bytes(t->user,x,a[i].p,a[i].z)){
            char p[1024];
            if(snprintf(p,sizeof p,"%s\\%s%s",d,tag?tag:"",a[i].n)>0&&strlen(p)<sizeof p){
                FILE*f=fopen(p,"wb");
                if(f){
                    fwrite(x,1,a[i].z,f);
                    fclose(f);
                }}}
        free(x);
    }
}
static void capture_allocation_buffer(const E2Runtime*t,const char*name,const void*p,size_t z){
    const char*d=getenv("NCC_RA_CAPTURE_DIR");
    if(!d||!*d||!t||!t->read_bytes||!name||!p||!z)return;
    if(t->sync(t->user))return;
    void*x=malloc(z);
    if(!x)return;
    if(!t->read_bytes(t->user,x,p,z)){
        char q[1024];
        if(snprintf(q,sizeof q,"%s\\%s",d,name)>0&&strlen(q)<sizeof q){
            FILE*f=fopen(q,"wb");
            if(f){
                fwrite(x,1,z,f);
                fclose(f);
            }}}
    free(x);
}
static void capture_final_allocation(const E2Runtime*t,const E2Result*r){
    capture_allocation_snapshot(t,r,NULL);
}
static void capture_machine_snapshot(const E2Runtime*t,const E2Machine*m,const char*tag){
    const char*d=getenv("NCC_RA_CAPTURE_DIR");
    if(!d||!*d||!t||!m||!t->read_bytes||m->B!=1)return;
    if(t->sync(t->user))return;
    I n=0;
    if(t->read_bytes(t->user,&n,m->count,8)||n<0||n>m->M)return;
    char name[128];
    snprintf(name,sizeof name,"%smachine_count.i64",tag?tag:"");
    capture_allocation_buffer(t,name,m->count,8);
    snprintf(name,sizeof name,"%smachine_headers.i64",tag?tag:"");
    capture_allocation_buffer(t,name,m->headers,(size_t)n*8*8);
    snprintf(name,sizeof name,"%smachine_operands.i64",tag?tag:"");
    capture_allocation_buffer(t,name,m->operands,(size_t)n*21*8);
    snprintf(name,sizeof name,"%smachine_fn_size.i64",tag?tag:"");
    capture_allocation_buffer(t,name,m->fn_size,(size_t)m->F*8);
    snprintf(name,sizeof name,"%smachine_fn_offsets.i64",tag?tag:"");
    capture_allocation_buffer(t,name,m->fn_offsets,(size_t)(m->F+1)*8);
}
static void *reserve(const E2Runtime *rt,E2Result *r,size_t n,size_t s){
    void *p=0;
    if(r->error)return 0;
    if(!n)n=1;
    if(n>SIZE_MAX/s||r->allocation_count>=128||n*s>SIZE_MAX-r->allocated){
        r->error=1;
        return 0;
    }
    int rc=rt->alloc(rt->user,&p,n*s);
    if(rc||!p){
        fprintf(stderr,"backend allocation failed: bytes=%zu retained=%zu rc=%d\n",n*s,r->allocated,rc);
        r->error=rc?rc:1;
        return 0;
    }
    r->allocated+=n*s;
    r->allocations[r->allocation_count++]=p;
    return p;
}
static void launch(const E2Runtime *rt,E2Result *r,const char *name,I n,I b,void **a){
    if(r->error||!n)return;
    if(n<0||n>INT_MAX||b<1||b>65535){
        r->error=1;
        return;
    }
    r->error=rt->launch(rt->user,name,(unsigned)n,(unsigned)b,a);
    r->launches++;
    if(r->error)fprintf(stderr,"backend kernel launch failed: %s lanes=%lld batch=%lld rc=%d\n",name,n,b,r->error);
}
/* Arguments are scalar capacity metadata and opaque device addresses only. */
#define RUN(name,n,b,...) do {void *aa[]={__VA_ARGS__};launch(rt,r,#name,n,b,aa);} while(0)
static void copy(const E2Runtime *rt,E2Result *r,void *d,const void *s,size_t n){
    if(!r->error&&n)r->error=rt->copy(rt->user,d,s,n);
}
static void fill(const E2Runtime *rt,E2Result *r,I B,I N,I value,I *out){
    RUN(ncc_e2_fill,N,B,&N,&value,&out);
}
static void fill_u(const E2Runtime *rt,E2Result *r,I B,I N,U value,U *out){
    RUN(ncc_e2_fill_u,N,B,&N,&value,&out);
}
static void sort(const E2Runtime *rt,E2Result *r,I B,I N,const I *keys,I *sorted,I *perm,I *scratch,I *pscratch){
    I *a=sorted,*b=scratch,*p=perm,*q=pscratch;
    copy(rt,r,a,keys,(size_t)B*N*8);
    RUN(ncc_e2_iota,N,B,&N,&p);
    for(I w=1;w<N;w*=2){
        RUN(ncc_e2_merge,N,B,&N,&w,&a,&p,&b,&q);
        I *t=a;
        a=b;
        b=t;
        t=p;
        p=q;
        q=t;
    }
    if(a!=sorted){
        copy(rt,r,sorted,a,(size_t)B*N*8);
        copy(rt,r,perm,p,(size_t)B*N*8);
    }}
static void scan(const E2Runtime *rt,E2Result *r,I B,I N,int mode,const I *input,I *out,I *scratch){
    I *a=out,*b=scratch;
    copy(rt,r,a,input,(size_t)B*N*8);
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&a,&b);
        I *t=a;
        a=b;
        b=t;
    }
    if(a!=out)copy(rt,r,out,a,(size_t)B*N*8);
}
static void exclusive(const E2Runtime *rt,E2Result *r,I B,I N,const I *in,I *out,I *tmp,I *scratch){
    scan(rt,r,B,N,0,in,tmp,scratch);
    RUN(ncc_e2_exclusive,N+1,B,&N,&tmp,&out);
}
int e2_release(const E2Runtime *rt,E2Result*r){
    int rc=rt->sync(rt->user);
    while(r->allocation_count){
        int x=rt->release(rt->user,r->allocations[--r->allocation_count]);
        if(!rc)rc=x;
    }
    return rc;
}

/* The original E3 optimizer ran immediately after plan construction.  The
 * native E15 path retained its later SSA transactions but accidentally
 * omitted this GPU-resident pass, leaving constant arithmetic in the packet
 * presented to the Win64 backend.  Keep the recovered pass verbatim at the
 * original boundary; all decisions and mutations remain device-side. */
