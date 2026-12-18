#define NCC_CUDA_BRIDGE
#include "../selfhost/compiler/shared/device_abi/device.h"
#define ncc_ptx_ctaid_x() ((unsigned)blockIdx.x)
#define ncc_ptx_ctaid_y() ((unsigned)blockIdx.y)
#define ncc_ptx_ntid_x() ((unsigned)threadIdx.x)
#define ncc_ptx_tid_x() ((unsigned)threadIdx.x)
#define ncc_ptx_atomic_or_u32 atomicOr
#define ncc_ptx_atomic_or_u64 atomicOr
#define ncc_ptx_atomic_cas_u64 atomicCAS
#define ncc_ptx_atomic_add_u64 atomicAdd
#define ncc_ptx_atomic_exch_u64 atomicExch
#define static static __device__
#define void __device__ void
#define ncc_e17ai_external_decl_fix ncc_e17ai_external_decl_fix_impl
#include "../selfhost/compiler/middleend/static/external_decl_fix.c"
#undef ncc_e17ai_external_decl_fix
#undef void
#undef static
extern "C" __global__ void ncc_e17ai_external_decl_fix(I N,I*info){ncc_e17ai_external_decl_fix_impl(N,info);}
