#define NCC_CUDA_BRIDGE
#include "../selfhost/compiler/shared/device_abi/device.h"
#define ncc_ptx_ctaid_x() ((unsigned)blockIdx.x)
#define ncc_ptx_ctaid_y() ((unsigned)blockIdx.y)
#define ncc_ptx_ntid_x() ((unsigned)blockDim.x)
#define ncc_ptx_tid_x() ((unsigned)threadIdx.x)
#define ncc_ptx_atomic_or_u32 atomicOr
#define ncc_ptx_atomic_add_u64 atomicAdd
#define ncc_ptx_atomic_cas_u64 atomicCAS
#define static static __device__
#define void __device__ void
#define ncc_e17w_raw ncc_e17w_raw_impl
#define ncc_e17w_pack ncc_e17w_pack_impl
#define ncc_e17w_sig ncc_e17w_sig_impl
#define ncc_e17w_merge ncc_e17w_merge_impl
#define ncc_e17w_canon ncc_e17w_canon_impl
#define ncc_e17w_limit ncc_e17w_limit_impl
#define ncc_e17w_publish ncc_e17w_publish_impl
#define ncc_e17w_alias ncc_e17w_alias_impl
#define ncc_e17w_jump ncc_e17w_jump_impl
#define ncc_e17w_types ncc_e17w_types_impl
#define ncc_e17w_refs ncc_e17w_refs_impl
#include "../selfhost/compiler/middleend/designator_fp/fp.c"
#undef ncc_e17w_raw
#undef ncc_e17w_pack
#undef ncc_e17w_sig
#undef ncc_e17w_merge
#undef ncc_e17w_canon
#undef ncc_e17w_limit
#undef ncc_e17w_publish
#undef ncc_e17w_alias
#undef ncc_e17w_jump
#undef ncc_e17w_types
#undef ncc_e17w_refs
#undef void
#undef static
extern "C" __global__ void ncc_e17w_raw(I N,I M,I T,const I*ac,const I*nodes,const I*decl,const I*cst,const I*terms,I*raw){ncc_e17w_raw_impl(N,M,T,ac,nodes,decl,cst,terms,raw);}
extern "C" __global__ void ncc_e17w_pack(I N,I R,const I*raw,const I*scan,I*roots,I*count,U*bad){ncc_e17w_pack_impl(N,R,raw,scan,roots,count,bad);}
extern "C" __global__ void ncc_e17w_sig(I N,I M,I T,I R,int long_bytes,const I*tc,const I*nodes,const I*cst,const I*terms,const I*decl,const I*bind,const I*ty,const I*first,const I*next,const I*roots,I*sig,I*hash,I*live,U*bad){ncc_e17w_sig_impl(N,M,T,R,long_bytes,tc,nodes,cst,terms,decl,bind,ty,first,next,roots,sig,hash,live,bad);}
extern "C" __global__ void ncc_e17w_merge(I R,I w,const I*hash,const I*live,const I*perm,I*out){ncc_e17w_merge_impl(R,w,hash,live,perm,out);}
extern "C" __global__ void ncc_e17w_canon(I R,const I*hash,const I*live,const I*perm,const I*sig,I*canon,I*use,U*bad){ncc_e17w_canon_impl(R,hash,live,perm,sig,canon,use,bad);}
extern "C" __global__ void ncc_e17w_limit(I R,const I*rank,U*bad){ncc_e17w_limit_impl(R,rank,bad);}
extern "C" __global__ void ncc_e17w_publish(I N,I R,const I*roots,const I*sig,const I*hash,const I*live,const I*canon,const I*use,const I*rank,const U*bad,I*code,I*tab,I*quals,I*vari,I*keys,I*count,I*complete){ncc_e17w_publish_impl(N,R,roots,sig,hash,live,canon,use,rank,bad,code,tab,quals,vari,keys,count,complete);}
extern "C" __global__ void ncc_e17w_alias(I N,I M,I T,const I*ac,const I*nodes,const I*desc,const I*cst,const I*terms,const I*decl,const I*ty,I*q,I*alias){ncc_e17w_alias_impl(N,M,T,ac,nodes,desc,cst,terms,decl,ty,q,alias);}
extern "C" __global__ void ncc_e17w_jump(I N,const I*q,I*out){ncc_e17w_jump_impl(N,q,out);}
extern "C" __global__ void ncc_e17w_types(I N,const I*code,const I*q,const I*alias,const I*ty,I*out,I*use){ncc_e17w_types_impl(N,code,q,alias,ty,out,use);}
extern "C" __global__ void ncc_e17w_refs(I N,const I*nodes,const I*ref,const I*ty,const I*use,const I*refs,I*out){ncc_e17w_refs_impl(N,nodes,ref,ty,use,refs,out);}
