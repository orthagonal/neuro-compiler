#define NCC_CUDA_BRIDGE
#include "../selfhost/legacy/e17_history/native_e2/device.h"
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
#define ncc_bo_copy_broad ncc_bo_copy_broad_impl
#define ncc_bo_copy_edges ncc_bo_copy_edges_impl
#define ncc_bo_copy_compact ncc_bo_copy_compact_impl
#define ncc_bo_copy_offsets ncc_bo_copy_offsets_impl
#include "../selfhost/compiler/middleend/copies_global_phi/copies.c"
#undef ncc_bo_copy_broad
#undef ncc_bo_copy_edges
#undef ncc_bo_copy_compact
#undef ncc_bo_copy_offsets
#undef void
#undef static
extern "C" __global__ void ncc_bo_copy_broad(I K,I G,const I*c,const I*off,const unsigned char*valid,const U*status,I*n){ncc_bo_copy_broad_impl(K,G,c,off,valid,status,n);}
extern "C" __global__ void ncc_bo_copy_edges(I C,I V,I K,I G,I P,I R,I F,I H,const I*c,const I*rows,const I*phi,const I*edges,const I*home,const I*owner,const I*bank,const I*width,const I*record,const I*frame,const unsigned char*mask,const I*off,const I*functions,const I*count,const unsigned char*valid,const U*status,const I*broad,const float*net,I*h,I*a,I*dead){ncc_bo_copy_edges_impl(C,V,K,G,P,R,F,H,c,rows,phi,edges,home,owner,bank,width,record,frame,mask,off,functions,count,valid,status,broad,net,h,a,dead);}
extern "C" __global__ void ncc_bo_copy_compact(I H,const I*n,const I*dead,const I*prefix,const I*h,const I*a,I*oh,I*oa){ncc_bo_copy_compact_impl(H,n,dead,prefix,h,a,oh,oa);}
extern "C" __global__ void ncc_bo_copy_offsets(I H,I blocks,const I*prefix,I*off,I*n){ncc_bo_copy_offsets_impl(H,blocks,prefix,off,n);}
