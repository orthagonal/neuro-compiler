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
#define ncc_bq_mir_counts ncc_bq_mir_counts_impl
#define ncc_bq_ssa_counts ncc_bq_ssa_counts_impl
#define ncc_bq_discover ncc_bq_discover_impl
#define ncc_bq_score ncc_bq_score_impl
#define ncc_bq_pick ncc_bq_pick_impl
#define ncc_bq_mark ncc_bq_mark_impl
#define ncc_bq_choose ncc_bq_choose_impl
#define ncc_bq_commit ncc_bq_commit_impl
#define ncc_bq_drop_constants ncc_bq_drop_constants_impl
#include "../selfhost/compiler/optimizer/isel_ids_templates/isel.c"
#undef ncc_bq_mir_counts
#undef ncc_bq_ssa_counts
#undef ncc_bq_discover
#undef ncc_bq_score
#undef ncc_bq_pick
#undef ncc_bq_mark
#undef ncc_bq_choose
#undef ncc_bq_commit
#undef ncc_bq_drop_constants
#undef void
#undef static
extern "C" __global__ void ncc_bq_mir_counts(I C,I O,const I*count,const U*prod,const U*ms,const I*h,const I*a,I*defs,I*num,I*uses,U*observed,U*bad){ncc_bq_mir_counts_impl(C,O,count,prod,ms,h,a,defs,num,uses,observed,bad);}
extern "C" __global__ void ncc_bq_ssa_counts(I C,I P,const I*c,const I*r,const I*args,const I*mem,const I*call,const I*phi,const unsigned char*l,const U*prod,I*uses){ncc_bq_ssa_counts_impl(C,P,c,r,args,mem,call,phi,l,prod,uses);}
extern "C" __global__ void ncc_bq_discover(I C,I O,const I*count,const I*c,const I*r,const I*args,const unsigned char*l,const U*prod,const U*ms,const I*h,const I*a,const I*defs,const I*num,const I*uses,const U*obs,const U*bad,const I*guard,I*q){ncc_bq_discover_impl(C,O,count,c,r,args,l,prod,ms,h,a,defs,num,uses,obs,bad,guard,q);}
extern "C" __global__ void ncc_bq_score(I O,I C,const I*q,const I*bank,const float*net,float*score,I*bind){ncc_bq_score_impl(O,C,q,bank,net,score,bind);}
extern "C" __global__ void ncc_bq_pick(I O,const float*score,I*best){ncc_bq_pick_impl(O,score,best);}
extern "C" __global__ void ncc_bq_mark(I O,const I*q,const I*best,const U*prior,U*internal){ncc_bq_mark_impl(O,q,best,prior,internal);}
extern "C" __global__ void ncc_bq_choose(I O,const I*q,const I*best,const U*prior,const U*internal,I*chosen,U*constants){ncc_bq_choose_impl(O,q,best,prior,internal,chosen,constants);}
extern "C" __global__ void ncc_bq_commit(I O,const I*count,const I*q,const I*bank,const I*best,const I*bind,const I*chosen,const U*internal,I*h,I*a){ncc_bq_commit_impl(O,count,q,bank,best,bind,chosen,internal,h,a);}
extern "C" __global__ void ncc_bq_drop_constants(I C,I O,const I*count,const U*constants,const I*uses,const I*guard,I*h,I*a){ncc_bq_drop_constants_impl(C,O,count,constants,uses,guard,h,a);}
