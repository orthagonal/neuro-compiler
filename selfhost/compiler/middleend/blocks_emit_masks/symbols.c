/* Source-derived symbol adapter. Scalar Plan rejects static/global objects,
 * pointers and calls; no external references can be introduced by this route. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
void ncc_e17d_names(I N,I T,I S,I F,I L,const I*counts,const I*origins,const I*desc,const I*lex,const B*src,B*names,I*bind,I*dc){I b=batch_id(),i=lane_id();if(i<F){B*out=names+(b*F+i)*L;out[0]=0;bind[b*F+i]=1;if(i<counts[b*6+1]){I a=origins[b*F+i];if(a>=0&&a<N){I t=desc[(b*N+a)*4+2];if(t>=0&&t<T){I l=lex[(b*T+t)*4],r=lex[(b*T+t)*4+1];if(l>=0&&r>l&&r<=S&&r-l<L){for(I j=l;j<r;j++)out[j-l]=src[b*S+j];out[r-l]=0;}}}}}if(i==0)for(int j=0;j<3;j++)dc[3*b+j]=0;}
/* All counts are checked on the device; no CPU-sized compaction. Input and
 * destination share row numbering; the host supplies static capacity limits. */
void ncc_e17d_capacity(I K,I F,I V,I E,I G,const I*in,I*out){I b=batch_id(),i=lane_id();if(i)return;const I*c=in+6*b;I*d=out+6*b;int ok=c[0]>=0&&c[0]<=K&&c[1]>=0&&c[1]==F&&c[2]>=0&&c[2]<=V&&c[3]>=0&&c[3]<=E&&c[4]>=0&&c[4]<=G&&c[5]==1;for(int j=0;j<6;j++)d[j]=ok?c[j]:0;}
