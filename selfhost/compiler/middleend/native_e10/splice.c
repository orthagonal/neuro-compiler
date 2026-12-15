#include "legacy/e17_history/native_e2/device.h"
/* Replacement of a certified complete function only. Existing general machine
 * layout has 16-byte function alignment, symbolic inter-function references,
 * and intra-function relative branches. Preserve all original relocations. */
static I ncc_dev_e10_align(I n){return (n+15)/16*16;}
static I ncc_dev_e10_owner(const I*base,I F,I at){I lo=0,hi=F;while(lo<hi){I m=lo+(hi-lo)/2;if(base[m+1]<=at)lo=m+1;else hi=m;}return lo;}
void ncc_e10_pick(I B,I F,I M,I TEXT,int C,const I*base,const I*size,const I*rp,const I*rela,const U*ms,const unsigned char*valid,const U*eligible,const int*len,I*ns,U*use){I q=lane_id();if(q>=B*F)return;I b=q/F,f=q%F;ns[q]=0;use[q]=0;if(ms[b]||!valid[b])return;ns[q]=size[q];if(!eligible[q]||len[q]<=0||len[q]>C*64||len[q]>=size[q])return;const I*p=base+b*(F+1);I a=p[f],z=p[f+1],n=rp[b*(M+1)+M];if(a<0||z<a||z>TEXT||n<0||n>M||size[q]>z-a)return;for(I i=0;i<n;i++){I at=rela[(b*M+i)*4];if(at>=a&&at<z)return;}use[q]=1;ns[q]=len[q];}
void ncc_e10_bases(I B,I F,const I*ns,I*base){I q=lane_id();if(q>=B*(F+1))return;I b=q/(F+1),f=q%(F+1),s=0,last=-1;for(I j=0;j<F;j++)if(ns[b*F+j]>0)last=j;for(I j=0;j<f;j++)s+=j==last?ns[b*F+j]:ncc_dev_e10_align(ns[b*F+j]);base[q]=s;}
void ncc_e10_text(I B,I F,I TEXT,int C,const I*oldbase,const I*base,const I*size,const U*use,const unsigned char*old,const unsigned char*codes,unsigned char*out){I q=lane_id();if(q>=B*TEXT)return;I b=q/TEXT,j=q%TEXT;const I*p=base+b*(F+1);out[q]=0;if(j>=p[F])return;I f=ncc_dev_e10_owner(p,F,j);if(f>=F)return;I k=j-p[f];if(k>=size[b*F+f])out[q]=144;else if(use[b*F+f])out[q]=codes[(b*F+f)*C*64+k];else out[q]=old[b*TEXT+oldbase[b*(F+1)+f]+k];}
void ncc_e10_rela(I B,I F,I M,const I*oldbase,const I*base,const I*rp,const I*old,const U*ms,const unsigned char*valid,I*out){I q=lane_id();if(q>=B*M)return;I b=q/M,i=q%M;if(ms[b]||!valid[b])return;I n=rp[b*(M+1)+M];if(i>=n)return;const I*p=oldbase+b*(F+1);I at=old[q*4],f=ncc_dev_e10_owner(p,F,at);if(f>=F)return;out[q*4]=at-p[f]+base[b*(F+1)+f];for(int k=1;k<4;k++)out[q*4+k]=old[q*4+k];}

/* Win64 whole-function adapter: R19 produces a proven SysV leaf plan. Rename
 * only actual register operands, pin arguments and result, require an injective
 * mapping to Win64 volatile GPRs. Reject stack operations and unsupported rows.
 * This is a device-side target binding, not a different optimization model. */
static int ncc_dev_bx_roles(const I*r){
 I op=r[0];if(op==201)return 0;
 switch(op){
 case 3:case 134:case 128:case 129:case 30:case 31:case 130:
 case 107:case 108:case 114:case 115:case 116:case 117:case 118:case 119:case 120:return 1;
 case 7:case 8:case 9:case 14:case 15:case 16:return 5;
 case 200:case 135:case 109:case 122:case 123:case 132:case 125:case 137:case 138:return 3;
 case 121:case 126:case 127:case 139:return 7;
 case 124:return (r[5]>>32)!=0&&r[4]>=0?7:3;
 default:return -1; /* includes push/pop materialization (131) */
 }
}
void ncc_bx_winplan(int B,int stride,const int*original_len,I*rows,int*mask,int*ok){
 I g=lane_id();if(g>=B)return;ok[g]=0;if(original_len[g]<=0)return;
 int used=0,ret=0,map[16];for(int k=0;k<16;k++)map[k]=-1;
 const int allowed=0xfc7; /* SysV R19 registers 0,1,2,6,7,8,9,10,11 */
 for(int j=0;j<stride;j++)if(mask[g*stride+j]){I*r=rows+6*(g*stride+j);int roles=ncc_dev_bx_roles(r);if(roles<0||ret)return;if(r[0]==201){ret=1;continue;}for(int k=0;k<3;k++)if(roles&(1<<k)){I q=r[2+k];if(q<0||q>=16||!(allowed&(1<<q)))return;used|=1<<q;}}
 if(!ret)return;map[0]=0;map[7]=1;map[6]=2;int occupied=7;
 for(int k=8;k<=11;k++)if(used&(1<<k)){map[k]=k;occupied|=1<<k;}
 for(int k=1;k<=2;k++)if(used&(1<<k)){int a=8;while(a<=11&&(occupied&(1<<a)))a++;if(a>11)return;map[k]=a;occupied|=1<<a;}
 for(int j=0;j<stride;j++)if(mask[g*stride+j]){I*r=rows+6*(g*stride+j);int roles=ncc_dev_bx_roles(r);for(int k=0;k<3;k++)if(roles&(1<<k))r[2+k]=map[r[2+k]];}
 ok[g]=1;
}
/* Re-encoding may change instruction lengths (REX prefixes). Validate the new
 * sizes independently, retaining the original R19 cost/encoding check first. */
void ncc_bx_win_offsets(int B,int stride,const int*size,const int*ok,int*offset,int*len){
 I g=lane_id();if(g>=B)return;int n=0,valid=ok[g];for(int j=0;j<stride;j++){int v=size[g*stride+j];offset[g*stride+j]=n;if(v<0||v>32){valid=0;v=0;}n+=v;}len[g]=valid&&n>0&&n<=stride*32?n:-1;
}
/* The replacement plan is a leaf using only volatile registers and no stack
 * operations. Its unwind record is version 1, zero codes, no frame register. */
void ncc_bx_leaf_unwind(I F,I stride,const U*used,unsigned char*unwind){I j=lane_id();if(j>=F*stride)return;I f=j/stride;if(used[f])unwind[j]=(unsigned char)(j%stride==0?1:0);}
