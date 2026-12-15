#include "legacy/e17_history/native_e2/device.h"
#include "b3/ops.h"
/* Original E10 projection, extended only to bit-preserving integer casts and
 * forward, unconditional straight-line CFGs. No new learned transformations. */
void ncc_e10_clear(I n,unsigned char*out){I j=lane_id();if(j<n)out[j]=0;}
static int ncc_dev_e10_width(I ty){return ty==6||ty==7?32:ty==8||ty==9?64:0;}
static int ncc_dev_e10_arity(I op){if(op==OP_arg||op==OP_const||op==OP_br)return 0;if(op==OP_neg||op==OP_not||op==OP_ret||op==OP_cast)return 1;if(op==OP_add||op==OP_sub||op==OP_mul||op==OP_and||op==OP_or||op==OP_xor||op==OP_shl||op==OP_lshr)return 2;return -1;}
static int ncc_dev_e10_take(const I*r,const unsigned char*live,I j){return r[7*j]==OP_arg||(live[j]&&r[7*j]!=OP_mem_start);}
static I ncc_dev_e10_constant(const I*r,const I*a,I j,int w){if(j<0||ncc_dev_e10_width(r[7*j+1])!=w)return -1;if(r[7*j]==OP_const)return j;if(r[7*j]==OP_cast){I x=a[32*j];if(x>=0&&x<j&&r[7*x]==OP_const&&ncc_dev_e10_width(r[7*x+1])==w)return x;}return -1;}
/* Admission certificate only: preserve the SUB node in the graph so the
 * existing R19 constant-folder/selector decides the resulting code. This
 * covers bounded complementary shift counts (e.g. 32-13), not variable
 * shifts, arbitrary signed arithmetic, or a new optimization transform. */
static int ncc_dev_e10_shift_count(const I*r,const I*a,I j,int w){
 I z=ncc_dev_e10_constant(r,a,j,w);if(z>=0)return r[z*7+5]>=0&&r[z*7+5]<w;
 if(j<0||r[7*j]!=OP_sub||ncc_dev_e10_width(r[7*j+1])!=w)return 0;
 I x=a[32*j],y=a[32*j+1];if(x<0||y<0||x>=j||y>=j)return 0;
 x=ncc_dev_e10_constant(r,a,x,w);y=ncc_dev_e10_constant(r,a,y,w);
 if(x<0||y<0)return 0;I u=r[7*x+5],v=r[7*y+5];
 return u>=0&&u<=w&&v>=0&&v<=u&&u-v<w;
}
/* One independent lane per source row. Rank is stable by SSA event row ID. */
void ncc_e10_rank(I B,I S,I F,const I*counts,const I*rows,const unsigned char*live,const U*producer,I*rank){I q=lane_id();if(q>=B*S)return;I b=q/S,j=q%S,n=counts[b*8],f=rows[q*7+3];rank[q]=-1;if(producer[b]||n<0||n>S||j>=n||f<0||f>=F)return;const I*r=rows+b*S*7;const unsigned char*l=live+b*S;if(!ncc_dev_e10_take(r,l,j))return;I k=0;for(I i=0;i<j;i++)if(r[i*7+3]==f&&ncc_dev_e10_take(r,l,i))k++;rank[q]=k;}
/* Admit <=2 homogeneous-width integer arguments, one return, no memory,
 * calls or live PHIs. Multiple blocks are allowed only when every block is
 * visited exactly once in forward order through one unconditional edge.
 * All cast nodes must be same-width constant conversions. Signed/unsigned
 * bit patterns are identical for the admitted operations on defined C inputs. */
void ncc_e10_meta(I B,I S,I F,I K,I E,int C,const I*counts,const I*rows,const I*args,const I*mem,const I*blocks,const I*order,const I*rank,const U*producer,U*eligible,int*count,int*width,const I*targets){
 I q=lane_id();if(q>=B*F)return;I b=q/F,f=q%F,n=counts[b*8],nl=counts[b*8+1],nb=counts[b*8+2],ne=counts[b*8+3],nf=counts[b*8+7];eligible[q]=0;count[q]=2;width[q]=32;
 if(producer[b]||n<0||n>S||nl<0||nl>n||ne<0||ne>E||ne!=n-nl||nb<0||nb>K||nf<0||nf>F||f>=nf)return;
 const I*r=rows+b*S*7,*a=args+b*S*32,*m=mem+b*S,*rk=rank+b*S,*bl=blocks+b*K*4,*tr=targets+b*S*2;
 I first=-1,last=-1;for(I k=0;k<nb;k++)if(bl[k*4]==f){if(first<0){first=k;if(bl[k*4+2]!=1)return;}else if(k!=last+1||bl[k*4+2])return;last=k;}if(first<0)return;
 for(I j=0;j<ne;j++)if(order[b*E+j]!=nl+j)return;
 I size=0,rets=0,retpos=-1,block=first;int w=0,am=0,terminated=0;
 for(I j=0;j<n;j++)if(rk[j]>=0&&r[7*j+3]==f){
  I op=r[7*j],ty=r[7*j+1],idx=r[7*j+5],bk=r[7*j+2];int ar=ncc_dev_e10_arity(op);
  if(ar<0||m[j]!=-1||rk[j]!=size||j<nl)return;
  if(bk!=block){if(!terminated||bk!=block+1||bk>last)return;block=bk;terminated=0;}
  if(terminated)return;size++;
  if(op==OP_ret){if(block!=last||tr[2*j]!=-1||tr[2*j+1]!=-1)return;rets++;retpos=rk[j];terminated=1;}
  else if(op==OP_br){if(block>=last||tr[2*j]!=block+1||tr[2*j+1]!=-1)return;terminated=1;}
  else{int nw=ncc_dev_e10_width(ty);if(!nw||(w&&nw!=w)||tr[2*j]!=-1||tr[2*j+1]!=-1)return;w=nw;}
  if(op==OP_arg){if(block!=first||idx<0||idx>1||(am&(1<<idx)))return;am|=1<<idx;}
  for(int k=0;k<32;k++){I x=a[j*32+k];if(k<ar){if(x<0||x>=j||rk[x]<0||r[x*7+3]!=f||r[x*7]==OP_ret||r[x*7]==OP_br||!ncc_dev_e10_width(r[x*7+1]))return;}else if(x!=-1)return;}
  if(op==OP_cast){I x=a[j*32];if(ncc_dev_e10_constant(r,a,j,w)!=x)return;}
  if((op==OP_shl||op==OP_lshr)&&!ncc_dev_e10_shift_count(r,a,a[j*32+1],w))return;
 }
 if(rets!=1||retpos!=size-1||size<2||size>C||!w||am==2||block!=last||!terminated)return;
 eligible[q]=1;count[q]=(int)size;width[q]=w;
}
/* Preserve original graph numbering. Proven branch rows become dead constant
 * placeholders; cast rows become the original exact constant bit pattern. */
void ncc_e10_pack(I B,I S,I F,int C,const I*counts,const I*rows,const I*args,const I*rank,const U*eligible,const int*width,int*op,int*w,long long*v,int*refs){I q=lane_id();if(q>=B*F*C)return;I g=q/C,j=q%C,b=g/F,f=g%F;op[q]=0;w[q]=width[g];v[q]=0;refs[2*q]=-1;refs[2*q+1]=-1;if(!eligible[g]){if(j==0)op[q]=OP_const;if(j==1){op[q]=OP_ret;refs[2*q]=0;}return;}const I*r=rows+b*S*7,*a=args+b*S*32,*rk=rank+b*S;for(I i=0;i<counts[b*8];i++)if(rk[i]==j&&r[i*7+3]==f){I x=r[i*7];if(x==OP_br)x=OP_const;else if(x==OP_cast){x=OP_const;v[q]=r[a[i*32]*7+5];}else if(x==OP_const||x==OP_arg)v[q]=r[i*7+5];op[q]=(int)x;if(x==OP_const&&width[g]==32)v[q]=(I)((unsigned long long)v[q]&4294967295ULL);int ar=ncc_dev_e10_arity(x);for(int k=0;k<ar;k++)refs[2*q+k]=(int)rk[a[i*32+k]];return;}}
void ncc_e10_mask(int n,const U*eligible,int*length,int*recipe,int*kind){I j=lane_id();if(j<n&&!eligible[j]){length[j]=0;recipe[j]=-1;kind[j]=-1;}}
