/* R4 pilot: GPU-only proposal and transaction. CPU mode is qualification only. */
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#ifdef __CUDACC__
#define XR_DATA static __device__ const
#define XR_FN static __device__
#define XR_KERNEL extern "C" __global__
#define LANE ((I)blockIdx.x*blockDim.x+threadIdx.x)
#else
#define XR_DATA static const
#define XR_FN static
#define XR_KERNEL extern "C"
static long long test_lane;
#define LANE test_lane
#endif
typedef long long I; typedef unsigned long long W; typedef unsigned char U8;
static_assert(sizeof(I)==8 && sizeof(float)==4,"native ABI");
struct Token {int kind;W value;};
struct Entry {int enabled,width;Token src[7];int dst;Token operands[2];};
#include "generated/weights.inc"
#include "generated/bank.inc"
XR_FN int width(I t){return t>=2&&t<=9?8<<((t-2)/2):0;}
XR_FN W mask(int w){return w==64?~0ULL:(1ULL<<w)-1;}
XR_FN int mapop(I o){switch(o){case 7:return 3;case 8:return 4;case 9:return 5;case 14:return 6;case 15:return 7;case 16:return 8;case 17:return 9;case 19:return 10;case 18:return 11;default:return 0;}}
XR_FN I unmap(int o){switch(o){case 3:return 7;case 4:return 8;case 5:return 9;case 6:return 14;case 7:return 15;case 8:return 16;case 9:return 17;case 10:return 19;case 11:return 18;default:return -1;}}
XR_FN bool rowok(I x,I n,const U8*l){return x>=0&&x<n&&l[x];}
XR_FN bool noextra(const I*a,int first){for(int j=first;j<32;j++)if(a[j]!=-1)return false;return true;}
XR_FN bool literal(I x,I n,I fn,const I*r,const I*a,const U8*l,W&v){if(!rowok(x,n,l)||r[7*x+3]!=fn)return false;const I*p=r+7*x;int w=width(p[1]);if(!w)return false;if(p[0]==3&&noextra(a+32*x,0)){v=(W)p[5]&mask(w);return true;}if(p[0]!=34||!noextra(a+32*x,1))return false;I y=a[32*x];if(!rowok(y,n,l)||r[7*y+3]!=fn||r[7*y]!=3||!noextra(a+32*y,0))return false;int sw=width(r[7*y+1]);if(!sw)return false;v=(W)r[7*y+5]&mask(sw);if(w>sw&&!(r[7*y+1]&1)&&(v&(1ULL<<(sw-1))))v|=~mask(sw);v&=mask(w);return true;}
struct Node{I row;W val;int op,cls;};
/* Exactly the R2 unfolded feature convention for complete depth<=4 trees.
 * Outside this subset abstain; do not approximate deeper structural IDs. */
XR_FN bool tree(I root,I n,const I*r,const I*a,const U8*l,Node*t,bool flip){int w=width(r[7*root+1]);I fn=r[7*root+3];for(int p=0;p<31;p++)t[p]={-1,0,0,0};t[0].row=root;
 for(int p=0;p<31;p++){I x=t[p].row;if(x<0)continue;if(!rowok(x,n,l)||r[7*x+3]!=fn||width(r[7*x+1])!=w)return false;W val=0;if(literal(x,n,fn,r,a,l,val)){t[p].op=2;t[p].val=val;continue;}int op=mapop(r[7*x]);I y=a[32*x],z=a[32*x+1];if(!op||!noextra(a+32*x,2)||!rowok(y,n,l)||!rowok(z,n,l)||r[7*y+3]!=fn||r[7*z+3]!=fn||width(r[7*y+1])!=w||width(r[7*z+1])!=w||(op>=9&&(!literal(z,n,fn,r,a,l,val)||val>=(W)w))){t[p].op=1;t[p].val=(W)x;continue;}if(p>=15)return false;t[p].op=op;if(!p&&flip&&(op==3||op==5||op==6||op==7||op==8)){I tmp=y;y=z;z=tmp;}t[2*p+1].row=y;t[2*p+2].row=z;}
 for(int p=30;p>=0;p--){if(!t[p].op)continue;t[p].cls=p+1;for(int q=p+1;q<31;q++){if(t[p].op!=t[q].op)continue;bool same=t[p].op<3?t[p].val==t[q].val:(q<15&&t[2*p+1].cls==t[2*q+1].cls&&t[2*p+2].cls==t[2*q+2].cls);if(same){t[p].cls=t[q].cls;break;}}}return t[0].op>=3;}
XR_FN int first(const Node*t,int p){if(!t[p].op)return 31;for(int q=0;q<p;q++)if(t[q].cls==t[p].cls)return q;return p;}
XR_FN void feature(const Node*t,int w,float*x){for(int i=0;i<3350;i++)x[i]=0;for(int p=0;p<31;p++){x[108*p+t[p].op]=1;x[108*p+12+first(t,p)]=1;if(t[p].op==2)for(int j=0;j<w;j++)if((t[p].val>>j)&1)x[108*p+44+j]=1;}x[3348]=w/64.0f;x[3349]=1;}
XR_FN float gelu(float x){return 0.5f*x*(1.0f+erff(x*0.7071067811865475f));}
XR_FN void logits(const Node*t,int w,float*loc,float*sel){float h[128],g[128];for(int j=0;j<128;j++){const float*q=w0+3350*j;float z=0;for(int p=0;p<31;p++){z+=q[108*p+t[p].op];z+=q[108*p+12+first(t,p)];if(t[p].op==2)for(int i=0;i<w;i++)if((t[p].val>>i)&1)z+=q[108*p+44+i];}h[j]=z+q[3348]*(w/64.0f)+q[3349]+b0[j];}float m=0,v=0;for(int j=0;j<128;j++)m+=h[j];m/=128;for(int j=0;j<128;j++){float d=h[j]-m;v+=d*d;}v=1.0f/sqrtf(v/128+1e-5f);for(int j=0;j<128;j++)h[j]=gelu((h[j]-m)*v*nw[j]+nb[j]);for(int j=0;j<128;j++){float z=0;for(int k=0;k<128;k++)z+=w1[j*128+k]*h[k];g[j]=gelu(z+b1[j]);}float z=0;for(int k=0;k<128;k++)z+=lw[k]*g[k];*loc=z+lb[0];for(int j=0;j<XR_BANK_COUNT;j++){z=0;for(int k=0;k<128;k++)z+=sw[j*128+k]*g[k];sel[j]=z+sb[j];}}
XR_FN bool pure(I x,I n,const I*r,const I*a,const I*mem,const I*call,const I*targets,const U8*l){return rowok(x,n,l)&&mapop(r[7*x])&&mem[x]==-1&&call[x]==-1&&targets[2*x]==-1&&targets[2*x+1]==-1&&noextra(a+32*x,2);}
XR_FN bool available(I v,I root,I n,const I*r,const I*rank,const U8*l){return rowok(v,n,l)&&rank[v]>=0&&r[7*v+3]==r[7*root+3]&&(r[7*v+2]!=r[7*root+2]||rank[v]<rank[root]);}
/* Generic table transaction: source has exactly two arithmetic nodes,
 * destination one. Reuse inner slot as literal only if needed, otherwise
 * delete it. Root identity stays fixed. No alias redirect or new row. */
XR_FN bool bind(int id,const Node*t,I root,I n,const I*r,const I*a,const I*mem,const I*call,const I*targets,const U8*l,const I*rank,const I*uses,I*p){const Entry&e=bank[id];I ty=r[7*root+1];if(!e.enabled||e.width!=width(ty)||(ty!=7&&ty!=9))return false;I vars[8];for(int j=0;j<8;j++)vars[j]=-1;I inner=-1;
 for(int j=0;j<7;j++){Token k=e.src[j];if(!k.kind)continue;const Node&v=t[j];if(v.row<0)return false;if(k.kind==1){if(k.value>=8)return false;I&b=vars[k.value];if(b>=0&&b!=v.row)return false;b=v.row;}else if(k.kind==2){if(v.op!=2||v.val!=k.value)return false;}else{if(v.op!=k.kind||!pure(v.row,n,r,a,mem,call,targets,l)||r[7*v.row+1]!=ty)return false;if(j){if(inner!=-1)return false;inner=v.row;}}}
 if(inner<0||inner==root||uses[inner]!=1||r[7*inner+2]!=r[7*root+2]||rank[inner]<0||rank[inner]>=rank[root]||!(a[32*root]==inner||a[32*root+1]==inner))return false;
 /* All explicit dependencies of both original ops have exact native type,
  * valid live definitions and precede their use (or already dominate it). */
 for(int j=0;j<2;j++){I q=j?inner:root;for(int k=0;k<2;k++){I v=a[32*q+k];if(!available(v,q,n,r,rank,l)||r[7*v+1]!=ty)return false;}}
 I dest[2]={-1,-1};bool newc=false;W value=0;
 for(int j=0;j<2;j++){Token k=e.operands[j];if(k.kind==1){if(k.value>=8)return false;dest[j]=vars[k.value];}else if(k.kind==2){for(int q=0;q<7;q++)if(e.src[q].kind==2&&t[q].val==k.value&&t[q].row>=0&&r[7*t[q].row+1]==ty&&available(t[q].row,root,n,r,rank,l)){dest[j]=t[q].row;break;}if(dest[j]<0){if(newc&&value!=k.value)return false;newc=true;value=k.value;dest[j]=inner;}}else return false;
 if(dest[j]!=inner&&(!available(dest[j],root,n,r,rank,l)||r[7*dest[j]+1]!=ty))return false;if(dest[j]==inner&&(!newc||k.kind!=2))return false;}
 if(e.dst>=9){Token k=e.operands[1];if(k.kind!=2||k.value>=(W)e.width)return false;}
 I op=unmap(e.dst);if(op<0)return false;p[0]=inner;p[1]=op;p[2]=dest[0];p[3]=dest[1];p[4]=newc?1:0;p[5]=(I)value;p[6]=id;return true;}
XR_FN void add(I*x,I v){
#ifdef __CUDACC__
 atomicAdd((unsigned long long*)x,(unsigned long long)v);
#else
 *x+=v;
#endif
}
XR_FN void minowner(I*x,I v){
#ifdef __CUDACC__
 atomicMin((unsigned long long*)x,(unsigned long long)v);
#else
 if(v<*x)*x=v;
#endif
}
XR_KERNEL void ncc_xr4_init(I C,I*rank,I*uses,I*owner,I*plan,I*stats){I i=LANE;if(i<C){rank[i]=-1;uses[i]=0;owner[i]=0x7fffffffffffffffLL;plan[7*i]=-1;}if(i<5)stats[i]=0;}
XR_FN bool countsok(I C,I E,I P,const I*c,const unsigned*status){return !*status&&c[0]>=0&&c[0]<=C&&c[1]>=0&&c[1]<=c[0]&&c[3]>=0&&c[3]<=E&&c[1]+c[3]==c[0]&&c[4]>=0&&c[4]<=P;}
XR_KERNEL void ncc_xr4_context(I C,I E,I P,const I*c,const I*order,const I*a,const I*mem,const I*phi,const U8*l,const unsigned*status,I*rank,I*uses){I i=LANE;if(!countsok(C,E,P,c,status))return;I n=c[0];if(i<n){I q=i<c[1]?i:order[i-c[1]];if(q>=0&&q<n)rank[q]=i;if(l[i]){for(int j=0;j<32;j++){I x=a[32*i+j];if(x>=0&&x<n)add(uses+x,1);}I x=mem[i];if(x>=0&&x<n)add(uses+x,1);}}if(i<c[4]){for(int k=0;k<3;k+=2){I v=phi[3*i+k];if(v>=0&&v<n)add(uses+v,1);}}}
XR_KERNEL void ncc_xr4_propose(I C,I E,I P,const I*c,const I*r,const I*a,const I*mem,const I*call,const I*targets,const U8*l,const unsigned*status,const I*rank,const I*uses,I*plan,I*owner,I*stats){I i=LANE;if(i>=C||!countsok(C,E,P,c,status)||i>=c[0]||!pure(i,c[0],r,a,mem,call,targets,l)||rank[i]<0)return;I ty=r[7*i+1];if(ty!=7&&ty!=9)return;Node t[31];if(!tree(i,c[0],r,a,l,t,false))return;add(stats,1);float loc,sel[XR_BANK_COUNT];logits(t,width(ty),&loc,sel);if(!(loc>0))return;add(stats+1,1);int id=-1;for(int j=0;j<XR_BANK_COUNT;j++)if(bank[j].enabled&&bank[j].width==width(ty)&&(id<0||sel[j]>sel[id]))id=j;if(id<0)return;I p[7];bool ok=bind(id,t,i,c[0],r,a,mem,call,targets,l,rank,uses,p);if(!ok&&tree(i,c[0],r,a,l,t,true))ok=bind(id,t,i,c[0],r,a,mem,call,targets,l,rank,uses,p);if(!ok)return;for(int j=0;j<7;j++)plan[7*i+j]=p[j];minowner(owner+i,i);minowner(owner+p[0],i);add(stats+2,1);}
XR_KERNEL void ncc_xr4_commit(I C,I*r,I*a,U8*l,const I*plan,const I*owner,I*stats){I i=LANE;if(i>=C)return;const I*p=plan+7*i;I q=p[0];if(q<0||q>=C||owner[i]!=i||owner[q]!=i)return;for(int j=0;j<32;j++){a[32*i+j]=-1;a[32*q+j]=-1;}r[7*i]=p[1];r[7*i+4]=0;r[7*i+5]=0;r[7*i+6]=0;a[32*i]=p[2];a[32*i+1]=p[3];if(p[4]){r[7*q]=3;r[7*q+4]=0;r[7*q+5]=p[5];r[7*q+6]=0;}else l[q]=0;add(stats+3,1);if(!p[4])add(stats+4,1);}
XR_KERNEL void ncc_xr4_report(const I*s){if(LANE==0)printf("XR4 scalar eligible=%lld locator=%lld certified=%lld committed=%lld removed=%lld\n",s[0],s[1],s[2],s[3],s[4]);}
#ifndef __CUDACC__
extern "C" int xr4_features(I i,I n,const I*r,const I*a,const U8*l,float*x,float*z){Node t[31];if(!tree(i,n,r,a,l,t,false))return 0;feature(t,width(r[7*i+1]),x);logits(t,width(r[7*i+1]),z,z+1);return 1;}
extern "C" void xr4_cpu(I C,I E,I P,const I*c,const I*order,I*r,I*a,const I*mem,const I*call,const I*targets,const I*phi,U8*l,const unsigned*status,I*rank,I*uses,I*owner,I*plan,I*stats){for(test_lane=0;test_lane<(C>5?C:5);test_lane++)ncc_xr4_init(C,rank,uses,owner,plan,stats);for(test_lane=0;test_lane<(C>P?C:P);test_lane++)ncc_xr4_context(C,E,P,c,order,a,mem,phi,l,status,rank,uses);for(test_lane=0;test_lane<C;test_lane++)ncc_xr4_propose(C,E,P,c,r,a,mem,call,targets,l,status,rank,uses,plan,owner,stats);for(test_lane=0;test_lane<C;test_lane++)ncc_xr4_commit(C,r,a,l,plan,owner,stats);}
#endif
