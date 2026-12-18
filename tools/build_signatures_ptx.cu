#define NCC_CUDA_BRIDGE
#include "../selfhost/compiler/shared/device_abi/device.h"
#define ncc_ptx_ctaid_x() ((unsigned)blockIdx.x)
#define ncc_ptx_ctaid_y() ((unsigned)blockIdx.y)
#define ncc_ptx_ntid_x() ((unsigned)blockDim.x)
#define ncc_ptx_tid_x() ((unsigned)threadIdx.x)
#define ncc_ptx_atomic_or_u32 atomicOr
#define ncc_ptx_atomic_add_u64 atomicAdd
#define static static __device__
#define void __device__ void
#define ncc_e17b_sig_tokens ncc_e17b_sig_tokens_impl
#define ncc_e17b_sig_prefix ncc_e17b_sig_prefix_impl
#define ncc_e17b_sig_seed ncc_e17b_sig_seed_impl
#define ncc_e17b_sig_counts ncc_e17b_sig_counts_impl
#define ncc_e17b_sig_canon ncc_e17b_sig_canon_impl
#define ncc_e17b_sig_rank ncc_e17b_sig_rank_impl
#define ncc_e17b_sig_compare ncc_e17b_sig_compare_impl
#define ncc_e17b_sig_shape ncc_e17b_sig_shape_impl
#define ncc_e17b_sig_output ncc_e17b_sig_output_impl
#include "../selfhost/compiler/middleend/layout_signatures/signatures.c"
#undef ncc_e17b_sig_tokens
#undef ncc_e17b_sig_prefix
#undef ncc_e17b_sig_seed
#undef ncc_e17b_sig_counts
#undef ncc_e17b_sig_canon
#undef ncc_e17b_sig_rank
#undef ncc_e17b_sig_compare
#undef ncc_e17b_sig_shape
#undef ncc_e17b_sig_output
#undef void
#undef static
extern "C" __global__ void ncc_e17b_sig_tokens(I T,const I*tc,const I*terms,I*out){ncc_e17b_sig_tokens_impl(T,tc,terms,out);}
extern "C" __global__ void ncc_e17b_sig_prefix(I T,I step,const I*in,I*out){ncc_e17b_sig_prefix_impl(T,step,in,out);}
extern "C" __global__ void ncc_e17b_sig_seed(I N,I M,I T,int rec,const I*ac,const I*nodes,const I*cst,const I*decl,const I*ordinary,const I*ty,const I*arity,const I*rank,const I*prefix,I*info,I*keys,I*names,I*counts,const I*arrays,const I*terms){ncc_e17b_sig_seed_impl(N,M,T,rec,ac,nodes,cst,decl,ordinary,ty,arity,rank,prefix,info,keys,names,counts,arrays,terms);}
extern "C" __global__ void ncc_e17b_sig_counts(I N,const I*counts,I*out){ncc_e17b_sig_counts_impl(N,counts,out);}
extern "C" __global__ void ncc_e17b_sig_canon(I N,const I*sorted,const I*perm,const I*info,I*canon,I*defs,I*target){ncc_e17b_sig_canon_impl(N,sorted,perm,info,canon,defs,target);}
extern "C" __global__ void ncc_e17b_sig_rank(I N,const I*order,const I*ptr,const I*info,I*ranks){ncc_e17b_sig_rank_impl(N,order,ptr,info,ranks);}
extern "C" __global__ void ncc_e17b_sig_compare(I N,const I*info,const I*ty,const I*canon,const I*order,const I*ptr,const I*ranks,I*counts){ncc_e17b_sig_compare_impl(N,info,ty,canon,order,ptr,ranks,counts);}
extern "C" __global__ void ncc_e17b_sig_shape(I N,int rec,I cap,const I*info,const I*ty,const I*arity,const I*counts,I*shape,const I*arrays){ncc_e17b_sig_shape_impl(N,rec,cap,info,ty,arity,counts,shape,arrays);}
extern "C" __global__ void ncc_e17b_sig_output(I N,const I*info,const I*ty,const I*canon,const I*shape,const I*counts,const I*defs,const I*target,const I*prior,const I*ranks,I*out,U*status){ncc_e17b_sig_output_impl(N,info,ty,canon,shape,counts,defs,target,prior,ranks,out,status);}
