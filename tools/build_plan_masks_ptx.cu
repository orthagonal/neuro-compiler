#define NCC_CUDA_BRIDGE
#include "../selfhost/compiler/shared/device_abi/device.h"
#define ncc_ptx_ctaid_x() ((unsigned)blockIdx.x)
#define ncc_ptx_ctaid_y() ((unsigned)blockIdx.y)
#define ncc_ptx_ntid_x() ((unsigned)blockDim.x)
#define ncc_ptx_tid_x() ((unsigned)threadIdx.x)
#define ncc_ptx_atomic_or_u32(p,v) atomicMax((p),((unsigned)why<<20)|(unsigned)(ncc_ptx_ctaid_x()*ncc_ptx_ntid_x()+threadIdx.x+1))
#define ncc_ptx_atomic_or_u64 atomicOr
#define ncc_ptx_atomic_cas_u64 atomicCAS
#define ncc_ptx_atomic_add_u64 atomicAdd
#define ncc_ptx_atomic_exch_u64 atomicExch
#define static static __device__
#define void __device__ void
#define ncc_e17ad_plan_masks ncc_e17ad_plan_masks_impl
#include "../selfhost/compiler/middleend/masks_prepare_plan/masks.c"
#undef ncc_e17ad_plan_masks
#undef void
#undef static
extern "C" __global__ void ncc_e17ad_plan_masks(
 I N,const I*ac,const I*nodes,const I*decl,const I*types,const I*reference,const I*prior,const I*arrays,const I*layout,const I*member,const I*ctx,const I*sig,const I*info,const I*expr,const I*dfs,const I*meta,const I*ref,const I*fid,const I*vid,const I*vp,const I*store,const I*kids,const I*argc,const I*sep,const I*owner,const I*stored,const I*addr,const I*addr_ref,const I*initcount,const I*aggbrace,const I*shape,const I*glob,const I*matrix,const I*mtab,const I*msize,const I*mcount,const I*semantic,const I*extra,const I*indirect,const I*cf,const I*mut,const I*mut_lhs,const I*readonly,const I*dot,I*flags,I*local,I*own,I*q,I*returns,I*last,I*rend,U*status,const I*tags,const I*strip){
 ncc_e17ad_plan_masks_impl(N,ac,nodes,decl,types,reference,prior,arrays,layout,member,ctx,sig,info,expr,dfs,meta,ref,fid,vid,vp,store,kids,argc,sep,owner,stored,addr,addr_ref,initcount,aggbrace,shape,glob,matrix,mtab,msize,mcount,semantic,extra,indirect,cf,mut,mut_lhs,readonly,dot,flags,local,own,q,returns,last,rend,status,tags,strip);
}
