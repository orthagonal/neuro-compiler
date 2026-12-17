// Build bridge for the legacy C17 device translation.  The production runtime
// loads the resulting PTX as an asset; this file is intentionally only the
// CUDA ABI wrapper around the native source implementation.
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
#define ncc_e17u_slots __device__ ncc_e17u_slots_impl
#include "../selfhost/legacy/e17_history/pointers_slots/slots.c"
#undef ncc_e17u_slots
#undef static

extern "C" __global__ void ncc_e17u_slots(
    I N,I E,const I*info,const I*expr,const I*types,const I*reference,
    const I*decl,const I*dfs,const I*flags,const I*local,const I*value,
    const I*kids,const I*sig,const I*arrays,const I*layout,const I*member,
    const I*glob,const I*matrix,const I*msize,I*slots,I*keys,I*counts) {
    ncc_e17u_slots_impl(N,E,info,expr,types,reference,decl,dfs,flags,local,value,
                   kids,sig,arrays,layout,member,glob,matrix,msize,slots,keys,
                   counts);
}
