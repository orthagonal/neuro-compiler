/* Offline CPU qualification / CUDA-compatible per-root device functions.
 * No production call site. The networks propose; the table and gate certify.
 * Source ABI: resident SSA rows[7], args[32], live[n], stable row IDs.
 */
#ifndef NCC_ISEL_NATIVE_R11
#define NCC_ISEL_NATIVE_R11
#include <stdint.h>
#ifdef __CUDACC__
#define HD static __device__ __forceinline__
#else
#define HD static inline
#endif
typedef int64_t I;
typedef uint64_t U;
#define NF 22
#define NH 32
/* Selector namespace is R10 isel staging IDs. Other IDs are reserved. */
#define NS 17
/* table fields: id, width, root op, lhs op, rhs op, lhs immediate, rhs immediate, rotate direction, immediate */
struct Recipe {int id,w,root,lhs,rhs,a,b,dir,k;};
struct Site {int root,w,op0,op1,op2,a,b,same,valid; I input,lhs,rhs;};
HD int width(I t){return t==6||t==7?32:t==8||t==9?64:t==4||t==5?16:t==2||t==3?8:0;}
HD U mask(int w){return w==64?~(U)0:((U)1<<w)-1;}
HD int rowok(I n,const I*r,const unsigned char*l,I i,I fn){return i>=0&&i<n&&l[i]&&r[7*i+3]==fn;}
HD int arity(const I*a,I i,int k){for(int j=k;j<32;j++)if(a[32*i+j]!=-1)return 0;return 1;}
/* Evaluate only constant operands, not a transformation or program-wide fold.
 * Use an explicit stack (bounded 12) so CPU and GPU run the same code.
 * Restrict constant expression language to const, cast, add/sub; signed
 * overflow is rejected. Never infer arbitrary producer is a constant. */
HD int literal(I n,const I*r,const I*a,const unsigned char*l,I root,I fn,U*out){
 I stack[12];int state[12];U v[12];int sw[12];int top=0;stack[0]=root;state[0]=0;U ret=0;int rw=0;
 while(top>=0){I i=stack[top];if(!rowok(n,r,l,i,fn))return 0;I t=r[7*i+1],op=r[7*i];int w=width(t);if(!w)return 0;
  if(op==3){if(!arity(a,i,0))return 0;ret=(U)r[7*i+5]&mask(w);rw=w;top--;continue;}
  if(op!=34&&op!=7&&op!=8)return 0;
  int k=op==34?1:2;if(!arity(a,i,k))return 0;
  if(state[top]==0){I j=a[32*i];if(j<0||j>=i||top==11)return 0;state[top]=1;top++;stack[top]=j;state[top]=0;continue;}
  if(op==34){if(rw<w&&!(r[7*a[32*i]+1]&1)&&(ret>> (rw-1)))ret|=~mask(rw);ret&=mask(w);rw=w;top--;continue;}
  if(state[top]==1){I j=a[32*i+1];if(j<0||j>=i||top==11)return 0;v[top]=ret;sw[top]=rw;state[top]=2;top++;stack[top]=j;state[top]=0;continue;}
  if(rw!=w||sw[top]!=w)return 0;
  U x=v[top],y=ret,z=(op==7?x+y:x-y)&mask(w);if(!(t&1)){U sign=(U)1<<(w-1);if(op==7?((~(x^y)&(x^z)&sign)!=0):(((x^y)&(x^z)&sign)!=0))return 0;}ret=z;rw=w;top--;
 }*out=ret;return 1;
}
HD struct Site inspect(I n,const I*r,const I*a,const unsigned char*l,I i){struct Site s={0};s.root=(int)i;s.a=s.b=-1;s.input=s.lhs=s.rhs=-1;if(i<0||i>=n||!l[i])return s;I f=r[7*i+3],b=r[7*i+2];s.w=width(r[7*i+1]);s.op0=(int)r[7*i];if(!arity(a,i,2))return s;I x=a[32*i],y=a[32*i+1];if(!rowok(n,r,l,x,f)||!rowok(n,r,l,y,f)||x>=i||y>=i)return s;s.op1=(int)r[7*x];s.op2=(int)r[7*y];s.lhs=x;s.rhs=y;if(!arity(a,x,2)||!arity(a,y,2))return s;I u=a[32*x],v=a[32*y];s.same=u==v;s.input=u;U aa=0,bb=0;if(literal(n,r,a,l,a[32*x+1],f,&aa)&&aa<64)s.a=(int)aa;if(literal(n,r,a,l,a[32*y+1],f,&bb)&&bb<64)s.b=(int)bb;
 /* Validity is only structural/domain legality, not selection of a recipe. */
 s.valid=(s.w==32||s.w==64)&&(r[7*i+1]&1)&&rowok(n,r,l,u,f)&&rowok(n,r,l,v,f)&&u<x&&v<y&&r[7*x+1]==r[7*i+1]&&r[7*y+1]==r[7*i+1]&&r[7*u+1]==r[7*i+1]&&r[7*v+1]==r[7*i+1]&&r[7*x+2]==b&&r[7*y+2]==b&&r[7*u+2]==b&&r[7*v+2]==b&&s.a>=0&&s.b>=0&&s.a<s.w&&s.b<s.w;return s;}
/* Generic local features, no table IDs or ground-truth labels as inputs. */
HD void feature(struct Site s,float*x){for(int i=0;i<NF;i++)x[i]=0;int o[3]={s.op0,s.op1,s.op2};for(int j=0;j<3;j++){int v=o[j];x[5*j+(v==15?0:v==17?1:v==19?2:v==18?3:4)]=1;}x[15]=s.w/64.f;x[16]=s.a>=0?s.a/64.f:-1;x[17]=s.b>=0?s.b/64.f:-1;x[18]=(float)s.same;x[19]=(float)(s.a>=0);x[20]=(float)(s.b>=0);x[21]=(float)s.valid;}
HD void infer(const float*x,const float*w,int n,float*y){float h[NH];for(int j=0;j<NH;j++){float z=w[NF*NH+j];for(int k=0;k<NF;k++)z+=w[j*NF+k]*x[k];h[j]=z>0?z:0;}w+=NF*NH+NH;for(int j=0;j<n;j++){float z=w[NH*n+j];for(int k=0;k<NH;k++)z+=w[j*NH+k]*h[k];y[j]=z;}}
HD int legal(struct Site s,struct Recipe t){return s.valid&&s.same&&s.w==t.w&&s.op0==t.root&&s.op1==t.lhs&&s.op2==t.rhs&&s.a==t.a&&s.b==t.b;}
/* Recipe selected solely by two networks. Gate never searches another ID. */
HD int propose(struct Site s,const float*l,const float*q,const struct Recipe*bank,int nr){float x[NF],y[NS],z;feature(s,x);infer(x,l,1,&z);if(z<=0)return -1;infer(x,q,NS,y);int k=0;for(int i=1;i<NS;i++)if(y[i]>y[k])k=i;for(int j=0;j<nr;j++)if(bank[j].id==k&&legal(s,bank[j]))return k;return -1;}
/* Encoder primitive for tied physical register; no implicit clobbers except flags.
 * Caller MUST separately establish source/destination home agreement and dead flags.
 * x86 GPR numbering (0..15). RSP is disallowed. */
HD int encode_rotate(int w,int dir,int k,int reg,int flags_dead,unsigned char*out){if((w!=32&&w!=64)||dir<0||dir>1||k<=0||k>=w||reg<0||reg>15||reg==4||!flags_dead)return 0;int n=0;if(w==64||reg>=8)out[n++]=(unsigned char)(0x40|(w==64?8:0)|(reg>=8?1:0));out[n++]=0xc1;out[n++]=(unsigned char)(0xc0|(dir<<3)|(reg&7));out[n++]=(unsigned char)k;return n;}
#endif
