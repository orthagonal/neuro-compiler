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
#define ncc_e17ae_emit __device__ ncc_e17ae_emit_impl
#include "../selfhost/legacy/e17_history/calls_connect_emit/emit.c"
#undef ncc_e17ae_emit
#undef static
extern "C" __global__ void ncc_e17ae_emit(
 I N,I E,I IC,const I*owners,const I*counts,const I*fp,const I*vp,
 const I*fid,const I*decl,const I*types,const I*flags,const I*slots,
 const I*perm,const I*rank,const I*keys,const I*br,const I*mk,const I*mp,
 const I*mv,I*blocks,I*vt,I*origins,I*ev,I*args,I*targets,I*mem,I*order,
 I*edges,U*status){
 ncc_e17ae_emit_impl(N,E,IC,owners,counts,fp,vp,fid,decl,types,flags,slots,
  perm,rank,keys,br,mk,mp,mv,blocks,vt,origins,ev,args,targets,mem,order,
  edges,status);
}
