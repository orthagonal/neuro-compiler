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

#define ncc_e17s_plan_decl ncc_e17s_plan_decl_impl
#define ncc_e17s_addr_refs ncc_e17s_addr_refs_impl
#define ncc_e17s_spec_marks ncc_e17s_spec_marks_impl
#define ncc_e17s_gate ncc_e17s_gate_impl
#define ncc_e17s_origin_names ncc_e17s_origin_names_impl
#define ncc_e17s_data_counts ncc_e17s_data_counts_impl
#define ncc_e17s_static_names ncc_e17s_static_names_impl
#include "../selfhost/legacy/e17_history/emit_globals_masks/globals.c"
#undef ncc_e17s_plan_decl
#undef ncc_e17s_addr_refs
#undef ncc_e17s_spec_marks
#undef ncc_e17s_gate
#undef ncc_e17s_origin_names
#undef ncc_e17s_data_counts
#undef ncc_e17s_static_names

#undef void
#undef static

extern "C" __global__ void ncc_e17s_plan_decl(I N,const I*ac,const I*nodes,const I*decl,const I*dfs,const I*glob,I*meta,I*fk,I*vk,I*counts){ncc_e17s_plan_decl_impl(N,ac,nodes,decl,dfs,glob,meta,fk,vk,counts);}
extern "C" __global__ void ncc_e17s_addr_refs(I N,const I*target,const I*reference,const I*decl,const I*types,const I*layout,const I*arrays,const I*stored,const I*glob,I*addr,I*addr_ref){ncc_e17s_addr_refs_impl(N,target,reference,decl,types,layout,arrays,stored,glob,addr,addr_ref);}
extern "C" __global__ void ncc_e17s_spec_marks(I N,I M,I T,const I*sig,const I*glob,const I*decl,const I*cst,I*marks){ncc_e17s_spec_marks_impl(N,M,T,sig,glob,decl,cst,marks);}
extern "C" __global__ void ncc_e17s_gate(I N,I T,const I*tc,const I*terms,const I*counts,const I*returns,const I*last,const I*rend,const U*expr_status,const U*static_status,const I*cover,U*status){ncc_e17s_gate_impl(N,T,tc,terms,counts,returns,last,rend,expr_status,static_status,cover,status);}
extern "C" __global__ void ncc_e17s_origin_names(I N,I T,I S,I L,const I*sig,const I*glob,const I*local,const I*desc,const I*lex,const unsigned char*src,I*ids,unsigned char*names){ncc_e17s_origin_names_impl(N,T,S,L,sig,glob,local,desc,lex,src,ids,names);}
extern "C" __global__ void ncc_e17s_data_counts(const I*sc,I*dc){ncc_e17s_data_counts_impl(sc,dc);}
extern "C" __global__ void ncc_e17s_static_names(I N,const I*globals,const I*sc,I*local){ncc_e17s_static_names_impl(N,globals,sc,local);}
