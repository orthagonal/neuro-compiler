/* Staged CUDA launch sequence for qualification only. Compile this TU instead
 * of kernels.cu (included below). All tensor counts and approval stay on GPU.
 * Caller allocates separate p/q/w device scratch and distinct destination.
 * The host uses capacity metadata only; does not inspect graph data.
 * This source has not been compiled or executed with CUDA in this environment. */
#include <cuda_runtime.h>
#include "kernels.cu"
extern "C" size_t ncc_r20g_parallel_scratch_bytes(void){return sizeof(GParallel);}
extern "C" size_t ncc_r20g_parallel_plan_bytes(void){return sizeof(R20GPlan);}
#define RUN(kernel,blocks,threads,...) do {kernel<<<blocks,threads,0,stream>>>(__VA_ARGS__); cudaError_t e=cudaPeekAtLastError();if(e!=cudaSuccess)return e;}while(0)
extern "C" cudaError_t ncc_r20g_parallel_launch_research(E2SSA s,E2SSA d,const GI *site,const int *approval,R20GPlan *p,R20GPlan *q,GParallel *w,cudaStream_t stream){
 if(!site||!approval||!p||!q||p==q||!w||s.rows==d.rows||s.counts==d.counts)return cudaErrorInvalidValue;
 const int threads=128, lanes=(R20G_P+threads-1)/threads, blocks=(R20G_K+threads-1)/threads;
 RUN(ncc_r20g_parallel_init,1,1,s,d,site,approval,p,w);
 RUN(ncc_r20g_index_init,lanes,threads,s,w);
 RUN(ncc_r20g_index_order,lanes,threads,s,w);
 RUN(ncc_r20g_index_blocks,lanes,threads,s,w);
 RUN(ncc_r20g_parallel_rows,lanes,threads,s,p,w);
 RUN(ncc_r20g_parallel_summary,lanes,threads,s,p,w);
 for(GI step=1;step<R20G_P;step*=2){int grid=(int)((R20G_P/(2*step)+threads-1)/threads);RUN(ncc_r20g_parallel_tree,grid,threads,w,step);}
 RUN(ncc_r20g_parallel_reduce,1,1,s,d,p,w);
 RUN(ncc_r20g_index_edges,lanes,threads,s,w);
 RUN(ncc_r20g_parallel_blocks,blocks,threads,s,p,w);
 RUN(ncc_r20g_index_memphi,lanes,threads,s,p,w);
 /* Fixed launch bound avoids reading live block count from the GPU. */
 for(GI pass=0;pass<R20G_K;pass++)RUN(ncc_r20g_parallel_memory,blocks,threads,s,p,w,pass);
 RUN(ncc_r20g_parallel_memory_verify,blocks,threads,s,p,w,(GI)R20G_K);
 /* count must exclude unused block error slots; use a specialized kernel below */
 RUN(ncc_r20g_parallel_block_err_summary,lanes,threads,s,w);
 for(GI step=1;step<R20G_P;step*=2){int grid=(int)((R20G_P/(2*step)+threads-1)/threads);RUN(ncc_r20g_parallel_tree,grid,threads,w,step);}
 RUN(ncc_r20g_parallel_ready,1,1,s,p,w);
 RUN(ncc_r20g_parallel_pack_init,1,1,p,q);
 RUN(ncc_r20g_scan_init,lanes,threads,s,p,w);
 for(GI step=1;step<R20G_P;step*=2){int grid=(int)((R20G_P/(2*step)+threads-1)/threads);RUN(ncc_r20g_scan_up,grid,threads,p,w,step);}
 RUN(ncc_r20g_scan_zero,1,1,p,w);
 for(GI step=R20G_P/2;step>0;step/=2){int grid=(int)((R20G_P/(2*step)+threads-1)/threads);RUN(ncc_r20g_scan_down,grid,threads,p,w,step);}
 RUN(ncc_r20g_scan_map,lanes,threads,s,p,q,w);
 RUN(ncc_r20g_parallel_fix,1,1,s,p,q,w);
 RUN(ncc_r20g_parallel_final_check,lanes,threads,s,q,w);
 RUN(ncc_r20g_parallel_err_summary,lanes,threads,w,(GI)R20G_P);
 for(GI step=1;step<R20G_P;step*=2){int grid=(int)((R20G_P/(2*step)+threads-1)/threads);RUN(ncc_r20g_parallel_tree,grid,threads,w,step);}
 RUN(ncc_r20g_parallel_tuple_gate,1,1,q,w);
 RUN(ncc_r20g_scan_tuples,lanes,threads,s,p,q,w);
 RUN(ncc_r20g_parallel_commit,1,1,q,w);
 GI n=d.C;if(d.K>n)n=d.K;if(d.E>n)n=d.E;if(d.G>n)n=d.G;if(d.P>n)n=d.P;if(n<8)n=8;
 RUN(ncc_r20g_research_write,(unsigned)((n+threads-1)/threads),threads,s,d,q);
 return cudaSuccess; /* Launch success only. Caller must synchronize/check q->ok in qualification. */
}
#undef RUN
