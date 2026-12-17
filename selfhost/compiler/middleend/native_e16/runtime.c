#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#define CALL __stdcall
static void *library_open(const char *p){return (void*)LoadLibraryA(p?p:"nvcuda.dll");}
static void *library_symbol(void *h,const char *n){return (void*)GetProcAddress((HMODULE)h,n);}
static void library_close(void *h){FreeLibrary((HMODULE)h);}
#else
#include <dlfcn.h>
#define CALL
static void *library_open(const char *p){return dlopen(p?p:"libcuda.so.1",RTLD_NOW|RTLD_LOCAL);}
static void *library_symbol(void *h,const char *n){return dlsym(h,n);}
static void library_close(void *h){dlclose(h);}
#endif
typedef uint64_t DP;
struct E16Cuda{
 int (CALL *cooperative)(void*,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,void*,void**);
 void *agenda[3];
 unsigned blocks[3];

 E2Runtime api;void *lib,*context,**modules;size_t nm,nf,fcap;
 struct {char name[96];void *function;} *functions;
 /* Fixed open-addressed index, at most 8192 entries / 16384 slots.
  * Store index+1, not pointers into reallocatable storage. */
 unsigned short function_index[16384];
 E16Stats stats;
 /* Pool is opt-in for owned contexts only; no reuse before a successful
  * context synchronization. Only exact sizes; cached bytes are bounded. */
 struct PoolBlock {DP ptr;size_t size;unsigned state;} *pool;
 size_t pool_len,pool_bytes,pool_limit;
 int (CALL *init)(unsigned);int (CALL *get)(int*,int);int (CALL *create)(void**,unsigned,int);int (CALL *destroy)(void*);int owned;int (CALL *upload)(DP,const void*,size_t);int (CALL *download)(void*,DP,size_t);int (CALL *current)(void**);int (CALL *alloc)(DP*,size_t);int (CALL *release)(DP);int (CALL *copy)(DP,DP,size_t);int (CALL *sync)(void);
 int (CALL *load)(void**,const char*);int (CALL *unload)(void*);int (CALL *function)(void**,void*,const char*);
 void *stream;int capturing;
 /* D5.12 lane runtimes borrow the parent's CUDA context and modules.
  * Each owns its nonblocking stream, scratch pool and function cache. */
 void *lane_stream;
 E16Cuda *lanes[8];unsigned lane_limit,lane_busy;int lane_poisoned;unsigned long long graph_nodes;
 int (CALL *stream_create)(void**,unsigned);int (CALL *stream_destroy)(void*);int (CALL *begin_capture)(void*,int);int (CALL *end_capture)(void*,void**);int (CALL *instantiate)(void**,void*,unsigned long long);int (CALL *destroy_graph)(void*);int (CALL *destroy_exec)(void*);int (CALL *graph_launch)(void*,void*);int (CALL *stream_sync)(void*);int (CALL *copy_async)(DP,DP,size_t,void*);
 int (CALL *launch)(void*,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,void*,void**,void**);
};
static int same_context(E16Cuda *c){void *ctx=0;int rc=c->current(&ctx);return rc?rc:ctx!=c->context?201:0;}
static int driver_release(E16Cuda*c,DP d){int rc=c->release(d);if(!rc)c->stats.driver_releases++;return rc;}
static int pool_flush(E16Cuda*c){int rc=0;for(size_t i=0;i<c->pool_len;i++){struct PoolBlock*b=c->pool+i;if(b->state>=2){int e=driver_release(c,b->ptr);if(!e){c->pool_bytes-=b->size;b->state=0;}else if(!rc)rc=e;}}return rc;}
static int sync(void*u){E16Cuda*c=u;if(c->capturing)return 900;int rc=same_context(c);if(!rc){rc=c->lane_stream?c->stream_sync(c->lane_stream):c->sync();if(!rc){c->stats.syncs++;for(size_t i=0;i<c->pool_len;i++)if(c->pool[i].state==2)c->pool[i].state=3;}}return rc;}
int e16_cuda_enable_pool(E16Cuda*c,size_t bytes){if(!c||(!c->owned&&!c->lane_stream)||!bytes||bytes>256u*1024u*1024u||c->pool)return 1;int rc=same_context(c);if(rc)return rc;c->pool=calloc(8192,sizeof *c->pool);if(!c->pool)return 2;c->pool_limit=bytes;return 0;}
static int allocate(void *u,void **out,size_t n){E16Cuda*c=u;if(c->capturing)return 900;DP d=0;int rc=same_context(c);if(rc)return rc;size_t slot=8192;
 if(c->pool&&n<=c->pool_limit){for(size_t i=0;i<c->pool_len;i++){struct PoolBlock*b=c->pool+i;if(b->state==3&&b->size==n){d=b->ptr;b->state=1;c->pool_bytes-=n;c->stats.pool_hits++;goto success;}if(!b->state&&slot==8192)slot=i;}if(slot==8192&&c->pool_len<8192)slot=c->pool_len;}
 rc=c->alloc(&d,n);if(rc==2&&c->pool_bytes){rc=sync(c);if(!rc)rc=pool_flush(c);if(!rc)rc=c->alloc(&d,n);}if(rc)return rc;c->stats.driver_allocations++;
 if(slot<8192){c->pool[slot]=(struct PoolBlock){d,n,1};if(slot==c->pool_len)c->pool_len++;}
 success:*out=(void*)(uintptr_t)d;c->stats.allocations++;c->stats.allocated_bytes+=n;return 0;
}
static int release(void*u,void*p){E16Cuda*c=u;if(c->capturing)return 900;int rc=same_context(c);if(rc)return rc;DP d=(DP)(uintptr_t)p;
 for(size_t i=0;i<c->pool_len;i++){struct PoolBlock*b=c->pool+i;if(!b->state||b->ptr!=d)continue;if(b->state!=1)return 1;if(b->size<=c->pool_limit-c->pool_bytes){b->state=2;c->pool_bytes+=b->size;c->stats.releases++;return 0;}rc=driver_release(c,d);if(!rc){b->state=0;c->stats.releases++;}return rc;}
 rc=driver_release(c,d);if(!rc)c->stats.releases++;return rc;
}
static int copy(void*u,void*d,const void*s,size_t n){E16Cuda*c=u;int rc=same_context(c);if(!rc){rc=(c->capturing||c->lane_stream)?c->copy_async((DP)(uintptr_t)d,(DP)(uintptr_t)s,n,c->lane_stream?c->lane_stream:c->stream):c->copy((DP)(uintptr_t)d,(DP)(uintptr_t)s,n);if(!rc){c->stats.d2d_calls++;c->stats.d2d_bytes+=n;}}return rc;}
static unsigned name_slot(const char*name){uint32_t h=2166136261u;for(;*name;name++)h=(h^(unsigned char)*name)*16777619u;return h&16383u;}
static int resolve(E16Cuda*c,const char*name,void**out){
 if(!c||!name||!out||!*name||strlen(name)>=96)return 1;int guard=same_context(c);if(guard)return guard;
 unsigned slot=name_slot(name);
 while(c->function_index[slot]){size_t i=c->function_index[slot]-1u;c->stats.lookup_probes++;if(!strcmp(name,c->functions[i].name)){*out=c->functions[i].function;return 0;}slot=(slot+1)&16383u;}
 c->stats.lookup_probes++;if(c->capturing)return 900;
 if(c->nf==c->fcap){size_t cap=c->fcap?c->fcap*2:256;if(cap>8192)return 1;void*p=realloc(c->functions,cap*sizeof *c->functions);if(!p)return 2;c->functions=p;c->fcap=cap;}
 void*f=0;int rc=500;for(size_t i=0;i<c->nm;i++){rc=c->function(&f,c->modules[i],name);if(!rc)break;if(rc!=500)return rc;}if(rc)return rc;
 strcpy(c->functions[c->nf].name,name);c->functions[c->nf].function=f;c->function_index[slot]=(unsigned short)(++c->nf);c->stats.cache_misses++;*out=f;return 0;
}
int e16_cuda_resolve(E16Cuda*c,const char*name){void*f=0;return resolve(c,name,&f);}
static int launch(void*u,const char*name,unsigned n,unsigned b,void**args){
 E16Cuda*c=u;if(!n||!b||!args||n>2147483647u||b>65535)return 1;void*f=0;int rc=resolve(c,name,&f);if(rc)return rc;
 if(c->api.cooperative) for(int i=0;i<3;i++) if(f==c->agenda[i]){
  if(b!=1||c->capturing)return 1;
  rc=c->cooperative(f,c->blocks[i],1,1,128,1,1,0,c->lane_stream,args);
  if(!rc)c->stats.launches++;
  return rc;
 }
 rc=c->launch(f,(n+127)/128,b,1,128,1,1,0,c->lane_stream?c->lane_stream:(c->capturing?c->stream:0),args,0);if(!rc){c->stats.launches++;if(c->capturing)c->graph_nodes++;}return rc;
}
#define LOAD(member,name) do {void *sym=library_symbol(c->lib,name);if(!sym){rc=500;goto fail;}memcpy(&c->member,&sym,sizeof sym);}while(0)
int e16_cuda_enable_agendas(E16Cuda*c){
 int (CALL *device)(int*);
 int (CALL *attribute)(int*,int,int);
 int (CALL *occupancy)(int*,void*,int,size_t);
 int rc=0,dev=0,sm=0,supported=0;
 if(!c||c->stream||c->api.cooperative)return 1;
 rc=same_context(c);if(rc)return rc;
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
static int read_capacity(void*u,E2I*out,const E2I*dev){int rc=sync(u);return rc?rc:e16_cuda_download((E16Cuda*)u,out,dev,sizeof *out);}
static int read_bytes(void*u,void*out,const void*dev,size_t n){int rc=sync(u);return rc?rc:e16_cuda_download((E16Cuda*)u,out,dev,n);}
int e16_cuda_open(E16Cuda **out,const char*const*paths,size_t count,const char*override,int device){
 if(!out||!paths||!count||count>1024||sizeof(void*)!=8)return 1;*out=0;E16Cuda*c=calloc(1,sizeof *c);if(!c)return 2;int rc=1;c->modules=calloc(count,sizeof(void*));if(!c->modules){free(c);return 2;}c->lib=library_open(override);if(!c->lib)goto fail;
 LOAD(init,"cuInit");LOAD(current,"cuCtxGetCurrent");LOAD(upload,"cuMemcpyHtoD_v2");LOAD(download,"cuMemcpyDtoH_v2");if(device>=0){LOAD(get,"cuDeviceGet");LOAD(create,"cuCtxCreate_v2");LOAD(destroy,"cuCtxDestroy_v2");}LOAD(alloc,"cuMemAlloc_v2");LOAD(release,"cuMemFree_v2");LOAD(copy,"cuMemcpyDtoD_v2");LOAD(sync,"cuCtxSynchronize");LOAD(load,"cuModuleLoad");LOAD(unload,"cuModuleUnload");LOAD(function,"cuModuleGetFunction");LOAD(launch,"cuLaunchKernel");
 rc=c->init(0);if(rc)goto fail;rc=c->current(&c->context);if(rc)goto fail;if(device>=0){if(c->context){rc=201;goto fail;}int dev=0;rc=c->get(&dev,device);if(rc)goto fail;rc=c->create(&c->context,0,dev);if(rc)goto fail;c->owned=1;}if(!c->context){rc=201;goto fail;}
 for(size_t i=0;i<count;i++){rc=c->load(&c->modules[c->nm],paths[i]);if(rc)goto fail;c->nm++;}
 c->api.user=c;c->api.alloc=allocate;c->api.release=release;c->api.copy=copy;c->api.launch=launch;c->api.sync=sync;c->api.read_capacity=read_capacity;c->api.read_bytes=read_bytes;*out=c;return 0;
fail:while(c->nm)c->unload(c->modules[--c->nm]);if(c->owned)c->destroy(c->context);if(c->lib)library_close(c->lib);free(c->pool);free(c->functions);free(c->modules);free(c);return rc;
}
const E2Runtime *e16_cuda_runtime(E16Cuda*c){return c?&c->api:0;}
int e16_cuda_enable_graphs(E16Cuda*c){if(!c||!c->owned||c->stream||c->api.cooperative||c->lane_limit||c->lane_stream)return 1;int rc=same_context(c);if(rc)return rc;
 LOAD(stream_create,"cuStreamCreate");LOAD(stream_destroy,"cuStreamDestroy_v2");LOAD(begin_capture,"cuStreamBeginCapture_v2");LOAD(end_capture,"cuStreamEndCapture");LOAD(instantiate,"cuGraphInstantiateWithFlags");LOAD(destroy_graph,"cuGraphDestroy");LOAD(destroy_exec,"cuGraphExecDestroy");LOAD(graph_launch,"cuGraphLaunch");LOAD(stream_sync,"cuStreamSynchronize");LOAD(copy_async,"cuMemcpyDtoDAsync_v2");return c->stream_create(&c->stream,0);
fail:return rc;}
static E16Cuda* graph_context(const E2Runtime*rt){return rt&&rt->launch==launch&&rt->alloc==allocate?(E16Cuda*)rt->user:0;}
int e16_graph_enabled(const E2Runtime*rt){E16Cuda*c=graph_context(rt);return c&&c->stream;}
int e16_graph_begin(const E2Runtime*rt){E16Cuda*c=graph_context(rt);if(!c||!c->stream||c->capturing)return 1;int rc=sync(c);if(!rc)rc=c->begin_capture(c->stream,1);if(!rc){c->capturing=1;c->graph_nodes=0;}return rc;}
int e16_graph_abort(const E2Runtime*rt){E16Cuda*c=graph_context(rt);if(!c||!c->capturing)return 0;void*g=0;int rc=c->end_capture(c->stream,&g);c->capturing=0;if(g){int x=c->destroy_graph(g);if(!rc)rc=x;}return rc;}
int e16_graph_end(const E2Runtime*rt,void**out){E16Cuda*c=graph_context(rt);if(!c||!c->capturing||!out)return 1;void*g=0;*out=0;int rc=c->end_capture(c->stream,&g);c->capturing=0;if(!rc&&g)rc=c->instantiate(out,g,0);else if(!rc)rc=1;if(g){int x=c->destroy_graph(g);if(!rc)rc=x;}if(!rc)c->stats.graph_captures++;return rc;}
/* The window workspace lives until graph destruction. Explicit ordering
 * across legacy and capture streams; no host tensor inspection. */
int e16_graph_replay(const E2Runtime*rt,void*exec){E16Cuda*c=graph_context(rt);if(!c||!exec||c->capturing)return 1;int rc=sync(c);if(!rc)rc=c->graph_launch(exec,c->stream);if(!rc){rc=c->stream_sync(c->stream);if(!rc){c->stats.syncs++;c->stats.graph_replays++;c->stats.graph_kernel_replays+=c->graph_nodes;}}return rc;}
int e16_graph_destroy(const E2Runtime*rt,void*exec){E16Cuda*c=graph_context(rt);if(!c||!exec)return 1;int rc=sync(c);int x=c->destroy_exec(exec);return rc?rc:x;}
/* One group may borrow the persistent lanes at a time. This is the native
 * equivalent of D512's one-input-per-lane contract. No host tensor reads.
 * The producer fence is conservative (context sync); the return fence is
 * per-stream. Future event-based fences can narrow the synchronization. */
int e16_cuda_enable_batch_lanes(E16Cuda*c,unsigned n){
 if(!c||!c->owned||c->stream||c->lane_stream||c->lane_limit||n<1||n>8)return 1;
 int rc=same_context(c);if(rc)return rc;
 LOAD(stream_create,"cuStreamCreate");LOAD(stream_destroy,"cuStreamDestroy_v2");
 LOAD(stream_sync,"cuStreamSynchronize");LOAD(copy_async,"cuMemcpyDtoDAsync_v2");
 c->lane_limit=n;return 0;
 fail:return rc;
}
static int make_lane(E16Cuda*c,unsigned j){
 E16Cuda*l=calloc(1,sizeof *l);if(!l)return 2;
 *l=*c;l->api.user=l;l->owned=0;l->lane_limit=l->lane_busy=0;l->lane_poisoned=0;
 memset(l->lanes,0,sizeof l->lanes);memset(&l->stats,0,sizeof l->stats);
 l->functions=NULL;l->nf=l->fcap=0;memset(l->function_index,0,sizeof l->function_index);
 l->pool=NULL;l->pool_len=l->pool_bytes=l->pool_limit=0;l->stream=NULL;l->lane_stream=NULL;
 l->capturing=0;l->graph_nodes=0;
 int rc=l->stream_create(&l->lane_stream,1u); /* CU_STREAM_NON_BLOCKING */
 if(!rc)rc=e16_cuda_enable_pool(l,(128u*1024u*1024u)/c->lane_limit);
 if(rc){if(l->lane_stream)l->stream_destroy(l->lane_stream);free(l->pool);free(l);return rc;}
 c->lanes[j]=l;return 0;
}
int e16_batch_begin(const E2Runtime*rt,size_t count,const E2Runtime**lane){
 if(!rt||!count||!lane)return 1;
 E16Cuda*c=graph_context(rt);
 if(!c||!c->lane_limit){for(size_t j=0;j<count;j++)lane[j]=rt;return 0;}
 if(c->lane_busy||c->lane_poisoned||count>c->lane_limit)return 1;
 int rc=sync(c);if(rc)return rc;
 for(unsigned j=0;j<count;j++){if(!c->lanes[j]&&(rc=make_lane(c,j)))return rc;
  /* New settings (cooperative/chain) must agree with the parent. */
  E16Cuda*l=c->lanes[j];l->api.chain_ssa=c->api.chain_ssa;
  l->api.cooperative=c->api.cooperative;l->cooperative=c->cooperative;
  memcpy(l->agenda,c->agenda,sizeof l->agenda);memcpy(l->blocks,c->blocks,sizeof l->blocks);
  lane[j]=&l->api;
 }
 c->lane_busy=(unsigned)count;return 0;
}
int e16_batch_wait(const E2Runtime*rt){
 E16Cuda*c=graph_context(rt);if(!c||!c->lane_limit)return 0;
 int rc=0;for(unsigned j=0;j<c->lane_busy;j++){int x=sync(c->lanes[j]);if(!rc)rc=x;}
 if(rc)c->lane_poisoned=1;return rc;
}
void e16_batch_end(const E2Runtime*rt,int failed){
 E16Cuda*c=graph_context(rt);if(!c||!c->lane_limit)return;
 if(failed)c->lane_poisoned=1;c->lane_busy=0;
}
static int close_lane(E16Cuda*l){
 if(!l)return 0;int rc=sync(l);if(!rc){int x=pool_flush(l);if(!rc)rc=x;}
 /* A live slot here means a consumer failed to release storage. The
  * parent still owns the CUDA context and will destroy it on close. */
 for(size_t j=0;j<l->pool_len;j++)if(l->pool[j].state&&!rc)rc=1;
 int x=l->stream_destroy(l->lane_stream);if(!rc)rc=x;
 free(l->pool);free(l->functions);free(l);return rc;
}
int e16_cuda_close(E16Cuda*c){if(!c)return 0;if(c->lane_busy||c->lane_stream)return 1;int rc=same_context(c);if(rc)return rc;rc=sync(c);for(unsigned j=0;j<c->lane_limit;j++){int e=close_lane(c->lanes[j]);if(!rc)rc=e;}if(c->stream){int x=c->stream_destroy(c->stream);if(!rc)rc=x;}{int r=pool_flush(c);if(!rc)rc=r;}while(c->nm){int r=c->unload(c->modules[--c->nm]);if(!rc)rc=r;}if(c->owned){int r=c->destroy(c->context);if(!rc)rc=r;}library_close(c->lib);free(c->pool);free(c->functions);free(c->modules);free(c);return rc;}

/* Only explicit file/asset input and final result retrieval call these. */
int e16_cuda_upload(E16Cuda*c,void*d,const void*s,size_t n){if(!c||c->capturing||(!d&&n)||(!s&&n))return 1;int rc=same_context(c);if(!rc){rc=c->upload((DP)(uintptr_t)d,s,n);if(!rc){c->stats.h2d_calls++;c->stats.h2d_bytes+=n;}}return rc;}
int e16_cuda_download(E16Cuda*c,void*d,const void*s,size_t n){if(!c||c->capturing||(!d&&n)||(!s&&n))return 1;int rc=same_context(c);if(!rc){rc=c->download(d,(DP)(uintptr_t)s,n);if(!rc){c->stats.d2h_calls++;c->stats.d2h_bytes+=n;}}return rc;}

int e16_cuda_stats(E16Cuda*c,E16Stats*out,int reset){
 if(!c||!out)return 1;*out=c->stats;out->pool_cached_bytes=c->pool_bytes;
 for(unsigned j=0;j<c->lane_limit;j++){E16Cuda*l=c->lanes[j];if(!l)continue;
 #define ADD(f) out->f+=l->stats.f
 ADD(allocations);ADD(allocated_bytes);ADD(releases);ADD(d2d_calls);ADD(d2d_bytes);ADD(syncs);ADD(lookup_probes);ADD(cache_misses);ADD(launches);ADD(h2d_calls);ADD(h2d_bytes);ADD(d2h_calls);ADD(d2h_bytes);ADD(driver_allocations);ADD(driver_releases);ADD(pool_hits);ADD(graph_captures);ADD(graph_replays);ADD(graph_kernel_replays);
 #undef ADD
 out->pool_cached_bytes+=l->pool_bytes;if(reset)memset(&l->stats,0,sizeof l->stats);
 }
 if(reset)memset(&c->stats,0,sizeof c->stats);return 0;
}

int e16_cuda_enable_chain_ssa(E16Cuda*c){if(!c)return 1;c->api.chain_ssa=1;return 0;}

#include "runtime/gpu/native_k5_recovery/queue_graph.inc"
