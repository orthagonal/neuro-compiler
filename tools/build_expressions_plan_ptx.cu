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

#define ncc_e17c_plan_decl ncc_e17c_plan_decl_impl
#define ncc_e17c_plan_inverse ncc_e17c_plan_inverse_impl
#define ncc_e17c_plan_variables ncc_e17c_plan_variables_impl
#define ncc_e17c_plan_ref ncc_e17c_plan_ref_impl
#define ncc_e17c_plan_gate ncc_e17c_plan_gate_impl
#define ncc_e17c_plan_value ncc_e17c_plan_value_impl
#define ncc_e17c_plan_value_event ncc_e17c_plan_value_event_impl
#define ncc_e17c_plan_counts ncc_e17c_plan_counts_impl
#define ncc_e17c_plan_upstream ncc_e17c_plan_upstream_impl
#include "../selfhost/compiler/middleend/expressions_plan_emit_plan_masks/plan_setup.c"
#undef ncc_e17c_plan_decl
#undef ncc_e17c_plan_inverse
#undef ncc_e17c_plan_variables
#undef ncc_e17c_plan_ref
#undef ncc_e17c_plan_gate
#undef ncc_e17c_plan_value
#undef ncc_e17c_plan_value_event
#undef ncc_e17c_plan_counts
#undef ncc_e17c_plan_upstream

#define ncc_e17c_plan_masks ncc_e17c_plan_masks_impl
#include "../selfhost/compiler/middleend/expressions_plan_emit_plan_masks/plan_masks.c"
#undef ncc_e17c_plan_masks
#define ncc_e17c_plan_slots ncc_e17c_plan_slots_impl
#define ncc_e17c_plan_slot_inverse ncc_e17c_plan_slot_inverse_impl
#include "../selfhost/compiler/middleend/expressions_plan_emit_plan_masks/plan_slots.c"
#undef ncc_e17c_plan_slots
#undef ncc_e17c_plan_slot_inverse
#define ncc_e17c_plan_emit ncc_e17c_plan_emit_impl
#include "../selfhost/compiler/middleend/expressions_plan_emit_plan_masks/plan_emit.c"
#undef ncc_e17c_plan_emit

#undef void
#undef static

extern "C" __global__ void ncc_e17c_plan_decl(I N,const I*ac,const I*nodes,const I*decl,const I*dfs,I*meta,I*fk,I*vk,I*counts){ncc_e17c_plan_decl_impl(N,ac,nodes,decl,dfs,meta,fk,vk,counts);}
extern "C" __global__ void ncc_e17c_plan_inverse(I N,const I*fp,const I*vp,I*fid,I*vid){ncc_e17c_plan_inverse_impl(N,fp,vp,fid,vid);}
extern "C" __global__ void ncc_e17c_plan_variables(I N,const I*meta,const I*decl,const I*fid,I*vc){ncc_e17c_plan_variables_impl(N,meta,decl,fid,vc);}
extern "C" __global__ void ncc_e17c_plan_ref(I N,const I*ac,const I*nodes,const I*decl,const I*types,const I*reference,const I*info,const I*expr,const I*meta,I*ref){ncc_e17c_plan_ref_impl(N,ac,nodes,decl,types,reference,info,expr,meta,ref);}
extern "C" __global__ void ncc_e17c_plan_gate(I N,I T,const I*tc,const I*terms,const I*counts,const I*returns,const I*last,const I*rend,const U*expr_status,U*status){ncc_e17c_plan_gate_impl(N,T,tc,terms,counts,returns,last,rend,expr_status,status);}
extern "C" __global__ void ncc_e17c_plan_value(I N,const I*expr,const I*flags,const I*q,const I*own,I*value){ncc_e17c_plan_value_impl(N,expr,flags,q,own,value);}
extern "C" __global__ void ncc_e17c_plan_value_event(I N,const I*value,const I*rank,I*out){ncc_e17c_plan_value_event_impl(N,value,rank,out);}
extern "C" __global__ void ncc_e17c_plan_counts(U*status,I*counts){ncc_e17c_plan_counts_impl(status,counts);}
extern "C" __global__ void ncc_e17c_plan_upstream(const I*partition,const U*meta,const U*token,const U*ast,const U*structure,const U*layout,const U*signature,U*status){ncc_e17c_plan_upstream_impl(partition,meta,token,ast,structure,layout,signature,status);}
extern "C" __global__ void ncc_e17c_plan_masks(I N,const I*ac,const I*nodes,const I*decl,const I*types,const I*reference,const I*prior,const I*info,const I*expr,const I*dfs,const I*meta,const I*ref,const I*fid,const I*vid,const I*vp,const I*counts,I*flags,I*local,I*own,I*q,I*returns,I*last,I*rend,U*status){ncc_e17c_plan_masks_impl(N,ac,nodes,decl,types,reference,prior,info,expr,dfs,meta,ref,fid,vid,vp,counts,flags,local,own,q,returns,last,rend,status);}
extern "C" __global__ void ncc_e17c_plan_slots(I N,const I*info,const I*expr,const I*types,const I*reference,const I*decl,const I*dfs,const I*flags,const I*local,const I*value,I*slots,I*keys,I*counts){ncc_e17c_plan_slots_impl(N,info,expr,types,reference,decl,dfs,flags,local,value,slots,keys,counts);}
extern "C" __global__ void ncc_e17c_plan_slot_inverse(I E,const I*perm,I*rank){ncc_e17c_plan_slot_inverse_impl(E,perm,rank);}
extern "C" __global__ void ncc_e17c_plan_emit(I N,const I*counts,const I*fp,const I*vp,const I*fid,const I*decl,const I*types,const I*flags,const I*slots,const I*perm,const I*rank,I*blocks,I*vt,I*origins,I*ev,I*args,I*targets,I*mem,I*order,U*status){ncc_e17c_plan_emit_impl(N,counts,fp,vp,fid,decl,types,flags,slots,perm,rank,blocks,vt,origins,ev,args,targets,mem,order,status);}
