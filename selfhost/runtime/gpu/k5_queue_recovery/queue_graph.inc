/* E16 graph recording adapter. Included after the original driver runtime.
 * The host records one static tile; the device owns the cursor and condition.
 * Scratch allocation is recorded by lifetime, then reused on every iteration.
 * No memory transfer to host, host callback node, or CPU optimizer fallback. */
#ifdef NCC_K5_CUDA_GRAPH
#include <cuda.h>
#include <stdio.h>
typedef struct {void*p;size_t n;int busy;} K5Scratch;
typedef struct {CudaRuntime*c;CUgraph graph;CUgraphNode last;K5Scratch*buf;size_t n,cap;} K5Record;
static int k5_rec_alloc(void*u,void**out,size_t n){K5Record*r=u;size_t best=r->n;if(!n)return 1;
 for(size_t j=0;j<r->n;j++)if(!r->buf[j].busy&&r->buf[j].n>=n&&(best==r->n||r->buf[j].n<r->buf[best].n))best=j;
 if(best==r->n){if(r->n==r->cap){size_t cap=r->cap?r->cap*2:128;if(cap<r->cap||cap>SIZE_MAX/sizeof(K5Scratch))return 2;void*p=realloc(r->buf,cap*sizeof(K5Scratch));if(!p)return 2;r->buf=p;r->cap=cap;}void*p=0;int rc=allocate(r->c,&p,n);if(rc)return rc;r->buf[r->n++]=(K5Scratch){p,n,0};}
 r->buf[best].busy=1;*out=r->buf[best].p;return 0;
}
static int k5_rec_release(void*u,void*p){K5Record*r=u;for(size_t j=0;j<r->n;j++)if(r->buf[j].p==p&&r->buf[j].busy){r->buf[j].busy=0;return 0;}return 1;}
static int k5_rec_sync(void*u){(void)u;return 0;} /* graph edges impose ordering */
static int k5_rec_kernel(K5Record*r,CUfunction fn,unsigned n,unsigned b,unsigned threads,void**args){
 CUDA_KERNEL_NODE_PARAMS k={0};k.func=fn;k.gridDimX=(n+threads-1)/threads;k.gridDimY=b;k.gridDimZ=1;k.blockDimX=threads;k.blockDimY=k.blockDimZ=1;k.kernelParams=args;
 CUgraphNode node=0;CUresult rc=cuGraphAddKernelNode(&node,r->graph,r->last?&r->last:NULL,r->last?1:0,&k);if(!rc)r->last=node;return (int)rc;
}
static int k5_rec_launch(void*u,const char*name,unsigned n,unsigned b,void**args){K5Record*r=u;if(!n||n>2147483647u||!b||b>65535||!args)return 1;void*f=0;int rc=resolve(r->c,name,&f);if(rc)return rc;return k5_rec_kernel(r,(CUfunction)f,n,b,128,args);}
static int k5_rec_copy(void*u,void*d,const void*s,size_t n){K5Record*r=u;if(!n||d==s)return 0;
 CUDA_MEMCPY3D p={0};p.srcMemoryType=p.dstMemoryType=CU_MEMORYTYPE_DEVICE;p.srcDevice=(CUdeviceptr)(uintptr_t)s;p.dstDevice=(CUdeviceptr)(uintptr_t)d;p.srcPitch=p.dstPitch=p.WidthInBytes=n;p.Height=p.Depth=1;
 CUgraphNode node=0;CUresult rc=cuGraphAddMemcpyNode(&node,r->graph,r->last?&r->last:NULL,r->last?1:0,&p,(CUcontext)r->c->context);if(!rc)r->last=node;return (int)rc;
}
int run_cuda_queue_loop(const E2Runtime*rt,E2I*cursor,const E2I*stats,E2I capacity,E2I tile,int(*body)(const E2Runtime*,void*),void*u){
 if(!rt||rt->launch!=launch||!cursor||!stats||!body||capacity<1||tile<1)return 1;
 CudaRuntime*c=rt->user;int rc=same_context(c),launched=0;void*module=0,*gate=0;CUgraph graph=0;CUgraphExec exec=0;CUgraphConditionalHandle handle=0;K5Record r={0};r.c=c;
 if(!rc)rc=c->load(&module,"assets/ptx_cubin/native_k5_recovery/ptx/queue_control.cubin");
 if(!rc)rc=c->function(&gate,module,"ncc_k5_queue_gate");
 if(!rc)rc=(int)cuGraphCreate(&graph,0);
 if(!rc)rc=(int)cuGraphConditionalHandleCreate(&handle,graph,(CUcontext)c->context,0,CU_GRAPH_COND_ASSIGN_DEFAULT);
 r.graph=graph;int advance=0;void*args[]={&handle,&cursor,&stats,&capacity,&tile,&advance};
 if(!rc)rc=k5_rec_kernel(&r,(CUfunction)gate,1,1,1,args);
 if(!rc){CUgraphNodeParams p={0};p.type=CU_GRAPH_NODE_TYPE_CONDITIONAL;p.conditional.handle=handle;p.conditional.type=CU_GRAPH_COND_TYPE_WHILE;p.conditional.size=1;p.conditional.ctx=(CUcontext)c->context;CUgraphNode node=0;
  rc=(int)cuGraphAddNode(&node,graph,&r.last,NULL,1,&p);if(!rc){r.graph=p.conditional.phGraph_out[0];r.last=0;}}
 E2Runtime rec={0};rec.user=&r;rec.alloc=k5_rec_alloc;rec.release=k5_rec_release;rec.copy=k5_rec_copy;rec.launch=k5_rec_launch;rec.sync=k5_rec_sync;
 if(!rc)rc=body(&rec,u);
 if(!rc){advance=1;rc=k5_rec_kernel(&r,(CUfunction)gate,1,1,1,args);}
 if(!rc)rc=(int)cuGraphInstantiate(&exec,graph,0);
 if(!rc){launched=1;rc=(int)cuGraphLaunch(exec,(CUstream)0);}
 if(launched){int e=c->sync();if(!rc)rc=e;}
 if(exec){int e=(int)cuGraphExecDestroy(exec);if(!rc)rc=e;}
 if(graph){int e=(int)cuGraphDestroy(graph);if(!rc)rc=e;}
 for(size_t j=0;j<r.n;j++){int e=release(c,r.buf[j].p);if(!rc)rc=e;}free(r.buf);
 if(module){int e=c->unload(module);if(!rc)rc=e;}
 if(rc)fprintf(stderr,"K5 device queue graph failed: %d (no CPU fallback)\n",rc);return rc;
}
#else
int run_cuda_queue_loop(const E2Runtime*rt,E2I*cursor,const E2I*stats,E2I capacity,E2I tile,int(*body)(const E2Runtime*,void*),void*u){(void)rt;(void)cursor;(void)stats;(void)capacity;(void)tile;(void)body;(void)u;return 801;}
#endif
