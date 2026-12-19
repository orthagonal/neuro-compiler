/* Hosted C17; no CUDA headers or CUDA runtime library. The GPU binary is an asset.
 * One compiler thread owns this primary-context reference and scratch arena. */
#include "cuda_driver.h"
#include "math_subset.h"
#include "live_search.h"
#include "live_chunk.h"
#define LIVE_BG 478
#define LIVE_BK 186
#define LIVE_N 45
#include "assets/weights.h"
#define TR_CACHE 8192
#define TR_WEIGHT_BYTES ((NCC_WEIGHT_COUNT-W_transition_sym_weight)*sizeof(float))
static void live_shutdown(void);
#ifdef NCC_STAGE0_HOST
#include "driver_host.h"
#else
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <dlfcn.h>
#endif
typedef unsigned long long DP;
typedef void *Handle;
#ifndef NCC_STAGE0_HOST
_Static_assert(sizeof(long)==8 && sizeof(DP)==8 && sizeof(void*)==8,"LP64 only");
#endif
typedef int (*NccFn_init)(unsigned);
static NccFn_init init;
typedef int (*NccFn_device_get)(int*,int);
static NccFn_device_get device_get;
typedef int (*NccFn_retain)(Handle*,int);
static NccFn_retain retain;
typedef int (*NccFn_release)(int);
static NccFn_release release;
typedef int (*NccFn_set_current)(Handle);
static NccFn_set_current set_current;
typedef int (*NccFn_get_current)(Handle*);
static NccFn_get_current get_current;
typedef int (*NccFn_load)(Handle*,const char*);
static NccFn_load load;
typedef int (*NccFn_unload)(Handle);
static NccFn_unload unload;
typedef int (*NccFn_function)(Handle*,Handle,const char*);
static NccFn_function function;
typedef int (*NccFn_alloc)(DP*,size_t);
static NccFn_alloc alloc;
typedef int (*NccFn_free_device)(DP);
static NccFn_free_device free_device;
typedef int (*NccFn_h2d)(DP,const void*,size_t);
static NccFn_h2d h2d;
typedef int (*NccFn_d2h)(void*,DP,size_t);
static NccFn_d2h d2h;
typedef int (*NccFn_launch)(Handle,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,Handle,void**,void**);
static NccFn_launch launch;
typedef int (*NccFn_sync_context)(void);
static NccFn_sync_context sync_context;
static Handle driver,context,previous,module,kernels[12];
#define SCRATCH_N 8
#define WEIGHT_N 64
#define WEIGHT_MAX 1048576
static DP buffers[SCRATCH_N];
static size_t capacity[SCRATCH_N];
/* Content-validated cache: pointer reuse and in-place mutation cannot return
 * stale values. Separate device allocations never alias scratch buffers. */
static DP weight_device[WEIGHT_N];
static unsigned char *weight_copy[WEIGHT_N];
static size_t weight_size[WEIGHT_N];
static unsigned weight_age[WEIGHT_N],weight_clock;
static int device,retained,ready,previous_valid;
static int error(const char *where,int rc){fprintf(stderr,"NCC CUDA: %s (%d)\n",where,rc);return 1;}
void ncc_cuda_shutdown(void){
    if(retained && set_current && set_current(context)==0){
        live_shutdown();
        for(int i=0;i<SCRATCH_N;i++)if(buffers[i])free_device(buffers[i]);
        for(int i=0;i<WEIGHT_N;i++)if(weight_device[i])free_device(weight_device[i]);
        if(module)unload(module);
    }
    if(previous_valid)set_current(previous);
    if(retained)release(device);
    if(driver)dlclose(driver);
    driver=context=previous=module=NULL;retained=ready=previous_valid=0;
    for(int i=0;i<WEIGHT_N;i++){free(weight_copy[i]);weight_copy[i]=NULL;weight_device[i]=0;weight_size[i]=0;weight_age[i]=0;}
    weight_clock=0;
    memset(buffers,0,sizeof buffers);memset(capacity,0,sizeof capacity);memset(kernels,0,sizeof kernels);
}
#ifdef NCC_STAGE0_HOST
static void shutdown_cb(void *arg){ncc_cuda_shutdown();}
#endif
#define SYMBOL(f,s) do{void *p=dlsym(driver,s);if(!p){error(s,-1);goto fail;}memcpy(&f,&p,sizeof f);}while(0)
#define INIT(call) do{int r=(call);if(r){error(#call,r);goto fail;}}while(0)
int ncc_cuda_probe(void){
    if(ready)return 0;
    const char *path=getenv("NCC_CUDA_MODULE");
    if(!path||!*path){error("set NCC_CUDA_MODULE to a frozen cubin",-1);return 1;}
    driver=dlopen("libcuda.so.1",RTLD_NOW|RTLD_LOCAL);
    if(!driver){error("libcuda.so.1 unavailable",-1);return 1;}
    SYMBOL(init,"cuInit");SYMBOL(device_get,"cuDeviceGet");
    SYMBOL(retain,"cuDevicePrimaryCtxRetain");SYMBOL(release,"cuDevicePrimaryCtxRelease_v2");
    SYMBOL(set_current,"cuCtxSetCurrent");SYMBOL(get_current,"cuCtxGetCurrent");
    SYMBOL(load,"cuModuleLoad");SYMBOL(unload,"cuModuleUnload");SYMBOL(function,"cuModuleGetFunction");
    SYMBOL(alloc,"cuMemAlloc_v2");SYMBOL(free_device,"cuMemFree_v2");
    SYMBOL(h2d,"cuMemcpyHtoD_v2");SYMBOL(d2h,"cuMemcpyDtoH_v2");
    SYMBOL(launch,"cuLaunchKernel");SYMBOL(sync_context,"cuCtxSynchronize");
    INIT(init(0));INIT(device_get(&device,0));INIT(get_current(&previous));previous_valid=1;
    INIT(retain(&context,device));retained=1;INIT(set_current(context));INIT(load(&module,path));
    INIT(function(&kernels[0],module,"ncc_linear_v1"));INIT(function(&kernels[1],module,"ncc_add_v1"));
    INIT(function(&kernels[2],module,"ncc_relu_v1"));INIT(function(&kernels[3],module,"ncc_alias_v1"));
    INIT(function(&kernels[4],module,"ncc_conv_v1"));
    if(getenv("NCC_GPU_GELU"))INIT(function(&kernels[8],module,"ncc_linear_gelu_v1"));
    if(getenv("NCC_FUSE_RELU"))INIT(function(&kernels[5],module,"ncc_linear_relu_input_v1"));
    if(getenv("NCC_GPU_ATTENTION")){
        INIT(function(&kernels[6],module,"ncc_attention_dot_v1"));
        INIT(function(&kernels[7],module,"ncc_attention_value_v1"));
    }
    if(getenv("NCC_BATCH_ENCODE")){
        INIT(function(&kernels[9],module,"ncc_conv_batch_v1"));
        INIT(function(&kernels[10],module,"ncc_attention_dot_batch_v1"));
        INIT(function(&kernels[11],module,"ncc_attention_value_batch_v1"));
    }
#ifdef NCC_STAGE0_HOST
    if(__cxa_atexit(shutdown_cb,NULL,NULL)){error("__cxa_atexit",-1);goto fail;}
#else
    if(atexit(ncc_cuda_shutdown)){error("atexit",-1);goto fail;}
#endif
    ready=1;return 0;
fail:ncc_cuda_shutdown();return 1;
}
#undef SYMBOL
#undef INIT
static int reserve(int i,size_t bytes){
    if(capacity[i]>=bytes)return 0;
    if(buffers[i]){int r=free_device(buffers[i]);if(r)return error("free scratch",r);buffers[i]=0;capacity[i]=0;}
    int r=alloc(&buffers[i],bytes);if(r){buffers[i]=0;return error("allocate scratch",r);}capacity[i]=bytes;return 0;
}
static int upload(int i,const void *p,size_t n){if(!p||reserve(i,n))return 1;int r=h2d(buffers[i],p,n);return r?error("upload",r):0;}
static int weight_find(const void *p,size_t n){
    for(int i=0;i<WEIGHT_N;i++)if(weight_size[i]==n&&weight_device[i]){
        if(!memcmp(weight_copy[i],p,n))return i;
    }
    return -1;
}
static int weight_victim(void){
    int best=0;
    for(int i=0;i<WEIGHT_N;i++){
        if(!weight_device[i])return i;
        if(weight_age[i]<weight_age[best])best=i;
    }
    return best;
}
static int weight_store(int i,const void *p,size_t n){
    if(weight_device[i]){
        int r=free_device(weight_device[i]);if(r)return error("free weight",r);
        weight_device[i]=0;
    }
    free(weight_copy[i]);weight_copy[i]=malloc(n);weight_size[i]=0;
    if(!weight_copy[i])return error("weight host allocation",-1);
    int r=alloc(&weight_device[i],n);if(r){weight_device[i]=0;return error("allocate weight",r);}
    r=h2d(weight_device[i],p,n);if(r)return error("upload weight",r);
    memcpy(weight_copy[i],p,n);weight_size[i]=n;return 0;
}
static int weight_upload(int scratch,const void *p,size_t n,DP *out){
    if(!p)return 1;
    if(n>WEIGHT_MAX||getenv("NCC_DISABLE_WEIGHT_CACHE")){
        if(upload(scratch,p,n))return 1;*out=buffers[scratch];return 0;
    }
    int i=weight_find(p,n);
    if(i<0){i=weight_victim();if(weight_store(i,p,n))return 1;}
    weight_clock++;weight_age[i]=weight_clock;*out=weight_device[i];return 0;
}
static int download(int i,void *p,size_t n){if(!p)return 1;int r=d2h(p,buffers[i],n);return r?error("download",r):0;}
static int enqueue(int k,size_t n,void **args){
    if(!n)return 1;size_t grid=(n-1)/256+1;if(grid>2147483647UL)return 1;
    int r=launch(kernels[k],(unsigned)grid,1,1,256,1,1,0,NULL,args,NULL);
    return r?error("launch",r):0;
}
static int finish(void){int r=sync_context();return r?error("synchronize",r):0;}
static int run(int k,size_t n,void **args){return enqueue(k,n,args)||finish();}
/* Bound element counts to INT_MAX; kernel indexing and host contracts agree. */
static int count(size_t a,size_t b,size_t *out){if(!a||!b||a>2147483647UL/b)return 1;*out=a*b;return 0;}
int ncc_cuda_linear(const float*x,const float*w,const float*b,float*y,int r,int ni,int no){
    size_t nx,nw,ny;if(r<1||ni<1||no<1||!y||count(r,ni,&nx)||count(no,ni,&nw)||count(r,no,&ny)||ncc_cuda_probe())return 1;
    DP dw,db;
    if(upload(0,x,nx*4)||weight_upload(1,w,nw*4,&dw)||weight_upload(2,b,(size_t)no*4,&db)||reserve(3,ny*4))return 1;
    int ar=r,ai=ni,ao=no;
    void *args[]={&buffers[0],&dw,&db,&buffers[3],&ar,&ai,&ao};
    return run(0,ny,args)||download(3,y,ny*4);
}
int ncc_cuda_add(float*x,const float*y,int n){
    if(n<0)return 1;if(!n)return 0;if(ncc_cuda_probe()||upload(0,x,(size_t)n*4)||upload(1,y,(size_t)n*4))return 1;
    int an=n;void *args[]={&buffers[0],&buffers[1],&an};return run(1,n,args)||download(0,x,(size_t)n*4);
}
int ncc_cuda_relu(float*x,int n){
    if(n<0)return 1;if(!n)return 0;if(ncc_cuda_probe()||upload(0,x,(size_t)n*4))return 1;
    int an=n;void *args[]={&buffers[0],&an};return run(2,n,args)||download(0,x,(size_t)n*4);
}
int ncc_cuda_alias(const long*x,long*y,long n){
    if(n<0||n>2147483647L)return 1;if(!n)return 0;if(!x||!y)return 1;
    for(long i=0;i<n;i++)if(x[i]<0||x[i]>=n)return 1;
    if(ncc_cuda_probe()||upload(0,x,(size_t)n*8)||reserve(1,(size_t)n*8))return 1;
    long an=n;void *args[]={&buffers[0],&buffers[1],&an};return run(3,n,args)||download(1,y,(size_t)n*8);
}
int ncc_cuda_conv(const float*h,float*z,const float*w,const float*b,int n,int d){
    size_t nh;if(n<1||d<1||d>1073741823||!z||count(n,64,&nh)||ncc_cuda_probe())return 1;
    DP dw,db;
    if(upload(0,h,nh*4)||reserve(1,nh*4)||weight_upload(2,w,64*64*5*4,&dw)||weight_upload(3,b,64*4,&db))return 1;
    int an=n,ad=d;void *args[]={&buffers[0],&buffers[1],&dw,&db,&an,&ad};return run(4,nh,args)||download(1,z,nh*4);
}

int ncc_cuda_conv_batch(const float*h,float*z,const float*w,const float*b,int n,int d,int batch){
    size_t nh;if(n<1||n>4096||batch<2||batch>32||d<1||d>4||!z||count((size_t)n*batch,64,&nh)||ncc_cuda_probe()||!kernels[9])return 1;
    DP dw,db;if(upload(0,h,nh*4)||reserve(1,nh*4)||weight_upload(2,w,64*64*5*4,&dw)||weight_upload(3,b,64*4,&db))return 1;
    int an=n,ad=d,ab=batch;void *args[]={&buffers[0],&buffers[1],&dw,&db,&an,&ad,&ab};return run(9,nh,args)||download(1,z,nh*4);
}

/* Resident feed-forward chain. Enqueue three existing kernels on the same
 * default stream, synchronize once. No change to FP32 summation order. */
static int linear_enqueue_kind(int kind,DP x,DP w,DP b,DP y,int r,int ni,int no){
    DP ax=x,aw=w,ab=b,ay=y;int ar=r,ai=ni,ao=no;
    void *args[]={&ax,&aw,&ab,&ay,&ar,&ai,&ao};
    return enqueue(kind,(size_t)r*no,args);
}
static int relu_enqueue(DP x,int n){
    DP ax=x;int an=n;void *args[]={&ax,&an};return enqueue(2,n,args);
}
int ncc_cuda_ff(const float*x,const float*w1,const float*b1,const float*w2,const float*b2,float*y,int r,int d){
    size_t nx,nh,nw;
    if(r<1||d<1||d>1073741823||!y||count(r,d,&nx)||count(r,2*d,&nh)||count(d,2*d,&nw)||ncc_cuda_probe())return 1;
    DP a,b,c,e;
    if(upload(0,x,nx*4)||reserve(3,nh*4)||reserve(7,nx*4))return 1;
    if(weight_upload(1,w1,nw*4,&a)||weight_upload(2,b1,(size_t)2*d*4,&b))return 1;
    if(weight_upload(4,w2,nw*4,&c)||weight_upload(5,b2,(size_t)d*4,&e))return 1;
    if(linear_enqueue_kind(0,buffers[0],a,b,buffers[3],r,d,2*d))return 1;
    if(kernels[5]){
        if(linear_enqueue_kind(5,buffers[3],c,e,buffers[7],r,2*d,d))return 1;
    }else{
        if(relu_enqueue(buffers[3],(int)nh))return 1;
        if(linear_enqueue_kind(0,buffers[3],c,e,buffers[7],r,2*d,d))return 1;
    }
    return finish()||download(7,y,nx*4);
}

static void softmax_tile(float *score,const long *mask,int n,int rows,float scale){
    for(int i=0;i<rows;i++){
        float *p=score+i*n;float peak=-3.402823466e38f;
        for(int j=0;j<n;j++){p[j]=mask[j]?p[j]*scale:-3.402823466e38f;if(p[j]>peak)peak=p[j];}
        float sum=0;for(int j=0;j<n;j++){p[j]=mask[j]?expf(p[j]-peak):0;sum+=p[j];}
        for(int j=0;j<n;j++)p[j]=p[j]/sum;
    }
}
static int attention_dot(int n,int d,int start,int rows,float *score){
    int an=n,ad=d,as=start,ar=rows;
    void *args[]={&buffers[0],&buffers[1],&an,&ad,&as,&ar};
    size_t sz=(size_t)rows*4*n;
    return run(6,sz,args)||download(1,score,sz*4);
}
static int attention_value(int n,int d,int rows,const float *score,float *out){
    int an=n,ad=d,ar=rows;
    void *args[]={&buffers[0],&buffers[2],&buffers[3],&an,&ad,&ar};
    size_t sz=(size_t)rows*4*n,ny=(size_t)rows*d;
    if(upload(2,score,sz*4)||reserve(3,ny*4))return 1;
    return run(7,ny,args)||download(3,out,ny*4);
}
int ncc_cuda_attention(const float*qkv,const long*mask,float*out,int n,int d){
    if(!qkv||!mask||!out||n<1||n>4096||d<4||d>128||d%4||ncc_cuda_probe()||!kernels[6]||!kernels[7])return 1;
    int tile=16;size_t ns=(size_t)tile*4*n;
    float *score=malloc(ns*4);if(!score)return 1;
    if(upload(0,qkv,(size_t)n*3*d*4)||reserve(1,ns*4)){free(score);return 1;}
    float scale=1.0f/sqrtf((float)(d/4));int rc=0;
    for(int start=0;start<n;start+=tile){
        int rows=n-start;if(rows>tile)rows=tile;
        if(attention_dot(n,d,start,rows,score)){rc=1;break;}
        softmax_tile(score,mask,n,rows*4,scale);
        if(attention_value(n,d,rows,score,out+start*d)){rc=1;break;}
    }
    free(score);return rc;
}

int ncc_cuda_attention_batch(const float*qkv,const long*mask,float*out,int n,int d,int batch){
    if(!qkv||!mask||!out||n<1||n>4096||d<4||d>128||d%4||batch<2||batch>32||ncc_cuda_probe()||!kernels[10]||!kernels[11])return 1;
    int tile=16;size_t ns=(size_t)batch*tile*4*n,ny=(size_t)batch*tile*d;
    float *score=malloc(ns*4),*value=malloc(ny*4);if(!score||!value){free(score);free(value);return 1;}
    int rc=0;if(upload(0,qkv,(size_t)batch*n*3*d*4)||reserve(1,ns*4)||reserve(3,ny*4)){rc=1;goto done;}
    float scale=1.0f/sqrtf((float)(d/4));
    int an=n,ad=d,ab=batch;
    for(int start=0;start<n;start+=tile){
        int rows=n-start;if(rows>tile)rows=tile;size_t sz=(size_t)batch*rows*4*n,sy=(size_t)batch*rows*d;
        void *dot[]={&buffers[0],&buffers[1],&an,&ad,&start,&rows,&ab};
        if(run(10,sz,dot)||download(1,score,sz*4)){rc=1;break;}
        for(int q=0;q<batch;q++)softmax_tile(score+(size_t)q*rows*4*n,mask+(size_t)q*n,n,rows*4,scale);
        void *val[]={&buffers[0],&buffers[2],&buffers[3],&an,&ad,&rows,&ab};
        if(upload(2,score,sz*4)||run(11,sy,val)||download(3,value,sy*4)){rc=1;break;}
        for(int q=0;q<batch;q++)memcpy(out+((size_t)q*n+start)*d,value+(size_t)q*rows*d,(size_t)rows*d*4);
    }
 done:free(score);free(value);return rc;
}

int ncc_cuda_transition_pair(const float*x,const float*w1,const float*b1,const float*w2,const float*b2,float*y,int r,int ni,int nh,int no){
    size_t nx,mid,ny,nw1,nw2;
    if(r<1||ni<1||nh<1||no<1||!y||count(r,ni,&nx)||count(r,nh,&mid)||count(r,no,&ny)||count(ni,nh,&nw1)||count(nh,no,&nw2)||ncc_cuda_probe()||!kernels[8])return 1;
    DP a,b,c,e;
    if(upload(0,x,nx*4)||reserve(3,mid*4)||reserve(7,ny*4))return 1;
    if(weight_upload(1,w1,nw1*4,&a)||weight_upload(2,b1,(size_t)nh*4,&b))return 1;
    if(weight_upload(4,w2,nw2*4,&c)||weight_upload(5,b2,(size_t)no*4,&e))return 1;
    if(linear_enqueue_kind(8,buffers[0],a,b,buffers[3],r,ni,nh))return 1;
    if(linear_enqueue_kind(0,buffers[3],c,e,buffers[7],r,nh,no))return 1;
    return finish()||download(7,y,ny*4);
}
/* One secondary module in the same primary CUDA context. No extra process.
 * Device beams and immutable grammar survive between live search steps. */
static Handle live_module,live_fn[19];
static int neural_on,neural_steps,neural_cache;
static int neural_fuse_local,live_fuse_merge,fused_local_steps,fused_merge_steps;
static float neural_best;
static int chunk_calls,chunk_advanced,chunk_stops,chunk_misses;
#if (NCC_WEIGHT_COUNT-W_transition_sym_weight) != 54826
#error Transition weight ABI changed
#endif
static float neural_weights[54826],neural_table[8193];
static int neural_weights_valid,neural_table_valid,neural_weight_layout,neural_layout;
static DP live_buf[LIVE_N];static size_t live_cap[LIVE_N];
static unsigned char *live_grammar_copy;
static const unsigned char *live_pinned_grammar;
static int live_pin_uploaded,live_pending;
static int live_len,live_width,live_cur,live_count,live_step;
static const void *gpu_chart_host;
void ncc_live_chart_discard(void){gpu_chart_host=NULL;}
static int gpu_chart_n,gpu_chart_ns,gpu_chart_w;
static int live_chart_mode,live_chart_ns,live_chart_w,live_scope_on;
static int live_trace_enabled,live_budget,live_compact,live_tail_enabled,live_tail_cur;
static uint64_t *live_tail_shadow;
/* One synchronous D2H publishes both global result and next metadata.
 * The speculative advance kernel is a no-op on terminal/empty results. */
static int live_packet,live_packet_prepared,live_packet_ready,live_packet_steps;
static unsigned long long live_up_calls,live_down_calls,live_up_bytes,live_down_bytes,live_launch_calls,live_sync_calls;
void ncc_live_report_io(void){if(getenv("NCC_LIVE_CHUNK"))fprintf(stderr,"live chunk calls=%d advanced=%d stops=%d\n",chunk_calls,chunk_advanced,chunk_stops);if(neural_fuse_local||live_fuse_merge)fprintf(stderr,"live fusion local=%d merge=%d layout=%d\n",fused_local_steps,fused_merge_steps,neural_layout);fprintf(stderr,"live io up_calls=%llu down_calls=%llu up_bytes=%llu down_bytes=%llu launches=%llu syncs=%llu\n",live_up_calls,live_down_calls,live_up_bytes,live_down_bytes,live_launch_calls,live_sync_calls);}
static int live_finish(void){live_sync_calls++;return finish();}
#if NCC_LIVE_META_BYTES != 28 || LIVE_BK != 186
#error Packet ABI changed
#endif
_Static_assert(sizeof(int)==4 && sizeof(float)==4,"packet primitive ABI");
static unsigned char live_packet_host[14340];
static unsigned char *live_input_host;
static int live_advance_enqueue(int n,int step,DP result,DP meta);
static void live_shutdown(void){
    for(int i=0;i<LIVE_N;i++){if(live_buf[i])free_device(live_buf[i]);live_buf[i]=0;live_cap[i]=0;}
    if(live_module)unload(live_module);live_module=NULL;gpu_chart_host=NULL;
    free(live_input_host);live_input_host=NULL;
    memset(live_fn,0,sizeof live_fn);free(live_grammar_copy);live_grammar_copy=NULL;free(live_tail_shadow);live_tail_shadow=NULL;
    live_len=live_width=live_cur=live_count=live_step=0;live_chart_mode=0;live_pin_uploaded=0;live_pending=0;live_pinned_grammar=NULL;neural_weights_valid=neural_table_valid=neural_on=0;
}
static int live_symbol(int index,const char *name){
    int r=function(&live_fn[index],live_module,name);if(r){live_shutdown();return error(name,r);}return 0;
}
static int live_init(void){
    if(ncc_cuda_probe())return 1;if(live_module)return 0;
    const char *path=getenv("NCC_LIVE_MODULE");if(!path||!*path)return error("set NCC_LIVE_MODULE",-1);
    int r=load(&live_module,path);if(r){live_module=NULL;return error("load live module",r);}
    if(live_symbol(0,"ncc_live_candidates"))return 1;
    if(live_symbol(1,"ncc_live_local"))return 1;
    if(live_symbol(2,"ncc_live_advance_kernel"))return 1;
    if(live_symbol(3,"ncc_live_linear_lut"))return 1;
    if(live_symbol(4,"ncc_live_normalize"))return 1;
    if(live_symbol(5,"ncc_live_fused"))return 1;
    if(live_symbol(6,"ncc_live_chart_fused"))return 1;
    if(live_symbol(7,"ncc_live_global_merge"))return 1;
    if(live_symbol(8,"ncc_live_advance_history_v2"))return 1;
    if(live_symbol(9,"ncc_live_traceback"))return 1;
    if(getenv("NCC_LIVE_NEURAL")){
        if(live_symbol(10,"ncc_live_neural")||live_symbol(11,"ncc_live_neural_publish"))return 1;
    }
    if(getenv("NCC_LIVE_FUSE_LOCAL")){r=function(&live_fn[12],live_module,"ncc_live_neural_local");if(r){live_shutdown();return error("ncc_live_neural_local",r);}}
    if(getenv("NCC_LIVE_FUSE_MERGE")){r=function(&live_fn[13],live_module,"ncc_live_merge_advance");if(r){live_shutdown();return error("ncc_live_merge_advance",r);}}
    if(getenv("NCC_LIVE_CHUNK")){r=function(&live_fn[14],live_module,"ncc_live_chunk");if(r){live_shutdown();return error("ncc_live_chunk",r);}r=function(&live_fn[16],live_module,"ncc_live_chunk4");if(r){live_shutdown();return error("ncc_live_chunk4",r);}r=function(&live_fn[17],live_module,"ncc_live_chunk16");if(r){live_shutdown();return error("ncc_live_chunk16",r);}}
    if(getenv("NCC_LIVE_BATCH")){r=function(&live_fn[15],live_module,"ncc_live_first_batch");if(r){live_shutdown();return error("ncc_live_first_batch",r);}}
    if(getenv("NCC_GPU_CHART")){r=function(&live_fn[18],live_module,"ncc_live_chart_build");if(r){live_shutdown();return error("ncc_live_chart_build",r);}}
    return 0;
}
static int live_reserve(int i,size_t n){
    if(live_cap[i]>=n)return 0;
    if(live_buf[i]){int r=free_device(live_buf[i]);if(r)return error("live free",r);live_buf[i]=0;live_cap[i]=0;}
    int r=alloc(&live_buf[i],n);if(r){live_buf[i]=0;return error("live allocate",r);}live_cap[i]=n;return 0;
}
static int live_put(int i,const void *p,size_t n){if(!p||live_reserve(i,n))return 1;live_up_calls++;live_up_bytes+=n;int r=h2d(live_buf[i],p,n);return r?error("live upload",r):0;}
static int live_get(int i,void *p,size_t n){if(!p)return 1;live_down_calls++;live_down_bytes+=n;int r=d2h(p,live_buf[i],n);return r?error("live download",r):0;}
static int live_launch_blocks(int i,int grid,int block,void **args){live_launch_calls++;int r=launch(live_fn[i],(unsigned)grid,1,1,(unsigned)block,1,1,0,NULL,args,NULL);return r?error("live launch blocks",r):0;}
static int live_launch(int i,size_t n,void **args){if(!n)return 1;live_launch_calls++;int r=launch(live_fn[i],(unsigned)((n-1)/256+1),1,1,256,1,1,0,NULL,args,NULL);return r?error("live launch",r):0;}
int ncc_live_packet_steps(void){return live_packet_steps;}
int ncc_live_end(void){if(live_pending){if(live_finish())return 1;live_pending=0;}return 0;}
void ncc_live_pin_grammar(const unsigned char *g){live_pinned_grammar=g;live_pin_uploaded=0;}
static int live_upload_grammar(const unsigned char *g){
    if(!(live_pin_uploaded&&g==live_pinned_grammar)&&(!live_grammar_copy||memcmp(live_grammar_copy,g,NCC_LIVE_GRAMMAR_BYTES))){
        if(!live_grammar_copy){live_grammar_copy=malloc(NCC_LIVE_GRAMMAR_BYTES);if(!live_grammar_copy)return 1;}
        if(live_put(0,g,NCC_LIVE_GRAMMAR_BYTES)){free(live_grammar_copy);live_grammar_copy=NULL;return 1;}
        memcpy(live_grammar_copy,g,NCC_LIVE_GRAMMAR_BYTES);live_pin_uploaded=0;
    }
    if(g==live_pinned_grammar)live_pin_uploaded=1;
    return 0;
}
int ncc_live_begin(const unsigned char *g,const void *tok,const void *lex,const void *counts,const void *spine,int len,int width,const void *beam,int compact){
    if(!g||len<1||len>4095||width<1||width>512||live_init()||ncc_live_end())return 1;
    live_up_calls=live_down_calls=live_up_bytes=live_down_bytes=live_launch_calls=live_sync_calls=0;neural_on=neural_steps=fused_local_steps=fused_merge_steps=0;chunk_calls=chunk_advanced=chunk_stops=chunk_misses=0;
    neural_fuse_local=getenv("NCC_LIVE_FUSE_LOCAL")!=NULL;live_fuse_merge=getenv("NCC_LIVE_FUSE_MERGE")!=NULL;
    if(live_upload_grammar(g))return 1;
    size_t n=(size_t)len+1,bs=(size_t)width*NCC_LIVE_BEAM_BYTES;
    if(live_put(1,tok,n*8)||live_put(2,lex,n*8)||live_put(3,counts,n*72)||live_put(4,spine,n*8)||live_reserve(5,bs)||live_reserve(6,bs)||live_put(5,beam,NCC_LIVE_BEAM_BYTES))return 1;
    live_compact=compact;live_packet=compact&&getenv("NCC_LIVE_PACKET")!=NULL;live_packet_prepared=live_packet_ready=live_packet_steps=0;
    if(live_fuse_merge&&(!live_packet||!getenv("NCC_LIVE_GLOBAL")||!live_fn[13]))return error("merge fusion requires packet/global",-1);
    if(compact&&live_reserve(21,(size_t)width*NCC_LIVE_META_BYTES))return 1;
    live_trace_enabled=getenv("NCC_LIVE_TRACE")!=NULL;live_budget=12*(len+1)+64;
    if(live_trace_enabled&&live_reserve(18,(size_t)live_budget*width*3*sizeof(int)))return 1;
    live_len=len;live_width=width;live_cur=5;live_count=1;live_step=0;live_chart_mode=live_chart_ns=live_chart_w=live_scope_on=0;live_tail_enabled=0;live_tail_cur=22;return 0;
}
int ncc_live_chart_build(const int *ptr,const void *edges,int ne,const int *accept,const int *next,int n,int ns,int w,void *bits){
    gpu_chart_host=NULL;if(!ptr||!edges||!accept||!next||!bits||ne<1||n<1||n>1536||ns<1||ns>5278||w!=(n+64)/64||live_init()||ncc_live_end()||!live_fn[18])return 1;
    size_t bytes=(size_t)(n+1)*ns*w*8;int rounds=0;
    if(live_put(39,ptr,(size_t)(ns+1)*4)||live_put(40,edges,(size_t)ne*8)||live_put(41,accept,(size_t)ns*4)||live_put(42,next,(size_t)(n+1)*ns*4)||live_reserve(12,bytes)||live_reserve(43,(size_t)ns*w*8)||live_reserve(44,4))return 1;
    void *args[]={&live_buf[12],&live_buf[43],&live_buf[39],&live_buf[40],&live_buf[41],&live_buf[42],&n,&ns,&w,&live_buf[44]};
    if(live_launch_blocks(18,1,256,args)||live_get(44,&rounds,4)||rounds<n+1||live_get(12,bits,bytes))return 1;
    gpu_chart_host=bits;gpu_chart_n=n;gpu_chart_ns=ns;gpu_chart_w=w;
    if(getenv("NCC_LIVE_DIAG"))fprintf(stderr,"live chart build tokens=%d states=%d words=%d rounds=%d\n",n,ns,w,rounds);return 0;
}
int ncc_live_chart_begin(const void *bits,int mode,int ns,int w,const int *map,const unsigned char *scope,int resident_tails){
    if(!live_module||mode<2||mode>4||ns<1||ns>5278||w<1||w>25)return 1;
    int resident=gpu_chart_host==bits&&gpu_chart_n==live_len&&gpu_chart_ns==ns&&gpu_chart_w==w;gpu_chart_host=NULL;
    if(!resident&&live_put(12,bits,((size_t)live_len+1)*ns*w*8))return 1;
    if(mode==4&&live_put(13,map,377*14*sizeof(int)))return 1;
    live_scope_on=scope!=NULL;if(scope&&live_put(14,scope,(size_t)live_len))return 1;
    live_chart_mode=mode;live_chart_ns=ns;live_chart_w=w;live_tail_enabled=resident_tails;live_tail_cur=22;
    if(resident_tails){
        size_t bytes=(size_t)live_width*128*25*8;
        uint64_t root[25]={0};root[live_len/64]=UINT64_C(1)<<(live_len%64);
        if(live_reserve(22,bytes)||live_reserve(23,bytes)||live_put(22,root,sizeof root))return 1;
        if(getenv("NCC_LIVE_SHADOW")){
            free(live_tail_shadow);live_tail_shadow=malloc((size_t)live_width*25*8);
            if(!live_tail_shadow||live_reserve(24,(size_t)live_width*25*8)||live_put(24,root,sizeof root))return 1;
        }
    }
    return 0;
}
/* 25 features, 26 transition parameters, 27 LUT, 28 current keys,
 * 29 cached keys, 30 cached normalized logits, 31 miss flags, 32 counters. */
static int live_upload_transition(const float *weights,const float *table){
    if(!neural_weights_valid||neural_weight_layout!=neural_layout||memcmp(neural_weights,weights,TR_WEIGHT_BYTES)){
        if(neural_layout){
            float *packed=malloc(TR_WEIGHT_BYTES);if(!packed)return 1;memcpy(packed,weights,TR_WEIGHT_BYTES);
            int a=W_transition_net_0_weight-W_transition_sym_weight,b=W_transition_net_2_weight-W_transition_sym_weight;
            for(int k=0;k<176;k++)for(int j=0;j<128;j++)packed[a+k*128+j]=weights[a+j*176+k];
            for(int k=0;k<128;k++)for(int j=0;j<LIVE_BK;j++)packed[b+k*LIVE_BK+j]=weights[b+j*128+k];
            int rc=live_put(26,packed,TR_WEIGHT_BYTES);free(packed);if(rc)return 1;
        }else if(live_put(26,weights,TR_WEIGHT_BYTES))return 1;
        memcpy(neural_weights,weights,TR_WEIGHT_BYTES);neural_weights_valid=1;neural_weight_layout=neural_layout;
    }
    if(!neural_table_valid||memcmp(neural_table,table,sizeof neural_table)){
        if(live_put(27,table,sizeof neural_table))return 1;memcpy(neural_table,table,sizeof neural_table);neural_table_valid=1;
    }
    return 0;
}
int ncc_live_neural_begin(const float *weights,const float *features,const float *table,int len){
    if(!live_compact||!live_packet||!live_fn[10]||!live_fn[11]||len!=live_len)return 1;
    int stats[2]={0,0};
    neural_layout=getenv("NCC_LIVE_TRANSPOSE")!=NULL;
    if(neural_layout&&!neural_fuse_local)return error("transpose requires local fusion",-1);
    if(live_upload_transition(weights,table))return 1;
    int *keys=malloc((size_t)TR_CACHE*5*4);if(!keys)return 1;
    for(int i=0;i<TR_CACHE*5;i++)keys[i]=-1;
    int key_error=live_put(29,keys,(size_t)TR_CACHE*5*4);free(keys);if(key_error)return 1;
    if(live_put(25,features,((size_t)len+1)*96*4)||live_reserve(28,(size_t)live_width*5*4)||live_reserve(30,(size_t)TR_CACHE*LIVE_BK*4)||live_reserve(31,(size_t)live_width*4)||live_put(32,stats,sizeof stats)||live_reserve(7,(size_t)live_width*LIVE_BK*4)||live_reserve(8,(size_t)live_width*4))return 1;
    neural_cache=getenv("NCC_DISABLE_TRANSITION_CACHE")==NULL;
    if(neural_fuse_local&&(neural_cache||!live_fn[12]))return error("local fusion requires uncached neural mode",-1);
    neural_on=1;return 0;
}
#ifndef NCC_STAGE0_HOST
/* Optional audit capture of the first eligible real search in this process.
 * Not on the normal compilation path; contains no device addresses. */
static int chunk_capture_blob(FILE *f,DP ptr,size_t n){
    if(!n)return 0;
    void *buf=malloc(n);if(!buf)return 1;
    int rc=d2h(buf,ptr,n);if(!rc&&fwrite(buf,1,n,f)!=n)rc=1;free(buf);return rc;
}
static int chunk_capture(const NccChunkJob *j){
    static int captured=0;const char *path=getenv("NCC_LIVE_CHUNK_CAPTURE");
    if(!path||captured||j->step)return 0;
    FILE *f=fopen(path,"wb");if(!f)return 1;size_t n=(size_t)j->len+1;
    int rc=fwrite("NCCCH01",1,8,f)!=8||fwrite(&j->len,1,48,f)!=48;
    rc=rc||chunk_capture_blob(f,j->grammar,NCC_LIVE_GRAMMAR_BYTES)||chunk_capture_blob(f,j->tokens,n*8)||chunk_capture_blob(f,j->lex,n*8)||chunk_capture_blob(f,j->counts,n*72)||chunk_capture_blob(f,j->spine,n*8)||chunk_capture_blob(f,j->features,n*96*4)||chunk_capture_blob(f,j->weights,TR_WEIGHT_BYTES)||chunk_capture_blob(f,j->table,8193*4)||chunk_capture_blob(f,j->beam0,NCC_LIVE_BEAM_BYTES)||chunk_capture_blob(f,j->tail0,j->chart?25*8:0)||chunk_capture_blob(f,j->bits,j->chart?n*j->ns*j->words*8:0)||chunk_capture_blob(f,j->map,j->chart==4?377*14*4:0)||chunk_capture_blob(f,j->scope,j->scope_on?j->len:0);
    if(fclose(f))rc=1;if(!rc)captured=1;return rc;
}
#endif
/* One bounded CTA launch advances many ordinary steps, then yields to host
 * for terminal acceptance. Unsupported widths and shadow mode use P24g. */
int ncc_live_chunk_run(int step,int budget,int live,float best,float penalty,int *advanced,int *next_count,int *stop,int *furthest,int *max_live){
    *advanced=0;*next_count=live;*stop=0;*furthest=0;*max_live=live;
    const char *mode=getenv("NCC_LIVE_CHUNK");if(!mode||live_width>NCC_CHUNK_WIDTH||getenv("NCC_LIVE_SHADOW"))return 0;
    if(!neural_on||neural_cache||!neural_fuse_local||!live_fuse_merge||!live_compact||!live_trace_enabled||!live_fn[14]||step!=live_step||live!=live_count||budget<1)return error("chunk preconditions",-1);
    int cap=0;for(const char *p=mode;*p;p++){if(*p<'0'||*p>'9'||cap>NCC_CHUNK_LIMIT)return error("chunk limit must be 1..64",-1);cap=cap*10+*p-'0';}if(cap<1||cap>NCC_CHUNK_LIMIT)return error("chunk limit must be 1..64",-1);if(cap>budget)cap=budget;
    int next=live_cur==5?6:5,nt=live_tail_cur==22?23:22;
    NccChunkJob job={live_buf[0],live_buf[1],live_buf[2],live_buf[3],live_buf[4],live_buf[25],live_buf[26],live_buf[27],live_buf[live_cur],live_buf[next],live_tail_enabled?live_buf[live_tail_cur]:0,live_tail_enabled?live_buf[nt]:0,live_buf[12],live_buf[13],live_buf[14],live_buf[18],live_len,live_width,live,step,cap,live_chart_mode,live_chart_ns,live_chart_w,live_scope_on,neural_layout,best,penalty};
#ifndef NCC_STAGE0_HOST
    if(chunk_capture(&job))return error("chunk capture",-1);
#endif
    NccChunkResult r;int one=1;
    if(live_put(34,&job,sizeof job)||live_reserve(35,sizeof r))return 1;
    void *args[]={&live_buf[34],&live_buf[35],&one};
    int narrow=live_width<=4&&!getenv("NCC_CHUNK_GENERIC8");
    if(live_launch_blocks(narrow?16:live_width<=8?14:17,1,narrow?128:live_width<=8?256:512,args)||live_get(35,&r,sizeof r))return 1;
    live_pending=0;chunk_calls++;
    if(r.status<0||r.status>2||r.advanced<0||r.advanced>cap||r.live<1||r.live>live_width||r.max_live<r.live||r.max_live>live_width||r.furthest<0||r.furthest>live_len||(!r.status&&r.advanced!=cap)||(r.status&&r.advanced>=cap))return error("chunk result",-1);
    chunk_misses+=r.misses;chunk_advanced+=r.advanced;chunk_stops+=r.status!=0;
    /* Neural stats are maintained separately for chunk and legacy kernels.
     * Count committed steps in legacy totals for the audit route contract. */
    neural_steps+=r.advanced;fused_local_steps+=r.advanced;fused_merge_steps+=r.advanced;live_packet_steps+=r.advanced;
    if(r.advanced){
        if(r.advanced%2){live_cur=next;if(live_tail_enabled)live_tail_cur=nt;}
        live_step+=r.advanced;live_count=r.live;live_packet_prepared=0;live_packet_ready=1;
        memcpy(live_packet_host+sizeof(int),r.meta,(size_t)r.live*NCC_LIVE_META_BYTES);
    }
    *advanced=r.advanced;*next_count=r.live;*stop=r.status;*furthest=r.furthest;*max_live=r.max_live;return 0;
}
/* Live independent function group: distinct inputs, one CUDA context,
 * private beams/history, shared immutable grammar/weights/table. The caller
 * must verify CST/scope and retry rejected first attempts via the old path. */
/* Device arenas 36..38 persist across groups. The packed input slab
 * contains every job's initial data; ping-pong/history need no initialization
 * beyond committed rows. Only descriptors and results cross the boundary. */
#define FIRST_WIDTH 4
int ncc_live_batch_first(const unsigned char *g,const float *weights,const float *table,NccFirstInput *in,int n,int cap){
    if(n<2||n>NCC_FIRST_BATCH_MAX||cap<1||cap>64||live_init()||ncc_live_end()||!live_fn[15])return 1;
    /* FIRST_WIDTH is a compile-time ABI constant. */
    uint32_t negbits=0xff800000u;float neginf;memcpy(&neginf,&negbits,4);
    int root[900];memset(root,0,sizeof root);root[3]=588; /* frozen BSTART at Beam.prev */
    neural_layout=getenv("NCC_LIVE_TRANSPOSE")!=NULL;
    if(live_upload_grammar(g)||live_upload_transition(weights,table))return 1;
    size_t offsets[NCC_FIRST_BATCH_MAX][8],sizes[NCC_FIRST_BATCH_MAX][8],input_bytes=0,arena_bytes;
    for(int i=0;i<n;i++){
        in[i].steps=0;if(in[i].len<1||in[i].len>4095)return 1;
        size_t z=(size_t)in[i].len+1;size_t *b=sizes[i];
        b[0]=z*8;b[1]=z*8;b[2]=z*72;b[3]=z*8;b[4]=z*96*4;b[5]=FIRST_WIDTH*NCC_LIVE_BEAM_BYTES;b[6]=b[5];b[7]=(12*z+64)*FIRST_WIDTH*12;
        for(int k=0;k<6;k++){offsets[i][k]=input_bytes;input_bytes+=b[k];}
    }
    arena_bytes=input_bytes;
    for(int i=0;i<n;i++)for(int k=6;k<8;k++){offsets[i][k]=arena_bytes;arena_bytes+=sizes[i][k];}
    unsigned char *blob=malloc(input_bytes);if(!blob)return 1;memset(blob,0,input_bytes);
    for(int i=0;i<n;i++){
        memcpy(blob+offsets[i][0],in[i].tokens,sizes[i][0]);
        memcpy(blob+offsets[i][1],in[i].lex,sizes[i][1]);
        memcpy(blob+offsets[i][2],in[i].counts,sizes[i][2]);
        memcpy(blob+offsets[i][3],in[i].spine,sizes[i][3]);
        memcpy(blob+offsets[i][4],in[i].features,sizes[i][4]);
        memcpy(blob+offsets[i][5],root,sizeof root);
    }
    int upload_bad=live_reserve(36,arena_bytes)||live_put(36,blob,input_bytes);free(blob);if(upload_bad)return 1;
    NccChunkJob jobs[NCC_FIRST_BATCH_MAX];
    NccChunkJob packed[NCC_FIRST_BATCH_MAX];
    NccFirstState states[NCC_FIRST_BATCH_MAX];
    NccFirstState st[NCC_FIRST_BATCH_MAX];
    NccChunkResult result[NCC_FIRST_BATCH_MAX];
    /* ABI sizes are checked by live_chunk.h, including by the native planner. */
    unsigned char up[6016];
    unsigned char down[15488];
    int index[NCC_FIRST_BATCH_MAX],finished[NCC_FIRST_BATCH_MAX]={0},pending=n,launches=0,multi=0,steps=0;
    for(int i=0;i<n;i++){
        DP b[8];for(int k=0;k<8;k++)b[k]=live_buf[36]+offsets[i][k];
        NccChunkJob j={live_buf[0],b[0],b[1],b[2],b[3],b[4],live_buf[26],live_buf[27],b[5],b[6],0,0,0,0,0,b[7],in[i].len,FIRST_WIDTH,1,0,cap,0,0,0,0,neural_layout,neginf,2};
        memcpy(jobs+i,&j,sizeof j);NccFirstState a={neginf,-1,-1};memcpy(states+i,&a,sizeof a);
    }
    while(pending){
        int count=0;
        for(int i=0;i<n;i++)if(!finished[i]){NccChunkJob *j=jobs+i;int remaining=12*(j->len+1)+64-j->step;j->cap=remaining<cap?remaining:cap;if(j->cap<1)return 1;memcpy(packed+count,j,sizeof *j);memcpy(st+count,states+i,sizeof(NccFirstState));index[count++]=i;}
        if(count!=pending)return 1;
        size_t descbytes=(size_t)count*sizeof(NccChunkJob),statebytes=(size_t)count*sizeof(NccFirstState),resultbytes=(size_t)count*sizeof(NccChunkResult);
        memcpy(up,packed,descbytes);memcpy(up+descbytes,st,statebytes);
        if(live_put(37,up,descbytes+statebytes)||live_reserve(38,resultbytes+statebytes))return 1;
        DP first_in=live_buf[37]+descbytes,first_out=live_buf[38]+resultbytes;
        void *args[]={&live_buf[37],&live_buf[38],&count,&first_in,&first_out};
        if(live_launch_blocks(15,count,128,args)||live_get(38,down,resultbytes+statebytes))return 1;
        memcpy(result,down,resultbytes);memcpy(st,down+resultbytes,statebytes);
        launches++;multi+=count>1;
        for(int q=0;q<count;q++){
            int i=index[q];NccChunkJob *j=jobs+i;NccChunkResult *r=result+q;
            if(r->status<0||r->status==1||r->status>2||r->advanced<0||r->advanced>j->cap||r->live<1||r->live>FIRST_WIDTH||(!r->status&&r->advanced!=j->cap)||(r->status&&r->advanced>=j->cap))return error("first batch result",-1);
            if(r->advanced%2){uint64_t tmp=j->beam0;j->beam0=j->beam1;j->beam1=tmp;}
            j->step+=r->advanced;j->live=r->live;j->best=st[q].best;memcpy(states+i,st+q,sizeof(NccFirstState));steps+=r->advanced;
            if(r->status||j->step>=12*(j->len+1)+64){finished[i]=1;pending--;}
        }
    }
    for(int i=0;i<n;i++){
        int step=states[i].beststep,parent=states[i].bestparent,status=0;
        if(step<0)continue;
        if(step>jobs[i].step||parent<0||parent>=FIRST_WIDTH)return 1;
        size_t bytes=(size_t)step*8;
        if(step){
            if(live_reserve(19,2*bytes)||live_reserve(20,sizeof(int)))return 1;
            void *args[]={&jobs[i].history,&live_buf[19],&live_buf[20],&step,&parent,&jobs[i].width,&jobs[i].len};
            if(live_launch(9,256,args)||live_get(20,&status,sizeof status)||status||d2h(in[i].actions,live_buf[19],bytes)||d2h(in[i].positions,live_buf[19]+bytes,bytes))return 1;
        }else if(parent!=0)return 1;
        in[i].actions[step]=1;in[i].positions[step]=in[i].len;in[i].steps=step+1;
    }
    if(getenv("NCC_LIVE_DIAG"))fprintf(stderr,"live first batch jobs=%d launches=%d multi=%d advanced=%d arena_bytes=%llu\n",n,launches,multi,steps,(unsigned long long)arena_bytes);
    return 0;
}
#undef FIRST_WIDTH
int ncc_live_neural_step(int live,float best){
    if(!neural_on||live!=live_count)return 1;
    if(neural_fuse_local){neural_best=best;neural_steps++;return 0;}
    void *args[]={&live_buf[0],&live_buf[live_cur],&live_buf[25],&live_buf[26],&live_buf[27],&live_buf[28],&live_buf[29],&live_buf[30],&live_buf[7],&live_buf[8],&live_buf[31],&live_buf[32],&live,&live_len,&best,&neural_cache};
    if(live_launch(10,(size_t)live*256,args))return 1;
    if(neural_cache){void *pub[]={&live_buf[28],&live_buf[29],&live_buf[30],&live_buf[7],&live_buf[8],&live_buf[31],&live};if(live_launch(11,(size_t)live*256,pub))return 1;}
    neural_steps++;return 0;
}
int ncc_live_neural_report(void){
    if(!neural_on)return 0;int stats[2];if(live_get(32,stats,sizeof stats))return 1;
    fprintf(stderr,"live neural steps=%d hits=%d misses=%d\n",neural_steps,stats[0],stats[1]+chunk_misses);return 0;
}
static int live_fused_local(int live,int step,int chart,float penalty,int k,DP tail){
    void *args[]={&live_buf[0],&live_buf[live_cur],&live_buf[25],&live_buf[26],&live_buf[27],&live_buf[28],&live_buf[29],&live_buf[30],&live_buf[7],&live_buf[8],&live_buf[31],&live_buf[32],&live,&live_len,&neural_best,&live_buf[1],&live_buf[2],&live_buf[3],&live_buf[4],&live_buf[10],&live_buf[11],&step,&penalty,&k,&chart,&live_buf[12],&live_buf[13],&live_buf[14],&live_scope_on,&tail,&live_chart_ns,&live_chart_w,&live_tail_enabled,&neural_layout};
    if(live_launch(12,(size_t)live*256,args))return 1;fused_local_steps++;return 0;
}
static int live_fused_merge_advance(int live,int k,int step){
    int next=live_cur==5?6:5,next_tail=live_tail_cur==22?23:22;
    DP history=live_trace_enabled?live_buf[18]:0,meta=live_buf[17]+sizeof(int);
    DP tail_cur=live_tail_enabled?live_buf[live_tail_cur]:0,tail_next=live_tail_enabled?live_buf[next_tail]:0;
    DP tail_top=live_tail_enabled&&getenv("NCC_LIVE_SHADOW")?live_buf[24]:0;
    void *args[]={&live_buf[0],&live_buf[live_cur],&live_buf[10],&live_buf[11],&live_buf[16],&live_buf[17],&live,&k,&live_width,&live_len,&live_buf[1],&live_buf[2],&live_buf[next],&history,&step,&meta,&tail_cur,&tail_next,&tail_top,&live_buf[12],&live_buf[13],&live_chart_mode,&live_chart_ns,&live_chart_w};
    if(live_launch(13,256,args))return 1;fused_merge_steps++;return 0;
}
int ncc_live_score(const float *z,const int *active,int live,int step,int chart,float penalty,void *out,int *counts,float *normalized,const void *tails,void *selected,int *selected_n){
    if(!live_module||live!=live_count||step!=live_step||step>=live_budget||chart<0||chart>4||live<1||live>live_width)return 1;
    size_t rows=(size_t)live*LIVE_BG;int k=live_width<LIVE_BG?live_width:LIVE_BG;
    DP active_device;
    if(neural_on){if(z||active)return 1;active_device=live_buf[8];}
    else if(live_packet){
        size_t zbytes=(size_t)live*LIVE_BK*sizeof(float),abytes=(size_t)live*sizeof(int);
        if(!live_input_host){live_input_host=malloc((size_t)512*(LIVE_BK*sizeof(float)+sizeof(int)));if(!live_input_host)return 1;}
        memcpy(live_input_host,z,zbytes);memcpy(live_input_host+zbytes,active,abytes);
        if(live_put(7,live_input_host,zbytes+abytes))return 1;
        active_device=live_buf[7]+zbytes;
    }else{
        if(live_put(7,z,(size_t)live*LIVE_BK*4)||live_put(8,active,(size_t)live*4))return 1;
        active_device=live_buf[8];
    }
    int norm=!neural_on&&getenv("NCC_DETERMINISTIC_NORM")!=NULL;
    int local_ready=0;
    *selected_n=-1;
    if(chart&&live_chart_mode==chart){
        if(chart==4)k=live_width;
        if((!live_tail_enabled&&live_put(15,tails,(size_t)live*25*8))||live_reserve(10,(size_t)live*k*NCC_LIVE_CAND_BYTES)||live_reserve(11,(size_t)live*4))return 1;
        if(live_tail_enabled&&getenv("NCC_LIVE_SHADOW")){
            size_t bytes=(size_t)live*25*8;
            if(!tails||!live_tail_shadow||live_finish()||live_get(24,live_tail_shadow,bytes)||memcmp(tails,live_tail_shadow,bytes))return error("resident suffix shadow mismatch",-1);
        }
        DP tail=live_buf[live_tail_enabled?live_tail_cur:15];
        void *args[]={&live_buf[0],&live_buf[live_cur],&live_buf[1],&live_buf[2],&live_buf[3],&live_buf[4],&live_buf[7],&active_device,&live_buf[10],&live_buf[11],&live_len,&live,&step,&penalty,&k,&norm,&chart,&live_buf[12],&live_buf[13],&live_buf[14],&live_scope_on,&tail,&live_chart_ns,&live_chart_w,&live_tail_enabled};
        if(neural_on&&neural_fuse_local){if(live_fused_local(live,step,chart,penalty,k,tail))return 1;}
        else if(live_launch(6,(size_t)live*256,args))return 1;local_ready=1;
    }else if(chart){
        if(neural_on&&neural_fuse_local)return error("local fusion requires device chart",-1);
        if(live_reserve(9,rows*NCC_LIVE_CAND_BYTES))return 1;
        if(norm){void *normargs[]={&live_buf[7],&active_device,&live};if(live_launch(4,live,normargs))return 1;}
        void *args[]={&live_buf[0],&live_buf[live_cur],&live_buf[1],&live_buf[2],&live_buf[3],&live_buf[4],&live_buf[7],&active_device,&live_buf[9],&live_len,&live,&step,&chart,&penalty};
        if(live_launch(0,rows,args)||live_finish()||live_get(9,out,rows*NCC_LIVE_CAND_BYTES))return 1;
    }else{
        if(live_reserve(10,(size_t)live*k*NCC_LIVE_CAND_BYTES)||live_reserve(11,(size_t)live*4))return 1;
        void *args[]={&live_buf[0],&live_buf[live_cur],&live_buf[1],&live_buf[2],&live_buf[3],&live_buf[4],&live_buf[7],&active_device,&live_buf[10],&live_buf[11],&live_len,&live,&step,&penalty,&k,&norm};
        if(neural_on&&neural_fuse_local){if(live_fused_local(live,step,0,penalty,k,0))return 1;}
        else if(live_launch(5,(size_t)live*256,args))return 1;local_ready=1;
    }
    if(local_ready){
        if(getenv("NCC_LIVE_GLOBAL")){
            size_t packet_bytes=sizeof(int)+(live_packet?(size_t)live_width*NCC_LIVE_META_BYTES:0);
            if(live_reserve(16,(size_t)live_width*NCC_LIVE_CAND_BYTES)||live_reserve(17,packet_bytes))return 1;
            void *args[]={&live_buf[live_cur],&live_buf[10],&live_buf[11],&live_buf[16],&live_buf[17],&live,&k,&live_width,&live_len};
            if(live_fuse_merge){if(live_fused_merge_advance(live,k,step))return 1;}
            else if(live_launch(7,256,args))return 1;
            if(live_packet){
                /* Same default stream orders merge -> advance -> blocking download.
                 * Neither a terminal nor an empty result may advance history. */
                if((!live_fuse_merge&&live_advance_enqueue(live_width,step,live_buf[17],live_buf[17]+sizeof(int)))||live_get(17,live_packet_host,packet_bytes))return 1;
                memcpy(selected_n,live_packet_host,sizeof(int));
                live_packet_prepared=*selected_n>0;
                if(live_packet_prepared)live_packet_steps++;
            }else if(live_finish()||live_get(17,selected_n,sizeof(int)))return 1;
            if(*selected_n< -1||*selected_n>live_width)return 1;
            if(*selected_n>0&&(!live_compact||getenv("NCC_LIVE_SHADOW"))&&live_get(16,selected,(size_t)*selected_n*NCC_LIVE_CAND_BYTES))return 1;
        }else if(live_finish())return 1;
        if(*selected_n<0||getenv("NCC_LIVE_SHADOW")){
            if(live_get(10,out,(size_t)live*k*NCC_LIVE_CAND_BYTES)||live_get(11,counts,(size_t)live*4))return 1;
        }
    }
    if((norm||neural_on)&&normalized&&live_get(7,normalized,(size_t)live*LIVE_BK*4))return 1;
    live_pending=0;return 0;
}
static int live_advance_enqueue(int n,int step,DP result,DP meta){
    int next=live_cur==5?6:5;
    DP history=live_trace_enabled?live_buf[18]:0;
    int next_tail=live_tail_cur==22?23:22;
    DP tail_cur=live_tail_enabled?live_buf[live_tail_cur]:0,tail_next=live_tail_enabled?live_buf[next_tail]:0;
    DP tail_top=live_tail_enabled&&getenv("NCC_LIVE_SHADOW")?live_buf[24]:0;
    void *args[]={&live_buf[0],&live_buf[live_cur],&live_buf[16],&live_buf[1],&live_buf[2],&live_buf[next],&n,&history,&step,&live_width,&meta,&tail_cur,&tail_next,&tail_top,&live_buf[12],&live_buf[13],&live_chart_mode,&live_chart_ns,&live_chart_w,&live_len,&result};
    return live_launch(8,n,args);
}
int ncc_live_advance(const void *selected,int n,int step,void *shadow,int on_device){
    if(!live_module||step!=live_step||n<1||n>live_width||step>=live_budget)return 1;
    int prepared=on_device&&live_packet_prepared;
    if(!prepared){
        if(!on_device&&live_put(16,selected,(size_t)n*NCC_LIVE_CAND_BYTES))return 1;
        if(live_advance_enqueue(n,step,0,live_compact?live_buf[21]:0))return 1;
        live_pending=1;
    }
    live_packet_prepared=0;live_packet_ready=prepared;
    live_cur=live_cur==5?6:5;if(live_tail_enabled)live_tail_cur=live_tail_cur==22?23:22;live_count=n;live_step++;
    if(shadow){if(ncc_live_end())return 1;return live_get(live_cur,shadow,(size_t)n*NCC_LIVE_BEAM_BYTES);}return 0;
}
int ncc_live_metadata(NccLiveMeta *out,int n){
    if(!live_compact||n!=live_count||n<1)return 1;
    if(live_packet_ready){memcpy(out,live_packet_host+sizeof(int),(size_t)n*NCC_LIVE_META_BYTES);live_packet_ready=0;return 0;}
    if(ncc_live_end())return 1;
    return live_get(21,out,(size_t)n*NCC_LIVE_META_BYTES);
}
int ncc_live_trace(int step,int parent,int64_t *actions,int64_t *positions){
    if(!live_trace_enabled||step<0||step>live_step||parent<0||parent>=live_width)return 1;
    if(!step)return parent!=0;
    size_t bytes=(size_t)step*8;
    if(live_reserve(19,2*bytes)||live_reserve(20,sizeof(int)))return 1;
    void *args[]={&live_buf[18],&live_buf[19],&live_buf[20],&step,&parent,&live_width,&live_len};
    int status=1;
    if(live_launch(9,256,args)||live_finish()||live_get(20,&status,sizeof(int))||status)return 1;
    if(d2h(actions,live_buf[19],bytes)||d2h(positions,live_buf[19]+bytes,bytes))return 1;
    live_pending=0;return 0;
}
int ncc_cuda_lut_pair(const float*x,const float*w1,const float*b1,const float*w2,const float*b2,const float*table,float*y,int r,int ni,int nh,int no){
    size_t nx,mid,ny,nw1,nw2;
    if(r<1||ni<1||nh<1||no<1||!y||count(r,ni,&nx)||count(r,nh,&mid)||count(r,no,&ny)||count(ni,nh,&nw1)||count(nh,no,&nw2)||live_init())return 1;
    DP a,b,c,e,t;
    if(upload(0,x,nx*4)||reserve(3,mid*4)||reserve(7,ny*4)||weight_upload(1,w1,nw1*4,&a)||weight_upload(2,b1,(size_t)nh*4,&b)||weight_upload(4,w2,nw2*4,&c)||weight_upload(5,b2,(size_t)no*4,&e)||weight_upload(6,table,8193*4,&t))return 1;
    void *args[]={&buffers[0],&a,&b,&t,&buffers[3],&r,&ni,&nh};
    if(live_launch(3,mid,args)||linear_enqueue_kind(0,buffers[3],c,e,buffers[7],r,nh,no))return 1;
    return live_finish()||download(7,y,ny*4);
}
