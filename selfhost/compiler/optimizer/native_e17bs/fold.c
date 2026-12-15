/* Original G4B12 three-row private-reload fold. The E7 metadata producer
 * independently establishes stack slot provenance; no memory aliases are
 * inferred from untrusted opcode names. Preserve label indices. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
static int ncc_dev_bs_reg(const I*x){return x[0]==1&&x[1]>=0&&x[1]<16&&x[1]!=4&&x[1]!=5&&(x[2]==32||x[2]==64)&&x[3]==-1&&x[4]==1&&!x[5]&&x[6]==-1;}
static int ncc_dev_bs_plain(const I*h,const I*a){const I*n=a+14;return !h[3]&&h[4]==-1&&!h[5]&&h[6]==-1&&!n[0]&&!n[1]&&!n[2]&&n[3]==-1&&n[4]==1&&!n[5]&&n[6]==-1;}
void ncc_bs_fold_candidates(I M,const I*h,const I*o,const I*count,const B*valid,const U*status,const I*entry,const B*clean,const B*ld,const B*rr,B*take){I b=batch_id(),j=lane_id();if(j>=M)return;I z=b*M+j;take[z]=0;if(!valid[b]||status[b]||count[b]<3||count[b]>M||j+2>=count[b]||!ld[z]||entry[z]||entry[z+1]||entry[z+2])return;const I*a=o+21*z,*c=h+8*(z+1),*d=a+21,*e=d+7,*k=c+8,*ka=d+21,*kb=ka+7;I scratch=a[1],op=c[0];if((scratch!=10&&scratch!=11)||(op!=1&&op!=4&&op!=27&&op!=42&&op!=78&&op!=105&&op!=113)||!ncc_dev_bs_plain(c,d)||!ncc_dev_bs_reg(d)||!ncc_dev_bs_reg(e)||d[1]==scratch||e[1]!=scratch||d[2]!=e[2]||e[2]!=a[2]||h[8*z+1]!=c[1]||c[1]!=k[1])return;int imm=clean[z+2]&&ncc_dev_bs_plain(k,ka)&&ncc_dev_bs_reg(ka)&&kb[0]==2&&!kb[1]&&!kb[2]&&kb[3]==-1&&kb[4]==1&&kb[6]==-1;int kill=((rr[z+2]&&kb[1]!=scratch)||ld[z+2]||imm)&&ncc_dev_bs_reg(ka)&&ka[1]==scratch;take[z]=kill;}
void ncc_bs_fold_commit(I M,const B*take,I*h,I*o){I b=batch_id(),j=lane_id();if(j>=M)return;I z=b*M+j;if(take[z]&&(!j||!take[z-1])&&(j<2||!take[z-2])){for(int k=0;k<7;k++)o[21*(z+1)+7+k]=o[21*z+7+k];h[8*z]=-1;}}
/* SysV has no callee-preserved XMM registers; the common layout pass gathers
 * every assigned home for Win64. Filter by the actual target ABI. */
void ncc_bs_sysv_frame(I F,I*saved){I f=lane_id();if(f<F)saved[batch_id()*F+f]&=(1LL<<3)|(15LL<<12);}
