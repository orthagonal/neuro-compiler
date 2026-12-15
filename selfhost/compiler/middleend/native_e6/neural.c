/* N15 shared scorer, original N17/N18 checkpoints. Ordered prefix compaction
 * is equivalent to ordered topk for the selected mask. Bounded activations. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
void ncc_e6_flags(I L,const B*candidate,I*flags){I b=batch_id(),i=lane_id();if(i<L)flags[b*L+i]=candidate[b*L+i]!=0;}
void ncc_e6_layer1(I L,I K,const B*candidate,const I*prefix,const float*x,const float*w,float*h){I b=batch_id(),j=lane_id(),i=j/32,k=j%32;if(i>=L||prefix[b*L+L-1]>K||!candidate[b*L+i])return;I p=prefix[b*L+i]-1;float s=w[768+k];for(I a=0;a<24;a++)s=s+x[(b*L+i)*24+a]*w[k*24+a];h[(b*K+p)*32+k]=s>0.0f?s:0.0f;}
void ncc_e6_layer2(I L,I K,const I*prefix,const float*h,const float*w,float*g){I b=batch_id(),j=lane_id(),i=j/16,k=j%16;if(i>=K||prefix[b*L+L-1]>K||i>=prefix[b*L+L-1])return;float s=w[1312+k];for(I a=0;a<32;a++)s=s+h[(b*K+i)*32+a]*w[800+k*32+a];g[(b*K+i)*16+k]=s>0.0f?s:0.0f;}
void ncc_e6_layer3(I L,I K,const I*prefix,const float*g,const float*w,float*score){I b=batch_id(),i=lane_id();if(i>=K||prefix[b*L+L-1]>K||i>=prefix[b*L+L-1])return;float s=w[1344];for(I a=0;a<16;a++)s=s+g[(b*K+i)*16+a]*w[1328+a];score[b*K+i]=s;}
void ncc_e6_choose(I L,I K,I lookup,const B*candidate,const B*legal,const I*prefix,const float*score,B*take){I b=batch_id(),i=lane_id();if(i>=L)return;I q=b*L+i;take[q]=candidate[q]&&legal[q]&&(lookup||(prefix[b*L+L-1]<=K&&score[b*K+prefix[q]-1]>=0.0f));}
/* Generic learned edit VM. Caller certifies disjoint destinations, snapshot
 * is immutable for the operation. No optimization dispatch. */
void ncc_e6_edit_i64(I L,I K,I stride,I field,const I*op,const I*dest,const I*src,const I*role,const B*mask,const I*snapshot,I*table){I b=batch_id(),i=lane_id();if(i>=K||!mask[b*K+i])return;I q=b*K+i,d=dest[q];if(d<0||d>=L)return;I v=op[1];if(op[0]==1){I s=src[q];s=imax(0,imin(s,L-1));v=snapshot[(b*L+s)*stride+field];}if(op[0]==2)v=role[q]*op[2]+op[3];table[(b*L+d)*stride+field]=v;}
void ncc_e6_edit_u8(I L,I K,const I*op,const I*dest,const I*src,const I*role,const B*mask,const B*snapshot,B*table){I b=batch_id(),i=lane_id();if(i>=K||!mask[b*K+i])return;I q=b*K+i,d=dest[q];if(d<0||d>=L)return;I v=op[1];if(op[0]==1){I s=src[q];s=imax(0,imin(s,L-1));v=snapshot[b*L+s];}if(op[0]==2)v=role[q]*op[2]+op[3];table[b*L+d]=(B)v;}
