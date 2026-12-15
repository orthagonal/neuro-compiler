/* R11 train.collect_defuse feature transformation. One lane per window row;
 * matching and certificates are separate from the neural heads. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
static int digit(B c){return c>='0'&&c<='9';}
static int word(B c){return digit(c)||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
void ncc_bc_normalize(I N,I L,const I*count,const I*length,const B*raw,B*out,I*olen,U*bad){
 I b=batch_id(),j=lane_id();if(j>=N)return;I q=b*N+j;olen[q]=0;
 if(count[b]<1||count[b]>N){ncc_ptx_atomic_or_u32(bad+b,1);return;}if(j>=count[b])return;
 I n=length[q],p=0,k=0;const B*s=raw+q*L;B*d=out+q*L;
 if(n<1||n>L){ncc_ptx_atomic_or_u32(bad+b,1);return;}
 while(k<n){if(s[k]>=128){ncc_ptx_atomic_or_u32(bad+b,1);return;}
  if(s[k]=='%'&&k+1<n&&digit(s[k+1])){I e=k+2;while(e<n&&digit(s[e]))e++;I tail=e;
   if(e+1<n&&s[e]=='.'&&word(s[e+1])){e+=2;while(e<n&&word(s[e]))e++;}
   if(e+1<n&&s[e]==':'&&word(s[e+1])){I end=e+2;while(end<n&&word(s[end]))end++;
    d[p++]='%';d[p++]='V';for(I x=tail;x<end;x++)d[p++]=s[x];k=end;continue;}}
  d[p++]=s[k++];
 }olen[q]=p;
}
void ncc_bc_clear(I B,U*bad){I i=lane_id();if(i<B)bad[i]=0;}
/* log1p on nonnegative bounded integers: reduce to [1,2), then use the
 * atanh series (ratio <= 1/3), in binary64 before converting to float. */
static double log1p_int(I n){double x=(double)n+1.0;int e=0;while(x>=2.0){x*=0.5;e++;}double z=(x-1.0)/(x+1.0),z2=z*z,t=z,sum=z;for(int k=3;k<=43;k+=2){t*=z2;sum+=t/(double)k;}return 2.0*sum+(double)e*0.693147180559945309417232121458176568;}
/* Each site has its own candidate pair list. Only pairs for this destination
 * can contribute to opts, compatibility or a certificate. */
void ncc_bc_options(I Q,const I*dst,const I*pairs,const I*id,const I*proof,I*compatible,I*certified,I*binding,I*opts,U*bad){I b=batch_id(),c=lane_id();if(c>=6)return;I any=0,src=-1,n=0;
 for(I j=0;j<Q;j++){I q=b*Q+j,k=id[q];if(k<0||k>5||(k&&pairs[2*q]!=dst[b])){ncc_ptx_atomic_or_u32(bad+b,2);continue;}if(!k)continue;n++;if(k==c){any=1;if(proof&&proof[q]==1&&(src<0||pairs[2*q+1]<src))src=pairs[2*q+1];}}
 compatible[b*6+c]=any;certified[b*6+c]=src>=0;binding[b*6+c]=src;if(!c)opts[b]=n;
}
/* Metadata per site = [uses including definition, number of blocks,
 * definition position within block, block length]. */
void ncc_bc_extra(const I*meta,const I*opts,float*extra,U*bad){I b=batch_id(),j=lane_id();if(j>=8)return;const I*m=meta+b*4;float v=0;
 if(m[0]<1||m[0]>2147483647LL||m[1]<1||m[1]>2147483647LL||m[2]<0||m[3]<1||m[3]>2147483647LL||m[2]>=m[3])ncc_ptx_atomic_or_u32(bad+b,4);
 else if(j==0)v=(float)(log1p_int(m[0])/4.0);else if(j==1)v=(float)((double)opts[b]/8.0);else if(j==2)v=(float)(log1p_int(m[1])/5.0);else if(j==3)v=(float)((double)m[2]/(double)imax(1,m[3]-1));extra[b*8+j]=v;
}
void ncc_bc_bind(const I*joint,const I*binding,I*out){I b=batch_id(),j=lane_id();if(j>=4)return;I id=joint[b*4+j];out[b*4+j]=id>0&&id<6?binding[b*6+id]:-1;}
