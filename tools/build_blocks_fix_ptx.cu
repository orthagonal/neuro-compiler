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
#define ncc_e17d_plan_masks __device__ ncc_e17d_plan_masks_impl
#include "../selfhost/compiler/middleend/blocks_emit_masks/masks.c"
#undef ncc_e17d_plan_masks
#define ncc_e17d_plan_slots __device__ ncc_e17d_plan_slots_impl
#include "../selfhost/compiler/middleend/blocks_emit_masks/slots.c"
#undef ncc_e17d_plan_slots
#undef static

extern "C" __global__ void ncc_e17d_plan_masks(
 I N,const I*ac,const I*nodes,const I*decl,const I*types,const I*reference,
 const I*prior,const I*info,const I*expr,const I*dfs,const I*meta,const I*ref,
 const I*fid,const I*vid,const I*vp,I*flags,I*local,I*own,I*q,I*returns,
 I*last,I*rend,U*status){
 ncc_e17d_plan_masks_impl(N,ac,nodes,decl,types,reference,prior,info,expr,dfs,
  meta,ref,fid,vid,vp,flags,local,own,q,returns,last,rend,status);
}
extern "C" __global__ void ncc_e17d_plan_slots(
 I N,const I*info,const I*expr,const I*types,const I*reference,const I*decl,
 const I*dfs,const I*flags,const I*local,const I*value,I*slots,I*keys,I*counts){
 ncc_e17d_plan_slots_impl(N,info,expr,types,reference,decl,dfs,flags,local,
  value,slots,keys,counts);
}
