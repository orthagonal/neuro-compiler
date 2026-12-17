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
#define ncc_e2_ra_merge ncc_e2_ra_merge_impl
#define ncc_e2_ra_layout_records ncc_e2_ra_layout_records_impl
#define ncc_e2_ra_group_starts ncc_e2_ra_group_starts_impl
#define ncc_e2_ra_layout_finish ncc_e2_ra_layout_finish_impl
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
#undef ncc_e2_ra_merge
#undef ncc_e2_ra_layout_records
#undef ncc_e2_ra_group_starts
#undef ncc_e2_ra_layout_finish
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
extern "C" __global__ void ncc_e2_ra_merge(I B,U*status,U*errors){ncc_e2_ra_merge_impl(B,status,errors);}
extern "C" __global__ void ncc_e2_ra_layout_records(I C,I V,I P,I F,I R,const I*owner,const I*home,const I*object_size,const I*object_owner,const I*phi,const I*rows,const unsigned char*live,const I*counts,I*keys,I*size){ncc_e2_ra_layout_records_impl(C,V,P,F,R,owner,home,object_size,object_owner,phi,rows,live,counts,keys,size);}
extern "C" __global__ void ncc_e2_ra_group_starts(I C,I V,I R,I F,const I*keys,const I*offsets,I*base,I*object_first){ncc_e2_ra_group_starts_impl(C,V,R,F,keys,offsets,base,object_first);}
extern "C" __global__ void ncc_e2_ra_layout_finish(I C,I V,I P,I F,I R,I O,const I*perm,const I*keys,const I*offsets,const I*base,const I*object_first,const I*home,const I*owner,const I*h,const I*ops,const I*count,const I*phi,const I*rows,const unsigned char*live,const I*counts,const U*prod,const U*mir,U*status,I*record_offset,I*frame,I*saved,unsigned char*tied,I*moves,unsigned char*move_mask){ncc_e2_ra_layout_finish_impl(C,V,P,F,R,O,perm,keys,offsets,base,object_first,home,owner,h,ops,count,phi,rows,live,counts,prod,mir,status,record_offset,frame,saved,tied,moves,move_mask);}
