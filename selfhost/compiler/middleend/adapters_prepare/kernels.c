#include "legacy/e17_history/native_e2/device.h"
/* envelope.py bounded_rows + the non-topology checks in resident.prepare_rows.
 * Duplicate sibling order stays with the existing sorted topology stage. */
void ncc_e17ar_envelope(I A,I C,I T,I S,const I*nodeptr,const I*cc,const I*tc,const I*nodes,const unsigned char*valid,const I*desc,const I*cst,const I*spell,const I*spans,U*status){
 I i=lane_id(),a=nodeptr[1],c=*cc,t=*tc;U bad=0;
 if(a>A||c>C)bad|=1;
 if(a<1||c<1||t<1||t>T)bad|=2;
 if(i==0&&(nodeptr[0]!=0||nodes[0]!=60||cst[0]!=81||cst[2]!=t||nodes[4]!=-1||cst[3]!=-1))bad|=4;
 if(i<A){if((valid[i]!=0)!=(i<a))bad|=8;if(i<a){I p=nodes[i*9+4],o=nodes[i*9+5];if(i&&(p<0||p>=i||o<0))bad|=16;I x=desc[i*4];if(x<0||x>=c)bad|=32;}}
 if(i<C&&i<c){const I*r=cst+i*6;if(i&&(r[3]<0||r[3]>=i||r[4]<0))bad|=16;if(r[1]<0||r[2]<r[1]||r[2]>t)bad|=64;}
 if(i<T&&i<t){const I*r=spans+i*2;if(r[0]<0||r[1]<=r[0]||r[1]>S||spell[i]<0||(i&&r[0]<spans[2*i-1]))bad|=128;}
 if(bad)ncc_ptx_atomic_or_u32(status,bad);
}
/* Direct functional-chain closure: scatter-add degree, scatter-max sole
 * predecessor, parallel doubling, join-only relaxation, original-edge residual.
 * Seed/gate are Boolean int64 per all three E37 SSA callers. */
void ncc_e17ar_seed(I N,const I*input,I*degree,I*sole,I*seed,U*status){I i=lane_id();if(i>=N)return;I x=input[i];degree[i]=sole[i]=0;seed[i]=x==1;if(x!=0&&x!=1)ncc_ptx_atomic_or_u32(status,1);}
static void ncc_dev_e17ar_max(I*p,I x){unsigned long long v=ncc_ptx_atomic_or_u64((unsigned long long*)p,0);while((I)v<x){unsigned long long old=ncc_ptx_atomic_cas_u64((unsigned long long*)p,v,(unsigned long long)x);if(old==v)return;v=old;}}
void ncc_e17ar_degree(I N,I E,const I*src,const I*dst,const I*gate,I*degree,I*sole,U*status){I i=lane_id();if(i>=E)return;I a=src[i],b=dst[i],g=gate[i];if(a<0||a>=N||b<0||b>=N||(g!=0&&g!=1)){ncc_ptx_atomic_or_u32(status,1);return;}if(g){ncc_ptx_atomic_add_u64((unsigned long long*)(degree+b),1);ncc_dev_e17ar_max(sole+b,a);}}
void ncc_e17ar_parent(I N,const I*degree,const I*sole,I*parent){I i=lane_id();if(i<N)parent[i]=degree[i]==1?sole[i]:i;}
void ncc_e17ar_double(I N,const I*parent,const I*seed,I*pn,I*sn){I i=lane_id();if(i<N){I p=parent[i];pn[i]=parent[p];sn[i]=imax(seed[i],seed[p]);}}
void ncc_e17ar_snapshot(I N,const I*seed,I*out){I i=lane_id();if(i<N)out[i]=seed[i];}
void ncc_e17ar_join(I N,I E,const I*src,const I*dst,const I*gate,const I*degree,const I*seed,I*out){I i=lane_id();if(i>=E)return;I a=src[i],b=dst[i];if(a>=0&&a<N&&b>=0&&b<N&&gate[i]==1&&degree[b]>1&&seed[a])ncc_dev_e17ar_max(out+b,1);}
void ncc_e17ar_gather(I N,const I*parent,const I*in,I*out){I i=lane_id();if(i<N)out[i]=imax(in[i],in[parent[i]]);}
void ncc_e17ar_residual(I N,I E,const I*src,const I*dst,const I*gate,const I*seed,U*status){I i=lane_id();if(i>=E)return;I a=src[i],b=dst[i];if(a>=0&&a<N&&b>=0&&b<N&&gate[i]==1&&seed[a]>seed[b])ncc_ptx_atomic_or_u32(status,2);}
