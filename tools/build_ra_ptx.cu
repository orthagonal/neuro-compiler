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
#define ncc_e2_ra_definitions ncc_e2_ra_definitions_impl
#define ncc_e2_ra_uses ncc_e2_ra_uses_impl
#define ncc_e2_ra_edge_count ncc_e2_ra_edge_count_impl
#define ncc_e2_ra_edge_scatter ncc_e2_ra_edge_scatter_impl
#define ncc_e2_ra_phi_uses ncc_e2_ra_phi_uses_impl
#define ncc_e2_ra_live_round ncc_e2_ra_live_round_impl
#define ncc_e2_ra_live_check ncc_e2_ra_live_check_impl
#define ncc_e2_ra_interval_hulls ncc_e2_ra_interval_hulls_impl
#define ncc_e2_ra_candidates ncc_e2_ra_candidates_impl
#define ncc_e2_ra_choose ncc_e2_ra_choose_impl
#define ncc_e2_ra_filter_prepare ncc_e2_ra_filter_prepare_impl
#define ncc_e2_ra_filter_apply ncc_e2_ra_filter_apply_impl
#define ncc_e2_ra_reuse_mark ncc_e2_ra_reuse_mark_impl
#define ncc_e2_ra_reuse_keys ncc_e2_ra_reuse_keys_impl
#define ncc_e2_ra_reuse_heads ncc_e2_ra_reuse_heads_impl
#define ncc_e2_ra_reuse_map ncc_e2_ra_reuse_map_impl
#define ncc_e2_ra_phi_prepare ncc_e2_ra_phi_prepare_impl
#define ncc_e2_ra_phi_heads ncc_e2_ra_phi_heads_impl
#define ncc_e2_ra_phi_rank ncc_e2_ra_phi_rank_impl
#define ncc_e2_ra_phi_keys ncc_e2_ra_phi_keys_impl
#define ncc_e2_ra_phi_map ncc_e2_ra_phi_map_impl
#define ncc_e2_ra_apply_map ncc_e2_ra_apply_map_impl
#define ncc_e2_ra_merge ncc_e2_ra_merge_impl
#define ncc_e2_ra_layout_records ncc_e2_ra_layout_records_impl
#define ncc_e2_ra_group_starts ncc_e2_ra_group_starts_impl
#define ncc_e2_ra_layout_finish ncc_e2_ra_layout_finish_impl
#define ncc_e2_ra_direct_mask ncc_e2_ra_direct_mask_impl
#include "../selfhost/legacy/e17_history/native_e2/ra.c"
#undef ncc_e2_ra_definitions
#undef ncc_e2_ra_uses
#undef ncc_e2_ra_edge_count
#undef ncc_e2_ra_edge_scatter
#undef ncc_e2_ra_phi_uses
#undef ncc_e2_ra_live_round
#undef ncc_e2_ra_live_check
#undef ncc_e2_ra_interval_hulls
#undef ncc_e2_ra_candidates
#undef ncc_e2_ra_choose
#undef ncc_e2_ra_filter_prepare
#undef ncc_e2_ra_filter_apply
#undef ncc_e2_ra_reuse_mark
#undef ncc_e2_ra_reuse_keys
#undef ncc_e2_ra_reuse_heads
#undef ncc_e2_ra_reuse_map
#undef ncc_e2_ra_phi_prepare
#undef ncc_e2_ra_phi_heads
#undef ncc_e2_ra_phi_rank
#undef ncc_e2_ra_phi_keys
#undef ncc_e2_ra_phi_map
#undef ncc_e2_ra_apply_map
#undef ncc_e2_ra_merge
#undef ncc_e2_ra_layout_records
#undef ncc_e2_ra_group_starts
#undef ncc_e2_ra_layout_finish
#undef ncc_e2_ra_direct_mask
#undef void
#undef static
extern "C" __global__ void ncc_e2_ra_definitions(I O,I V,I K,I F,const I*count,const I*h,const U*prod,const U*mir,U*status,I*begin,I*end,I*owner,I*block,I*bank,I*width,I*first,I*last,I*object_size,I*object_owner){ncc_e2_ra_definitions_impl(O,V,K,F,count,h,prod,mir,status,begin,end,owner,block,bank,width,first,last,object_size,object_owner);}
extern "C" __global__ void ncc_e2_ra_uses(I C,I O,I V,I K,I W,const I*count,const I*h,const I*ops,const I*args,const I*defpos,const I*defblock,const U*prod,const U*mir,const U*status,I*begin,I*end,U*use,U*defs,I*object_size,I*object_owner,U*errors){ncc_e2_ra_uses_impl(C,O,V,K,W,count,h,ops,args,defpos,defblock,prod,mir,status,begin,end,use,defs,object_size,object_owner,errors);}
extern "C" __global__ void ncc_e2_ra_edge_count(I G,I K,const I*counts,const I*edges,const I*blocks,const U*prod,const U*mir,const U*status,I*degrees,U*errors){ncc_e2_ra_edge_count_impl(G,K,counts,edges,blocks,prod,mir,status,degrees,errors);}
extern "C" __global__ void ncc_e2_ra_edge_scatter(I G,I K,const I*counts,const I*edges,const I*ptr,I*cursor,I*successors,const U*prod,const U*mir,const U*status){ncc_e2_ra_edge_scatter_impl(G,K,counts,edges,ptr,cursor,successors,prod,mir,status);}
extern "C" __global__ void ncc_e2_ra_phi_uses(I P,I C,I V,I K,I W,const I*counts,const I*phi,const I*rows,const unsigned char*live,const I*defpos,const I*first,const I*last,const U*prod,const U*mir,const U*status,I*begin,I*end,U*edge_use,U*errors){ncc_e2_ra_phi_uses_impl(P,C,V,K,W,counts,phi,rows,live,defpos,first,last,prod,mir,status,begin,end,edge_use,errors);}
extern "C" __global__ void ncc_e2_ra_live_round(I K,I G,I W,const I*ptr,const I*succ,const U*use,const U*defs,const U*eu,const U*prod,const U*mir,const U*status,const U*old,U*next,U*out){ncc_e2_ra_live_round_impl(K,G,W,ptr,succ,use,defs,eu,prod,mir,status,old,next,out);}
extern "C" __global__ void ncc_e2_ra_live_check(I K,I W,const U*old,const U*next,const U*prod,const U*mir,const U*status,U*errors){ncc_e2_ra_live_check_impl(K,W,old,next,prod,mir,status,errors);}
extern "C" __global__ void ncc_e2_ra_interval_hulls(I K,I V,I W,const U*li,const U*lo,const I*first,const I*last,const I*owner,I*begin,I*end){ncc_e2_ra_interval_hulls_impl(K,V,W,li,lo,first,last,owner,begin,end);}
extern "C" __global__ void ncc_e2_ra_candidates(I pass,I O,I V,const I*begin,const I*end,const I*owner,const I*bank,const I*home,const I*calls,const U*prod,const U*mir,const U*status,I*keys,I*endkeys,I*candidate,I*cross,I*existing){ncc_e2_ra_candidates_impl(pass,O,V,begin,end,owner,bank,home,calls,prod,mir,status,keys,endkeys,candidate,cross,existing);}
extern "C" __global__ void ncc_e2_ra_choose(I O,I V,const I*perm,const I*sortedkeys,const I*prefix_end,const I*suffix_start,const I*endkeys,const I*begin,const I*owner,const I*candidate,I*home){ncc_e2_ra_choose_impl(O,V,perm,sortedkeys,prefix_end,suffix_start,endkeys,begin,owner,candidate,home);}
extern "C" __global__ void ncc_e2_ra_filter_prepare(I V,const I*sortedkeys,const I*perm,const I*ordered_end,const I*home,I*out){ncc_e2_ra_filter_prepare_impl(V,sortedkeys,perm,ordered_end,home,out);}
extern "C" __global__ void ncc_e2_ra_filter_apply(I V,const I*sortedkeys,const I*perm,I*ordered_end,const I*suffix,const I*home,I*candidate){ncc_e2_ra_filter_apply_impl(V,sortedkeys,perm,ordered_end,suffix,home,candidate);}
extern "C" __global__ void ncc_e2_ra_reuse_mark(I P,I C,const I*phi,const I*counts,I*mark){ncc_e2_ra_reuse_mark_impl(P,C,phi,counts,mark);}
extern "C" __global__ void ncc_e2_ra_reuse_keys(I O,I V,I K,I C,I P,const I*owner,const I*block,const I*begin,const I*end,const I*home,const I*first,const I*last,const I*mark,const I*rows,const I*bank,const I*width,const I*object_size,const I*object_owner,const I*phi,const unsigned char*live,const I*counts,I*keys,I*group,I*valid){ncc_e2_ra_reuse_keys_impl(O,V,K,C,P,owner,block,begin,end,home,first,last,mark,rows,bank,width,object_size,object_owner,phi,live,counts,keys,group,valid);}
extern "C" __global__ void ncc_e2_ra_reuse_heads(I V,const I*sorted,const I*perm,const I*group,const I*valid,const I*begin,const I*end,I*seed){ncc_e2_ra_reuse_heads_impl(V,sorted,perm,group,valid,begin,end,seed);}
extern "C" __global__ void ncc_e2_ra_reuse_map(I V,const I*perm,const I*root,I*map,I*keep){ncc_e2_ra_reuse_map_impl(V,perm,root,map,keep);}
extern "C" __global__ void ncc_e2_ra_phi_prepare(I C,I P,I K,I V,const I*phi,const I*rows,const unsigned char*live,const I*owner,const I*home,const I*counts,unsigned char*good,I*keys){ncc_e2_ra_phi_prepare_impl(C,P,K,V,phi,rows,live,owner,home,counts,good,keys);}
extern "C" __global__ void ncc_e2_ra_phi_heads(I P,const I*sorted,const I*perm,I*seed){ncc_e2_ra_phi_heads_impl(P,sorted,perm,seed);}
extern "C" __global__ void ncc_e2_ra_phi_rank(I P,const I*perm,const I*root,I*rank){ncc_e2_ra_phi_rank_impl(P,perm,root,rank);}
extern "C" __global__ void ncc_e2_ra_phi_keys(I C,I P,I V,const I*phi,const I*owner,const unsigned char*good,const I*rank,I*keys){ncc_e2_ra_phi_keys_impl(C,P,V,phi,owner,good,rank,keys);}
extern "C" __global__ void ncc_e2_ra_phi_map(I P,const I*perm,const I*root,const unsigned char*good,I*map,unsigned char*keep){ncc_e2_ra_phi_map_impl(P,perm,root,good,map,keep);}
extern "C" __global__ void ncc_e2_ra_apply_map(I N,I R,I base,const I*map,I*record){ncc_e2_ra_apply_map_impl(N,R,base,map,record);}
extern "C" __global__ void ncc_e2_ra_merge(I B,U*status,U*errors){ncc_e2_ra_merge_impl(B,status,errors);}
extern "C" __global__ void ncc_e2_ra_layout_records(I C,I V,I P,I F,I R,const I*owner,const I*home,const I*bank,const I*width,const I*object_size,const I*object_owner,const I*phi,const I*rows,const unsigned char*live,const I*counts,const I*spill_keep,const unsigned char*phi_keep,I*keys,I*size){ncc_e2_ra_layout_records_impl(C,V,P,F,R,owner,home,bank,width,object_size,object_owner,phi,rows,live,counts,spill_keep,phi_keep,keys,size);}
extern "C" __global__ void ncc_e2_ra_group_starts(I C,I V,I R,I F,const I*keys,const I*offsets,I*base,I*object_first){ncc_e2_ra_group_starts_impl(C,V,R,F,keys,offsets,base,object_first);}
extern "C" __global__ void ncc_e2_ra_layout_finish(I C,I V,I P,I F,I R,I O,I K,const I*perm,const I*keys,const I*offsets,const I*base,const I*object_first,const I*home,const I*owner,const I*bank,const I*width,const I*object_size,const I*object_owner,const I*h,const I*ops,const I*count,const I*phi,const I*rows,const unsigned char*live,const I*counts,const U*prod,const U*mir,U*status,I*record_offset,I*frame,I*saved,unsigned char*tied,I*moves,unsigned char*move_mask){ncc_e2_ra_layout_finish_impl(C,V,P,F,R,O,K,perm,keys,offsets,base,object_first,home,owner,bank,width,object_size,object_owner,h,ops,count,phi,rows,live,counts,prod,mir,status,record_offset,frame,saved,tied,moves,move_mask);}
extern "C" __global__ void ncc_e2_ra_direct_mask(I C,I V,I P,I K,I R,const I*phi,const I*rows,const I*counts,const I*home,const I*bank,const I*width,const I*record,unsigned char*move_mask,const U*prod,const U*mir,const U*status){ncc_e2_ra_direct_mask_impl(C,V,P,K,R,phi,rows,counts,home,bank,width,record,move_mask,prod,mir,status);}
