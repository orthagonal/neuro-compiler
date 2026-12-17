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
#define ncc_bo_r3_init ncc_bo_r3_init_impl
#define ncc_bo_r3_prop ncc_bo_r3_prop_impl
#define ncc_bo_r3_check ncc_bo_r3_check_impl
#define ncc_bo_r3_rep ncc_bo_r3_rep_impl
#define ncc_bo_phi_validate ncc_bo_phi_validate_impl
#define ncc_bo_phi_candidates ncc_bo_phi_candidates_impl
#define ncc_bo_phi_jump ncc_bo_phi_jump_impl
#define ncc_bo_phi_resolve ncc_bo_phi_resolve_impl
#define ncc_bo_phi_keep ncc_bo_phi_keep_impl
#define ncc_bo_phi_edit_rows ncc_bo_phi_edit_rows_impl
#define ncc_bo_phi_compact ncc_bo_phi_compact_impl
#define ncc_bo_phi_count ncc_bo_phi_count_impl
#define ncc_bo_affinity ncc_bo_affinity_impl
#define ncc_bo_affinity_vote ncc_bo_affinity_vote_impl
#define ncc_bo_affinity_commit ncc_bo_affinity_commit_impl
#include "../selfhost/compiler/middleend/copies_global_phi/phi.c"
#undef ncc_bo_r3_init
#undef ncc_bo_r3_prop
#undef ncc_bo_r3_check
#undef ncc_bo_r3_rep
#undef ncc_bo_phi_validate
#undef ncc_bo_phi_candidates
#undef ncc_bo_phi_jump
#undef ncc_bo_phi_resolve
#undef ncc_bo_phi_keep
#undef ncc_bo_phi_edit_rows
#undef ncc_bo_phi_compact
#undef ncc_bo_phi_count
#undef ncc_bo_affinity
#undef ncc_bo_affinity_vote
#undef ncc_bo_affinity_commit
#undef void
#undef static
extern "C" __global__ void ncc_bo_r3_init(I C,const I*c,const I*r,const unsigned char*live,unsigned char*candidate,I*lo,I*hi){ncc_bo_r3_init_impl(C,c,r,live,candidate,lo,hi);}
extern "C" __global__ void ncc_bo_r3_prop(I P,const I*c,const I*phi,const unsigned char*candidate,const I*lo,const I*hi){ncc_bo_r3_prop_impl(P,c,phi,candidate,lo,hi);}
extern "C" __global__ void ncc_bo_r3_check(I C,I P,const I*c,const I*phi,const unsigned char*candidate,const I*lo,const I*hi,U*bad){ncc_bo_r3_check_impl(C,P,c,phi,candidate,lo,hi,bad);}
extern "C" __global__ void ncc_bo_r3_rep(I C,const I*c,const I*r,const unsigned char*live,const unsigned char*candidate,const I*lo,const I*hi,const U*bad,I*rep){ncc_bo_r3_rep_impl(C,c,r,live,candidate,lo,hi,bad,rep);}
extern "C" __global__ void ncc_bo_phi_keep(I P,const I*c,const I*phi,const I*rep,const U*bad,I*keep){ncc_bo_phi_keep_impl(P,c,phi,rep,bad,keep);}
extern "C" __global__ void ncc_bo_phi_edit_rows(I C,const I*rep,I*args,I*mem,unsigned char*live,unsigned char*active,I*alias){ncc_bo_phi_edit_rows_impl(C,rep,args,mem,live,active,alias);}
extern "C" __global__ void ncc_bo_phi_compact(I P,I C,const I*c,const I*phi,const I*rep,const I*keep,const I*prefix,const U*bad,I*out){ncc_bo_phi_compact_impl(P,C,c,phi,rep,keep,prefix,bad,out);}
extern "C" __global__ void ncc_bo_phi_count(I P,const I*prefix,const U*bad,I*c){ncc_bo_phi_count_impl(P,prefix,bad,c);}
extern "C" __global__ void ncc_bo_phi_validate(I C,I K,I G,I P,const I*c,const I*edges,const I*phi,const U*producer,U*bad){ncc_bo_phi_validate_impl(C,K,G,P,c,edges,phi,producer,bad);}
extern "C" __global__ void ncc_bo_phi_candidates(I C,I K,const I*c,const I*r,const I*edges,const I*phi,const unsigned char*live,const unsigned char*reach,const U*bad,I*rep){ncc_bo_phi_candidates_impl(C,K,c,r,edges,phi,live,reach,bad,rep);}
extern "C" __global__ void ncc_bo_phi_jump(I C,const I*in,I*out){ncc_bo_phi_jump_impl(C,in,out);}
extern "C" __global__ void ncc_bo_phi_resolve(I C,const I*initial,const I*end,I*out){ncc_bo_phi_resolve_impl(C,initial,end,out);}
extern "C" __global__ void ncc_bo_affinity(I C,I V,I O,I F,I P,int win,const I*c,const I*rows,const unsigned char*live,const I*phi,const I*owner,const I*bank,const I*begin,const I*end,const I*home,const U*prod,const U*ms,const U*rs,I*choice,I*priority,I*total){ncc_bo_affinity_impl(C,V,O,F,P,win,c,rows,live,phi,owner,bank,begin,end,home,prod,ms,rs,choice,priority,total);}
extern "C" __global__ void ncc_bo_affinity_vote(I V,I F,const I*choice,const I*priority,const I*owner,const I*total,I*winner){ncc_bo_affinity_vote_impl(V,F,choice,priority,owner,total,winner);}
extern "C" __global__ void ncc_bo_affinity_commit(I V,I F,const I*choice,const I*priority,const I*owner,const I*winner,const I*total,I*home){ncc_bo_affinity_commit_impl(V,F,choice,priority,owner,winner,total,home);}
