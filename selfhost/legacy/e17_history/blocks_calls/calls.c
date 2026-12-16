/* E37 structured_plan: CST argument separators, ancestor contraction,
 * stable segmented order of argument roots. Reconstructed for E17ad. */
#include "compiler/middleend/expressions_plan_emit_plan_masks/plan_common.h"
static int ncc_dev_e17i_sep(I N,I M,I base,I b,I i,const I*ac,const I*info,const I*desc,const I*cst){
 if(i<0||i>=ac[b]||i>=N)return 0;
 I o=base+i;const I*d=info+14*o;
 return d[0]&&d[1]==2&&d[3]==2&&cst[6*(b*M+imin(imax(desc[4*o],0),M-1))]==16;
}
void ncc_e17i_call_seed(I N,I M,const I*ac,const I*nodes,const I*info,const I*desc,const I*cst,I*sep,I*q){
 I b=batch_id(),i=lane_id();if(i>=N)return;I base=b*N,o=base+i,p=nodes[9*o+4];
 sep[o]=ncc_dev_e17i_sep(N,M,base,b,i,ac,info,desc,cst);
 q[o]=i<ac[b]&&ncc_dev_e17i_sep(N,M,base,b,p,ac,info,desc,cst)?p:i;
}
void ncc_e17i_call_owner(I N,const I*ac,const I*nodes,const I*info,const I*reference,const I*dfs,const I*sep,const I*q,I*owner,I*keys){
 I b=batch_id(),i=lane_id();if(i>=N)return;I base=b*N,o=base+i,j=q[o],p=nodes[9*(base+j)+4];
 I pa=base+imax(p,0);const I*d=info+14*pa;I x=d[4],r=reference[3*(base+x)+1];
 int live=i<ac[b]&&p>=0&&p<ac[b]&&d[0]&&d[1]==6&&d[3]>=1&&j!=x&&nodes[9*(base+x)]==14&&r>=0&&r<ac[b]&&nodes[9*(base+r)]==21;
 owner[o]=live?p:-1;
 I stride=2*N+2;
 keys[o]=live&&!sep[o]?p*stride+dfs[2*o]:N*stride+i;
}
void ncc_e17i_call_count(I N,const I*sep,const I*owner,const I*aperm,I*argc,I*start){
 I b=batch_id(),i=lane_id();if(i>=N)return;I base=b*N,j=aperm[base+i],p=owner[base+j];
 if(p<0||sep[base+j])return;
 ncc_dev_e17c_add(argc+base+p,1);
 if(i==0||owner[base+aperm[base+i-1]]!=p||sep[base+aperm[base+i-1]])start[base+p]=i;
}
