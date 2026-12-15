/* Original R13 normalized token-bank equality, constant-role binding and
 * proposal selection. Query canonicalization/semantic proof are distinct
 * production responsibilities. These kernels never write compiler IR. */
#include "legacy/e17_history/native_e2/device.h"
void ncc_bt_match(I B,I K,I L,I R,const I*q,const I*kind,const I*n,const I*pattern,const I*roles,const I*types,const I*first,const I*length,I*match){I b=batch_id(),k=lane_id();if(b>=B||k>=K)return;int ok=n[b]>=0&&n[b]<=L&&n[b]==length[k];for(I j=0;ok&&j<L;j++){I r=roles[k*L+j],x=q[b*L+j];if(r>=0){if(r>=R){ok=0;break;}I at=first[k*R+r];ok=at>=0&&at<L&&x>0&&x==q[b*L+at]&&kind[b*L+j]==types[k*L+j];}else ok=x==pattern[k*L+j];}match[b*K+k]=ok;}
void ncc_bt_select(I B,I K,const float*locator,const float*logits,const I*match,I*choice){I b=lane_id();if(b>=B)return;I best=-1;float score=0;if(locator[b]>0)for(I k=0;k<K;k++){float z=logits[b*K+k];if(match[b*K+k]&&z==z&&(best<0||z>score)){best=k;score=z;}}choice[b]=best;}
/* Bind arbitrary requested matching IDs. Caller receives the candidate, not
 * authorization to commit. Invalid IDs/roles yield length 0. */
void ncc_bt_bind(I B,I K,I L,I M,I R,const I*q,const I*match,const I*choice,const I*first,const I*target,const I*roles,const I*length,I*out,I*n){I b=batch_id(),j=lane_id();if(b>=B||j>=M)return;I k=choice[b],x=0;int ok=k>=0&&k<K&&match[b*K+k]&&length[k]>=0&&length[k]<=M;if(ok){I r=roles[k*M+j];if(r>=0){ok=r<R&&first[k*R+r]>=0&&first[k*R+r]<L;if(ok)x=q[b*L+first[k*R+r]];}else x=target[k*M+j];}out[b*M+j]=ok?x:0;if(!j)n[b]=ok?length[k]:0;}
