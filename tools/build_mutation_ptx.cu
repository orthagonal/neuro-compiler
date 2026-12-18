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
#define ncc_e17ag_dot_seed ncc_e17ag_dot_seed_impl
#define ncc_e17ag_masks ncc_e17ag_masks_impl
#define ncc_e17ag_values ncc_e17ag_values_impl
#define ncc_e17ag_slots ncc_e17ag_slots_impl
#define ncc_e17ag_origins ncc_e17ag_origins_impl
#include "../selfhost/legacy/e17_history/mutation/mutation.c"
#undef ncc_e17ag_dot_seed
#undef ncc_e17ag_masks
#undef ncc_e17ag_values
#undef ncc_e17ag_slots
#undef ncc_e17ag_origins
#undef void
#undef static

extern "C" __global__ void ncc_e17ag_dot_seed(I N,const I*info,I*q){ncc_e17ag_dot_seed_impl(N,info,q);}
extern "C" __global__ void ncc_e17ag_masks(I N,I M,const I*ac,const I*info,const I*expr,const I*desc,const I*cst,const I*types,const I*reference,const I*ref,const I*arrays,const I*glob,const I*stored,const I*strip,const I*readonly,const I*dotroot,const I*member,const I*layout,const I*ctx,I*mut,I*lhs){ncc_e17ag_masks_impl(N,M,ac,info,expr,desc,cst,types,reference,ref,arrays,glob,stored,strip,readonly,dotroot,member,layout,ctx,mut,lhs);}
extern "C" __global__ void ncc_e17ag_values(I N,const I*nodes,const I*info,const I*expr,const I*mut,I*flags,I*own){ncc_e17ag_values_impl(N,nodes,info,expr,mut,flags,own);}
extern "C" __global__ void ncc_e17ag_slots(I N,I E,const I*info,const I*expr,const I*reference,const I*dfs,const I*mut,const I*local,const I*value,const I*glob,I*slots,I*keys,I*counts){ncc_e17ag_slots_impl(N,E,info,expr,reference,dfs,mut,local,value,glob,slots,keys,counts);}
extern "C" __global__ void ncc_e17ag_origins(I N,I E,const I*counts,const I*perm,const I*nodes,const I*info,const I*mut,I*ev){ncc_e17ag_origins_impl(N,E,counts,perm,nodes,info,mut,ev);}
