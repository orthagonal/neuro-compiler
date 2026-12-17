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
#define ncc_bo_global_use_init ncc_bo_global_use_init_impl
#define ncc_bo_global_uses ncc_bo_global_uses_impl
#define ncc_bo_global_protect ncc_bo_global_protect_impl
#define ncc_bo_global_init ncc_bo_global_init_impl
#define ncc_bo_global_sorted ncc_bo_global_sorted_impl
#define ncc_bo_global_occ ncc_bo_global_occ_impl
#define ncc_bo_global_eligible ncc_bo_global_eligible_impl
#define ncc_bo_global_suffix ncc_bo_global_suffix_impl
#define ncc_bo_global_commit ncc_bo_global_commit_impl
#define ncc_bo_global_check ncc_bo_global_check_impl
#define ncc_bo_global_cost ncc_bo_global_cost_impl
#define ncc_bo_global_finish ncc_bo_global_finish_impl
#include "../selfhost/compiler/middleend/copies_global_phi/global.c"
#undef ncc_bo_global_use_init
#undef ncc_bo_global_uses
#undef ncc_bo_global_protect
#undef ncc_bo_global_init
#undef ncc_bo_global_sorted
#undef ncc_bo_global_occ
#undef ncc_bo_global_eligible
#undef ncc_bo_global_suffix
#undef ncc_bo_global_commit
#undef ncc_bo_global_check
#undef ncc_bo_global_cost
#undef ncc_bo_global_finish
#undef void
#undef static
extern "C" __global__ void ncc_bo_global_use_init(I C,I V,const I*counts,const I*rows,const I*owner,I*uses,I*protect){ncc_bo_global_use_init_impl(C,V,counts,rows,owner,uses,protect);}
extern "C" __global__ void ncc_bo_global_uses(I C,I V,I O,I F,I P,int win,const I*counts,const I*rows,const I*args,const I*phi,const I*h,const I*a,const I*count,const U*prod,const U*ms,const U*rs,I*uses,I*protect,I*reserved){ncc_bo_global_uses_impl(C,V,O,F,P,win,counts,rows,args,phi,h,a,count,prod,ms,rs,uses,protect,reserved);}
extern "C" __global__ void ncc_bo_global_protect(I V,I F,const I*owner,const I*reserved,const U*prod,const U*ms,const U*rs,I*protect){ncc_bo_global_protect_impl(V,F,owner,reserved,prod,ms,rs,protect);}
extern "C" __global__ void ncc_bo_global_init(I O,I F,I V,int win,const I*owner,const I*begin,const I*end,const I*bank,const I*width,const I*protect,const I*orig,I*work,I*keys,I*perm,I*used){ncc_bo_global_init_impl(O,F,V,win,owner,begin,end,bank,width,protect,orig,work,keys,perm,used);}
extern "C" __global__ void ncc_bo_global_sorted(I V,I O,I F,const I*perm,const I*owner,const I*begin,const I*end,const I*bank,I*stop){ncc_bo_global_sorted_impl(V,O,F,perm,owner,begin,end,bank,stop);}
extern "C" __global__ void ncc_bo_global_occ(I V,I reg,const I*perm,const I*home,const I*stop,I*out){ncc_bo_global_occ_impl(V,reg,perm,home,stop,out);}
extern "C" __global__ void ncc_bo_global_eligible(I V,I O,I F,I reg,int hot,int win,const I*perm,const I*start,const I*stop,const I*owner,const I*begin,const I*end,const I*bank,const I*width,const I*protect,const I*uses,const I*used,const I*home,const I*prefix,const float*net,I*eligible){ncc_bo_global_eligible_impl(V,O,F,reg,hot,win,perm,start,stop,owner,begin,end,bank,width,protect,uses,used,home,prefix,net,eligible);}
extern "C" __global__ void ncc_bo_global_suffix(I V,const I*eligible,const I*suffix,I*out){ncc_bo_global_suffix_impl(V,eligible,suffix,out);}
extern "C" __global__ void ncc_bo_global_commit(I V,I reg,const I*perm,const I*start,const I*eligible,const I*suffix,const I*prefix,I*home){ncc_bo_global_commit_impl(V,reg,perm,start,eligible,suffix,prefix,home);}
extern "C" __global__ void ncc_bo_global_check(I V,I O,I F,int win,const I*owner,const I*begin,const I*end,const I*bank,const I*width,const I*protect,const I*orig,const I*work,U*bad){ncc_bo_global_check_impl(V,O,F,win,owner,begin,end,bank,width,protect,orig,work,bad);}
extern "C" __global__ void ncc_bo_global_cost(I V,I F,int win,const I*owner,const I*bank,const I*uses,const I*orig,const I*work,I*cost0,I*cost1,I*used1){ncc_bo_global_cost_impl(V,F,win,owner,bank,uses,orig,work,cost0,cost1,used1);}
extern "C" __global__ void ncc_bo_global_finish(I V,I F,I O,int win,const I*owner,const I*begin,const I*end,const I*bank,const I*work,const I*used0,const I*used1,const I*cost0,const I*cost1,const U*bad,I*home){ncc_bo_global_finish_impl(V,F,O,win,owner,begin,end,bank,work,used0,used1,cost0,cost1,bad,home);}
