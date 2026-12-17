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
#define ncc_ba_frame_init ncc_ba_frame_init_impl
#include "../selfhost/compiler/backend/coff_pe/placement_pe_core_inference/kernels.c"
#undef ncc_ba_frame_init
#undef void
#undef static
extern "C" __global__ void ncc_ba_frame_init_fixed(I F,const I*counts,const I*frame,const I*saved,const U*bad,U*status){ncc_ba_frame_init_impl(F,counts,frame,saved,bad,status);}
