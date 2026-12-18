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
#define static static __device__
#define void __device__ void
#define ncc_e4_tag_children ncc_e4_tag_children_impl
#define ncc_e4_tag_owners ncc_e4_tag_owners_impl
#define ncc_e4_tag_seed ncc_e4_tag_seed_impl
#define ncc_e4_tag_groups ncc_e4_tag_groups_impl
#define ncc_e4_tag_lookup ncc_e4_tag_lookup_impl
#define ncc_e4_tag_finish ncc_e4_tag_finish_impl
#define ncc_e4_type_seed ncc_e4_type_seed_impl
#define ncc_e4_type_jump ncc_e4_type_jump_impl
#define ncc_e4_type_finish ncc_e4_type_finish_impl
#define ncc_e4_type_refs ncc_e4_type_refs_impl
#include "../selfhost/compiler/frontend/legacy/type_forest/types.c"
#undef ncc_e4_tag_children
#undef ncc_e4_tag_owners
#undef ncc_e4_tag_seed
#undef ncc_e4_tag_groups
#undef ncc_e4_tag_lookup
#undef ncc_e4_tag_finish
#undef ncc_e4_type_seed
#undef ncc_e4_type_jump
#undef ncc_e4_type_finish
#undef ncc_e4_type_refs
#undef void
#undef static
extern "C" __global__ void ncc_e4_tag_children(I M,const I*cc,const I*cst,const I*first,const I*next,I*out){ncc_e4_tag_children_impl(M,cc,cst,first,next,out);}
extern "C" __global__ void ncc_e4_tag_owners(I N,I M,const I*ac,const I*cc,const I*nodes,const I*desc,const I*cst,I*by){ncc_e4_tag_owners_impl(N,M,ac,cc,nodes,desc,cst,by);}
extern "C" __global__ void ncc_e4_tag_seed(I N,I M,I T,const I*ac,const I*tc,const I*nodes,const I*desc,const I*cst,const I*terms,const I*spell,const I*decl,const I*child,const I*by,I*out){ncc_e4_tag_seed_impl(N,M,T,ac,tc,nodes,desc,cst,terms,spell,decl,child,by,out);}
extern "C" __global__ void ncc_e4_tag_groups(I N,const I*seed,I*canonical,I*conflict){ncc_e4_tag_groups_impl(N,seed,canonical,conflict);}
extern "C" __global__ void ncc_e4_tag_lookup(I N,I M,I T,const I*cc,const I*tc,const I*cst,const I*spell,const I*child,const I*by,const I*seed,const I*canon,const I*conflict,I*out){ncc_e4_tag_lookup_impl(N,M,T,cc,tc,cst,spell,child,by,seed,canon,conflict,out);}
extern "C" __global__ void ncc_e4_tag_finish(I N,I M,const I*cst,const I*seed,const I*canon,const I*conflict,const I*lookup,I*out){ncc_e4_tag_finish_impl(N,M,cst,seed,canon,conflict,lookup,out);}
extern "C" __global__ void ncc_e4_type_seed(I N,I M,I T,int long_bytes,const I*tc,const I*nodes,const I*desc,const I*cst,const I*terms,const I*decl,const I*tags,const I*binding,const I*element,I*info,I*alias){ncc_e4_type_seed_impl(N,M,T,long_bytes,tc,nodes,desc,cst,terms,decl,tags,binding,element,info,alias);}
extern "C" __global__ void ncc_e4_type_jump(I N,const I*src,I*dst){ncc_e4_type_jump_impl(N,src,dst);}
extern "C" __global__ void ncc_e4_type_finish(I N,const I*nodes,const I*info,const I*alias,I*out){ncc_e4_type_finish_impl(N,nodes,info,alias,out);}
extern "C" __global__ void ncc_e4_type_refs(I N,const I*nodes,const I*ref,const I*types,I*out){ncc_e4_type_refs_impl(N,nodes,ref,types,out);}
