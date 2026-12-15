/* E37 graph_closure.chain_closure integration: adapt the active SSA buffers
 * to the original E17AR int64 seed and gated edge contract. No host reads.
 * kind: 0 reach, 1 undefined, 2 live. Inactive edges use valid ID 0 + gate 0.
 * E17AR kernels, model weights and all old PTX are unchanged. */
#include "legacy/e17_history/native_e2/device.h"
void ncc_e15_chain_seed(I N,const U*in,const U*err,I*out){
 I j=lane_id();if(j<N)out[j]=*err?0:(I)(in[j]!=0);
}
void ncc_e15_chain_edges(I kind,I N,I Q,I G,I P,I D,I DN,
 const I*counts,const I*edges,const I*pp,const I*phi,const I*dp,
 const I*ds,const I*dd,const unsigned char*active,U*err,I*src,I*dst,I*gate){
 I j=lane_id();if(j>=Q)return;src[j]=dst[j]=gate[j]=0;if(*err)return;
 I a=0,b=0,on=0;
 if(kind==0){I count=counts[4];if(count<0||count>G){ncc_ptx_atomic_or_u32(err,4);return;}
  if(j<count){a=edges[2*j];b=edges[2*j+1];on=1;}}
 else if(kind==2&&j<D){I count=dp[DN];if(count<0||count>D){ncc_ptx_atomic_or_u32(err,128);return;}
  if(j<count){a=ds[j];b=dd[j];on=1;}}
 else {I k=kind==2?j-D:j,count=pp[G];if(count<0||count>P){ncc_ptx_atomic_or_u32(err,16);return;}
  if(k<count){a=phi[3*k+(kind==1?2:0)];b=phi[3*k+(kind==1?0:2)];on=1;}}
 if(!on)return;
 if(a<0||a>=N||b<0||b>=N){ncc_ptx_atomic_or_u32(err,kind==0?4:kind==1?32:256);return;}
 if(kind==2&&(!active[a]||!active[b]))return;
 src[j]=a;dst[j]=b;gate[j]=1;
}
void ncc_e15_chain_publish(I N,U bit,const I*in,const U*status,U*out,U*err){
 I j=lane_id();if(j>=N)return;if(*status){if(!j)ncc_ptx_atomic_or_u32(err,bit);out[j]=0;return;}out[j]=in[j]!=0;
}
