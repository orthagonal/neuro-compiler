#define NCC_CUDA_BRIDGE
#include "../selfhost/compiler/shared/device_abi/device.h"
#define ncc_ptx_ctaid_x() ((unsigned)blockIdx.x)
#define ncc_ptx_ctaid_y() ((unsigned)blockIdx.y)
#define ncc_ptx_ntid_x() ((unsigned)blockDim.x)
#define ncc_ptx_tid_x() ((unsigned)threadIdx.x)
#define ncc_ptx_atomic_or_u32 atomicOr
#define ncc_ptx_atomic_or_u64 atomicOr
#define ncc_ptx_atomic_cas_u64 atomicCAS
#define ncc_ptx_atomic_add_u64 atomicAdd
#define ncc_ptx_atomic_exch_u64 atomicExch
#define static static __device__
#define void __device__ void
#define ncc_e17i_block_keys ncc_e17i_block_keys_impl
#define ncc_e17i_markers ncc_e17i_markers_impl
#define ncc_e17i_block_rows ncc_e17i_block_rows_impl
#define ncc_e17i_terminate ncc_e17i_terminate_impl
#define ncc_e17i_edge_keys ncc_e17i_edge_keys_impl
#define ncc_e17i_edges ncc_e17i_edges_impl
#define ncc_e17i_counts ncc_e17i_counts_impl
#include "../selfhost/legacy/e17_history/blocks_calls/blocks.c"
#undef ncc_e17i_block_keys
#undef ncc_e17i_markers
#undef ncc_e17i_block_rows
#undef ncc_e17i_terminate
#undef ncc_e17i_edge_keys
#undef ncc_e17i_edges
#undef ncc_e17i_counts
#undef void
#undef static
extern "C" __global__ void ncc_e17i_block_keys(I N,const I*flags,const I*dfs,const I*info,const I*decl,const I*fid,I*keys,I*counts){ncc_e17i_block_keys_impl(N,flags,dfs,info,decl,fid,keys,counts);}
extern "C" __global__ void ncc_e17i_markers(I N,const I*flags,const I*dfs,const I*info,const I*kids,const I*br,I*keys,I*mv){ncc_e17i_markers_impl(N,flags,dfs,info,kids,br,keys,mv);}
extern "C" __global__ void ncc_e17i_block_rows(I N,const I*counts,const I*bp,const I*fid,const I*decl,I*blocks){ncc_e17i_block_rows_impl(N,counts,bp,fid,decl,blocks);}
extern "C" __global__ void ncc_e17i_terminate(I E,I K,const I*counts,const I*ev,I*blocks){ncc_e17i_terminate_impl(E,K,counts,ev,blocks);}
extern "C" __global__ void ncc_e17i_edge_keys(I E,const I*counts,const I*targets,I*keys,I*counts_out){ncc_e17i_edge_keys_impl(E,counts,targets,keys,counts_out);}
extern "C" __global__ void ncc_e17i_edges(I E,I K,const I*counts,const I*ev,const I*targets,const I*ep,I*edges,const I*blocks,U*status){ncc_e17i_edges_impl(E,K,counts,ev,targets,ep,edges,blocks,status);}
extern "C" __global__ void ncc_e17i_counts(U*status,I*counts){ncc_e17i_counts_impl(status,counts);}
