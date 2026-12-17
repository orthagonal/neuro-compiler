#ifndef NCC_G4B15_BRANCH_CORE_H
#define NCC_G4B15_BRANCH_CORE_H
/* Original G4B15 EditNet forward and G4B13 branch certificate. This is
 * deterministic validation of learned proposals, not a branch policy. */
#include "branch.h"
#include "weights.h"
#include <math.h>
#include <float.h>
#include "b3/ops.h"
#ifdef __CUDACC__
#define G15_FN static __host__ __device__ __forceinline__
#else
#define G15_FN static inline
#endif
using GI=E2I;
constexpr GI G15_FLAGS=1LL<<32;
G15_FN int g15_clamp(GI x,int hi){return x<0?0:x>hi?hi:(int)x;}
G15_FN float g15_gelu(float z){return z*.5f*(1.f+erff(z*.7071067811865475f));}
G15_FN float g15_input(const float*w,const GI*c,const unsigned char*l,int d){
 if(d<12)return w[W_OP_WEIGHT+c[0]*12+d];
 if(d<17)return w[W_CC_WEIGHT+c[1]*5+d-12];
 if(d<20)return w[W_W_WEIGHT+c[2]*3+d-17];
 if(d<29)return w[W_K_WEIGHT+c[3+(d-20)/3]*3+(d-20)%3];
 return (float)l[d-29];
}
G15_FN void g15_features(const GI*h,const GI*o,GI j,int k,GI*c,unsigned char*l){
 const GI*a=h+16*(j+k),*p=o+14*(j+k),*b=h+16*j;
 c[0]=g15_clamp(a[0]+1,129);c[1]=g15_clamp(a[13]+1,17);c[2]=g15_clamp(a[1]+1,129);
 for(int i=0;i<3;i++)c[3+i]=g15_clamp(p[2*i],9);
 l[0]=a[2]==b[2];l[1]=a[4]==b[4]&&a[5]==b[5];
 for(int i=0;i<3;i++)l[2+i]=p[2*i]==1&&p[2*i+1]==b[11]&&b[11]>=0;
}
G15_FN float g15_dense(const float*w,const float*b,const float*x,int n,int j){float z=b[j];for(int i=0;i<n;i++)z+=w[j*n+i]*x[i];return z;}
G15_FN int g15_argmax(const float*x,int n){int p=0;for(int j=0;j<n;j++){if(!(x[j]>=-FLT_MAX&&x[j]<=FLT_MAX))return -1;if(x[j]>x[p])p=j;}return p;}
G15_FN int g15_width(GI t){return t==2||t==3||t==12?8:t==4||t==5?16:t==6||t==7?32:t==8||t==9||(t>=16&&t!=(1LL<<52))?64:0;}
G15_FN int g15_cc(GI op){const int c[]={4,5,12,14,15,13,2,6,7,3};return op==32?4:op==33?5:op>=20&&op<=29?c[op-20]:-1;}
G15_FN bool g15_live(E2SSA s,GI v){return v>=0&&v<s.counts[0]&&v<s.C&&s.live[v];}
G15_FN bool g15_empty(const GI*p,int start,int stop){for(int i=start;i<stop;i++)if(p[i]!=-1)return false;return true;}
G15_FN bool g15_op(const GI*p,int slot,GI k,GI v){return p[slot*2]==k&&p[slot*2+1]==v;}
G15_FN int g15_cert(E2SSA s,GI O,GI count,const GI*h,const GI*o,GI j,const unsigned*su,const unsigned*mu,const unsigned*protect,const unsigned*defs){
 if(*s.producer||s.counts[0]<1||s.counts[0]>s.C||count<7||count>O||j<0||j+6>=count)return -1;
 GI n=s.counts[0],V=3*s.C;const GI*z=h+16*j,*r=s.rows,*a=s.args;GI row=z[2],br=z[4*16+2];
 if(!g15_live(s,row)||!g15_live(s,br)||row==br)return -1;
 const GI*sr=r+7*row,*brow=r+7*br,*sa=a+32*row,*ba=a+32*br;
 GI op=sr[0],x=sa[0],y=sa[1];int cc=g15_cc(op);bool unary=op==32||op==33;
 if(cc<0||sr[1]!=6||!g15_live(s,x)||(!unary&&!g15_live(s,y))||!g15_empty(sa,2,32)||(unary&&y!=-1))return -1;
 GI xt=r[7*x+1],yt=unary?0:r[7*y+1];int w=g15_width(xt);
 if(!w||(!unary&&!(xt==yt&&((xt>=2&&xt<=9)||(xt>=16&&(op==20||op==21))))))return -1;
 if(sr[2]!=z[4]||sr[3]!=z[5]||brow[2]!=z[4]||brow[3]!=z[5]||brow[0]!=OP_cbr||ba[0]!=row||!g15_empty(ba,1,32))return -1;
 if(r[7*x+3]!=sr[3]||(!unary&&r[7*y+3]!=sr[3]))return -1;
 if(su[row]!=1||mu[row]!=1||protect[row]||defs[row]!=1||protect[br]||s.mem[row]>=0||s.call[row]>=0||s.mem[br]>=0||s.call[br]>=0)return -1;
 GI t0=z[11],t1=z[16+11];if(t0!=n+2*row||t1!=t0+1||t0<0||t1>=V||mu[t0]!=1||mu[t1]!=1||protect[t0]||protect[t1]||defs[t0]!=1||defs[t1]!=1)return -1;
 int codes[]={47,47,24+13*(w==8?0:w==16?1:w==32?2:3)+(unary?1:0),89,51,11,10};
 for(int k=0;k<7;k++){
  const GI*q=h+16*(j+k),*p=o+14*(j+k);int used=k==3?3:k>=5?1:2;
  if(q[0]!=codes[k]||q[3]!=(k<4?k:k-4)||q[2]!=(k<4?row:br)||q[4]!=z[4]||q[5]!=z[5])return -1;
  for(int i=used;i<7;i++)if(p[2*i])return -1;
 }
 for(int k=0;k<2;k++){const GI*q=h+16*(j+k),*p=o+14*(j+k);if(q[1]!=32||q[10]||q[14]||q[15]||!g15_op(p,0,1,t0+k)||!g15_op(p,1,4,k))return -1;}
 const GI*q=h+16*(j+2),*p=o+14*(j+2);if(q[1]!=w||q[11]!=-1||q[14]||q[15]!=G15_FLAGS||!g15_op(p,0,1,x)||!g15_op(p,1,unary?4:1,unary?0:y))return -1;
 q=h+16*(j+3);p=o+14*(j+3);if(q[11]!=row||q[1]!=32||q[10]!=64||q[13]!=cc||q[14]!=G15_FLAGS||q[15]||!g15_op(p,0,1,row)||!g15_op(p,1,1,t0)||!g15_op(p,2,1,t1))return -1;
 q=h+16*(j+4);p=o+14*(j+4);if(q[1]!=32||q[11]!=-1||q[14]||q[15]!=G15_FLAGS||!g15_op(p,0,1,row)||!g15_op(p,1,4,0))return -1;
 q=h+16*(j+5);p=o+14*(j+5);const GI*last=q+16;if(q[13]!=5||q[14]!=G15_FLAGS||q[15]||q[10]!=4||last[14]||last[15]||last[10]!=4)return -1;
 if(!g15_op(p,0,3,s.targets[2*br])||!g15_op(p+14,0,3,s.targets[2*br+1])||s.targets[2*br]<0||s.targets[2*br+1]<0||s.targets[2*br]>=s.K||s.targets[2*br+1]>=s.K)return -1;
 return cc;
}
G15_FN bool g15_script(const float*logit,int *cc){int cls=g15_argmax(logit,17);if(cls<=0)return false;const int expected[]={0,0,0,0,4,1,1};for(int k=0;k<7;k++)if(g15_argmax(logit+17+9*k,9)!=expected[k])return false;*cc=cls-1;return true;}
/* The source and destination windows are disjoint: a legal window starts
 * MOV,MOV,CMP,CMOV,CMP,JCC,JMP, and cannot overlap another such window. */
G15_FN void g15_edit_row(GI O,GI j,const int*take,const GI*h,const GI*o,GI*dh,GI*do_){
 for(int k=0;k<16;k++)dh[k]=h[16*j+k];for(int k=0;k<14;k++)do_[k]=o[14*j+k];
 if(j>=4&&take[j-4]>=0){const GI*src=h+16*(j-2);dh[0]=src[0];dh[1]=src[1];dh[12]=src[12];for(int k=0;k<14;k++)do_[k]=o[14*(j-2)+k];}
 if(j>=5&&take[j-5]>=0)dh[13]=take[j-5];
}
#endif
