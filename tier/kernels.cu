#define GFN static __device__
#include "body.h"
extern "C" __global__ void ncc_r20g_research_plan(E2SSA s,E2SSA d,const E2I *site,const int *fixture_approval,R20GPlan *p){if(!blockIdx.x&&!threadIdx.x)gplan(s,d,*site,*fixture_approval,p);}
extern "C" __global__ void ncc_r20g_research_write(E2SSA s,E2SSA d,const R20GPlan *p){gwrite(s,d,p,(E2I)blockIdx.x*blockDim.x+threadIdx.x);}
#include "pack.h"
extern "C" __global__ void ncc_r20g_pack_init(const R20GPlan *p,R20GPlan *q,unsigned *err){if(!blockIdx.x&&!threadIdx.x){*err=0;gpinit(p,q);}}
extern "C" __global__ void ncc_r20g_pack_maps(E2SSA s,const R20GPlan *p,R20GPlan *q){gpmap(s,p,q,(GI)blockIdx.x*blockDim.x+threadIdx.x);}
extern "C" __global__ void ncc_r20g_pack_tuples(E2SSA s,const R20GPlan *p,R20GPlan *q){gptuples(s,p,q,(GI)blockIdx.x*blockDim.x+threadIdx.x);}
extern "C" __global__ void ncc_r20g_pack_verify(E2SSA s,const R20GPlan *p,R20GPlan *q,unsigned *err){if(gpcheck(s,p,q,(GI)blockIdx.x*blockDim.x+threadIdx.x))atomicOr(err,1u);}
extern "C" __global__ void ncc_r20g_pack_commit(const R20GPlan *p,R20GPlan *q,const unsigned *err){if(!blockIdx.x&&!threadIdx.x)q->ok=p->ok&&!*err;}
#include "parallel.h"
#define LANE ((GI)blockIdx.x*blockDim.x+threadIdx.x)
extern "C" __global__ void ncc_r20g_parallel_init(E2SSA s,E2SSA d,const GI *site,const int *approval,R20GPlan *p,GParallel *w){if(!LANE)gpar_init(s,d,*site,*approval,p,w);}
extern "C" __global__ void ncc_r20g_index_init(E2SSA s,GParallel *w){if(LANE<R20G_P)gidx_init(s,w,LANE);}
extern "C" __global__ void ncc_r20g_index_order(E2SSA s,GParallel *w){if(LANE<R20G_P)gidx_order(s,w,LANE);}
extern "C" __global__ void ncc_r20g_index_blocks(E2SSA s,GParallel *w){if(LANE<R20G_P)gidx_blocks(s,w,LANE);}
extern "C" __global__ void ncc_r20g_parallel_rows(E2SSA s,const R20GPlan *p,GParallel *w){if(LANE<R20G_P)gpar_rows(s,p,w,LANE);}
extern "C" __global__ void ncc_r20g_parallel_summary(E2SSA s,const R20GPlan *p,GParallel *w){if(LANE<R20G_P)gpar_summary(s,p,w,LANE);}
extern "C" __global__ void ncc_r20g_parallel_tree(GParallel *w,GI stride){if(LANE<R20G_P/(2*stride))gpar_tree(w,stride,LANE);}
extern "C" __global__ void ncc_r20g_parallel_err_summary(GParallel *w,GI count){if(LANE<R20G_P)gpar_err_summary(w,count,LANE);}
extern "C" __global__ void ncc_r20g_parallel_reduce(E2SSA s,E2SSA d,R20GPlan *p,GParallel *w){if(!LANE)gpar_reduce(s,d,p,w);}
extern "C" __global__ void ncc_r20g_index_edges(E2SSA s,GParallel *w){if(LANE<R20G_P)gidx_edges(s,w,LANE);}
extern "C" __global__ void ncc_r20g_parallel_blocks(E2SSA s,const R20GPlan *p,GParallel *w){gpar_blocks(s,p,w,LANE);}
extern "C" __global__ void ncc_r20g_index_memphi(E2SSA s,const R20GPlan *p,GParallel *w){if(LANE<R20G_P)gidx_memphi(s,p,w,LANE);}
extern "C" __global__ void ncc_r20g_parallel_memory(E2SSA s,const R20GPlan *p,GParallel *w,GI pass){gpar_mem(s,p,w,pass,LANE);}
extern "C" __global__ void ncc_r20g_parallel_memory_verify(E2SSA s,R20GPlan *p,GParallel *w,GI passes){gpar_memory_verify(s,p,w,passes,LANE);}
extern "C" __global__ void ncc_r20g_parallel_ready(E2SSA s,R20GPlan *p,GParallel *w){if(!LANE)gpar_ready(s,p,w);}
extern "C" __global__ void ncc_r20g_parallel_fix(E2SSA s,R20GPlan *p,R20GPlan *q,GParallel *w){if(!LANE)gpar_fix(s,p,q,w);}
extern "C" __global__ void ncc_r20g_parallel_final_check(E2SSA s,const R20GPlan *q,GParallel *w){if(LANE<R20G_P)gpar_final_check(s,q,w,LANE);}
extern "C" __global__ void ncc_r20g_parallel_tuple_gate(R20GPlan *q,GParallel *w){if(!LANE)gpar_tuple_gate(q,w);}
extern "C" __global__ void ncc_r20g_parallel_tuples(E2SSA s,const R20GPlan *p,R20GPlan *q,const GParallel *w){if(LANE<R20G_P)gpar_tuples(s,p,q,w,LANE);}
extern "C" __global__ void ncc_r20g_parallel_commit(R20GPlan *q,GParallel *w){if(!LANE)gpar_commit(q,w);}
extern "C" __global__ void ncc_r20g_parallel_block_err_summary(E2SSA s,GParallel *w){if(LANE<R20G_P&&w->valid)gpar_err_summary(w,s.counts[2],LANE);}
extern "C" __global__ void ncc_r20g_parallel_pack_init(const R20GPlan *p,R20GPlan *q){if(!LANE)gpinit(p,q);}

#include "scan_pack.h"
extern "C" __global__ void ncc_r20g_scan_init(E2SSA s,const R20GPlan *p,GParallel *w){if(LANE<R20G_P)gs_init(s,p,w,LANE);}
extern "C" __global__ void ncc_r20g_scan_up(const R20GPlan *p,GParallel *w,GI step){if(LANE<R20G_P/(2*step))gs_up(p,w,step,LANE);}
extern "C" __global__ void ncc_r20g_scan_zero(const R20GPlan *p,GParallel *w){if(!LANE)gs_zero(p,w);}
extern "C" __global__ void ncc_r20g_scan_down(const R20GPlan *p,GParallel *w,GI step){if(LANE<R20G_P/(2*step))gs_down(p,w,step,LANE);}
extern "C" __global__ void ncc_r20g_scan_map(E2SSA s,const R20GPlan *p,R20GPlan *q,const GParallel *w){if(LANE<R20G_P)gs_map(s,p,q,w,LANE);}
extern "C" __global__ void ncc_r20g_scan_tuples(E2SSA s,const R20GPlan *p,R20GPlan *q,const GParallel *w){if(LANE<R20G_P)gs_tuples(s,p,q,w,LANE);}
