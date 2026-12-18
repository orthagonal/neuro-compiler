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
#define ncc_ptx_atomic_exch_u64 atomicExch
#define static static __device__
#define void __device__ void
#define ncc_e17af_seed ncc_e17af_seed_impl
#define ncc_e17af_flags ncc_e17af_flags_impl
#define ncc_e17af_gate ncc_e17af_gate_impl
#include "../selfhost/legacy/e17_history/control/control.c"
#undef ncc_e17af_seed
#undef ncc_e17af_flags
#undef ncc_e17af_gate
#undef void
#undef static

/* The control asset is shared by the current structured-plan kernels and the
 * legacy plan gate.  Keep both families in one module: the runtime dispatches
 * them from the same PTX namespace. */
#define static static __device__
#define void __device__ void
#define ncc_e17ac_parens ncc_e17ac_parens_impl
#define ncc_e17ac_shape ncc_e17ac_shape_impl
#define ncc_e17ac_reorder ncc_e17ac_reorder_impl
#define ncc_e17ac_project ncc_e17ac_project_impl
#define ncc_e17ac_term_seed ncc_e17ac_term_seed_impl
#define ncc_e17ac_term_order ncc_e17ac_term_order_impl
#define ncc_e17ac_term_finish ncc_e17ac_term_finish_impl
#include "../selfhost/compiler/middleend/control/control.c"
#undef ncc_e17ac_parens
#undef ncc_e17ac_shape
#undef ncc_e17ac_reorder
#undef ncc_e17ac_project
#undef ncc_e17ac_term_seed
#undef ncc_e17ac_term_order
#undef ncc_e17ac_term_finish
#undef void
#undef static

extern "C" __global__ void ncc_e17ac_parens(I N,const unsigned char*active,const I*nodes,const I*arity,const I*first,I*strip){ncc_e17ac_parens_impl(N,active,nodes,arity,first,strip);}
extern "C" __global__ void ncc_e17ac_shape(I N,I T,const unsigned char*active,const I*nodes,const I*terms,const I*arity,const I*first,const I*next,const I*strip,I*shape){ncc_e17ac_shape_impl(N,T,active,nodes,terms,arity,first,next,strip,shape);}
extern "C" __global__ void ncc_e17ac_reorder(I N,const I*nodes,const I*first,const I*next,const I*shape,I*f,I*nx){ncc_e17ac_reorder_impl(N,nodes,first,next,shape,f,nx);}
extern "C" __global__ void ncc_e17ac_project(I N,const I*nodes,const I*first,const I*rows,const I*member,const I*types,const I*array,const I*mtab,const I*msize,const I*mcount,const I*dfs,I*ty,I*op,I*imm,I*ro,I*enter,I*leave){ncc_e17ac_project_impl(N,nodes,first,rows,member,types,array,mtab,msize,mcount,dfs,ty,op,imm,ro,enter,leave);}
extern "C" __global__ void ncc_e17ac_term_seed(I N,const unsigned char*active,const I*nodes,const I*arity,const I*first,const I*next,const I*shape,const I*sw,I*q,I*count){ncc_e17ac_term_seed_impl(N,active,nodes,arity,first,next,shape,sw,q,count);}
extern "C" __global__ void ncc_e17ac_term_order(I N,const unsigned char*active,const I*nodes,const I*count,const I*perm,I*bad){ncc_e17ac_term_order_impl(N,active,nodes,count,perm,bad);}
extern "C" __global__ void ncc_e17ac_term_finish(I N,const unsigned char*active,const I*q,const I*enter,const I*leave,const I*key,const I*prefix,I*out){ncc_e17ac_term_finish_impl(N,active,q,enter,leave,key,prefix,out);}

extern "C" __global__ void ncc_e17af_seed(I N,const I*ac,const I*nodes,const I*next,I*prev,I*last,I*q){ncc_e17af_seed_impl(N,ac,nodes,next,prev,last,q);}
extern "C" __global__ void ncc_e17af_flags(I N,const I*ac,const I*nodes,const I*decl,const I*info,const I*sw,const I*labels,const I*loop,I*cf){ncc_e17af_flags_impl(N,ac,nodes,decl,info,sw,labels,loop,cf);}
extern "C" __global__ void ncc_e17af_gate(I N,I T,const I*ac,const I*tc,const I*terms,const I*counts,const I*nodes,const I*decl,const I*next,const I*types,const I*term,const I*flags,const I*sw,const I*loop,const U*expr_status,const U*static_status,const I*cover,const I*vcover,U*status){ncc_e17af_gate_impl(N,T,ac,tc,terms,counts,nodes,decl,next,types,term,flags,sw,loop,expr_status,static_status,cover,vcover,status);}
