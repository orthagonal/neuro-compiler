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
#define ncc_e2_rw_edge_keys ncc_e2_rw_edge_keys_impl
#define ncc_e2_rw_body_pass ncc_e2_rw_body_pass_impl
#define ncc_e2_rw_edge_plan ncc_e2_rw_edge_plan_impl
#define ncc_e2_rw_edge_jumps ncc_e2_rw_edge_jumps_impl
#define ncc_e2_rw_edge_emit ncc_e2_rw_edge_emit_impl
#define ncc_e2_rw_finish ncc_e2_rw_finish_impl
#include "../selfhost/legacy/e17_history/native_e2/rewrite.c"
#undef ncc_e2_rw_edge_keys
#undef ncc_e2_rw_body_pass
#undef ncc_e2_rw_edge_plan
#undef ncc_e2_rw_edge_jumps
#undef ncc_e2_rw_edge_emit
#undef ncc_e2_rw_finish
#undef void
#undef static
extern "C" __global__ void ncc_e2_rw_edge_keys(I G,I K,const I*count,const I*edges,const unsigned char*valid,I*keys){ncc_e2_rw_edge_keys_impl(G,K,count,edges,valid,keys);}
extern "C" __global__ void ncc_e2_rw_body_pass(I C,I O,I V,I K,I G,I R,I H,const I*count,const I*h,const I*a,const I*home,const I*bank,const I*width,const I*record,const I*rows,const I*args,const I*abi,const I*keys,const I*perm,const I*edgeoffsets,const unsigned char*valid,const I*offsets,I*length,I*out_h,I*out_a,U*errors,int emit,I*scratch){ncc_e2_rw_body_pass_impl(C,O,V,K,G,R,H,count,h,a,home,bank,width,record,rows,args,abi,keys,perm,edgeoffsets,valid,offsets,length,out_h,out_a,errors,emit,scratch);}
extern "C" __global__ void ncc_e2_rw_edge_plan(I C,I V,I K,I G,I P,I T,const I*phi,const I*rows,const I*counts,const unsigned char*mask,const I*home,const I*keys,const I*perm,const unsigned char*valid,I*taskkeys,I*length,I*edge_active,U*errors){ncc_e2_rw_edge_plan_impl(C,V,K,G,P,T,phi,rows,counts,mask,home,keys,perm,valid,taskkeys,length,edge_active,errors);}
extern "C" __global__ void ncc_e2_rw_edge_jumps(I G,I P,I T,const I*active,I*keys,I*length){ncc_e2_rw_edge_jumps_impl(G,P,T,active,keys,length);}
extern "C" __global__ void ncc_e2_rw_edge_emit(I C,I V,I K,I G,I P,I R,I T,I O,I H,const I*taskperm,const I*offsets,const I*bodyoffsets,const I*phi,const I*rows,const I*edges,const I*blocks,const I*home,const I*bank,const I*width,const I*record,const I*sortedkeys,const unsigned char*valid,I*out_h,I*out_a,U*errors,I*scratch,I*state,const unsigned char*mask){ncc_e2_rw_edge_emit_impl(C,V,K,G,P,R,T,O,H,taskperm,offsets,bodyoffsets,phi,rows,edges,blocks,home,bank,width,record,sortedkeys,valid,out_h,out_a,errors,scratch,state,mask);}
extern "C" __global__ void ncc_e2_rw_finish(I B,I O,I H,I K,I G,I T,const I*bodyoffsets,const I*edgeoffsets,const I*originalblocks,const I*edgeblocks,const I*edges,const I*blocks,const unsigned char*allocated_valid,const U*errors,I*total,unsigned char*valid,I*boundaries,I*functions,U*alloc_status){ncc_e2_rw_finish_impl(B,O,H,K,G,T,bodyoffsets,edgeoffsets,originalblocks,edgeblocks,edges,blocks,allocated_valid,errors,total,valid,boundaries,functions,alloc_status);}
