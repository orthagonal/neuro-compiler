#ifndef NCC_G4B15B_SHARED_CORE_H
#define NCC_G4B15B_SHARED_CORE_H
#include "shared_weights.h"
#include <math.h>

using B15BI=E2I;
static __device__ __forceinline__ float b15b_gelu(float x){return x*.5f*(1.0f+erff(x*0.7071067811865475244f));}
static __device__ __forceinline__ int b15b_i(B15BI x,int n){return x<0?0:x>=n?n-1:(int)x;}
static __device__ __forceinline__ float b15b_dot(const float*w,int off,const float*x,int n,int row){float z=w[off+row*n];for(int k=1;k<n;k++)z+=w[off+row*n+k]*x[k];return z;}
static __device__ __forceinline__ int b15b_lit(B15BI k,B15BI v){
 if(k!=4)return 0;if(v==0)return 1;if(v==1)return 2;if(v==-1)return 3;
 if(v>=-128&&v<=127)return 4;if(v>=-2147483648LL&&v<=2147483647LL)return 5;return 6;
}
static __device__ __forceinline__ void b15b_ln(float*z,const float*x,const float*w,const float*b){
 float mean=0.0f;for(int k=0;k<48;k++)mean+=x[k];mean/=48.0f;float var=0.0f;for(int k=0;k<48;k++){float d=x[k]-mean;var+=d*d;}var/=48.0f;float inv=rsqrtf(var+1.0e-5f);for(int k=0;k<48;k++)z[k]=((x[k]-mean)*inv)*w[k]+b[k];
}
static __device__ __forceinline__ void b15b_node(const B15BI*h,const B15BI*o,int j,int node,int cat[12],float*z,const float*w,float*dbg){
 const B15BI*hh=h+16*(j+node),*oo=o+14*(j+node);cat[0]=b15b_i(hh[0]+1,130);cat[1]=b15b_i(hh[1]+1,130);
 for(int q=0;q<3;q++){B15BI k=oo[2*q],v=oo[2*q+1];cat[2+q]=b15b_i(k,10);cat[5+q]=b15b_lit(k,v);}cat[8]=hh[13]>=0;cat[9]=hh[11]>=0;cat[10]=hh[14]!=0;cat[11]=hh[15]!=0;
 float x[46];int p=0;
 /* Embedding concatenation in the source order: op, width, kind[3],
    literal[3], scalar flags[4], positional embedding. */
 for(int k=0;k<12;k++)x[k]=w[B15B_OP+cat[0]*12+k];p=12;
 for(int k=0;k<4;k++)x[p+k]=w[B15B_WIDTH+cat[1]*4+k];p+=4;
 for(int q=0;q<3;q++)for(int k=0;k<4;k++)x[p++]=w[B15B_KIND+cat[2+q]*4+k];
 for(int q=0;q<3;q++)for(int k=0;k<3;k++)x[p++]=w[B15B_LITERAL+cat[5+q]*3+k];
 for(int q=8;q<12;q++)x[p++]=(float)cat[q];
 for(int k=0;k<5;k++)x[p++]=w[B15B_POS+node*5+k];
 if(dbg)for(int k=0;k<46;k++)dbg[node*94+k]=x[k];
 float y[48];for(int r=0;r<48;r++){float s=w[B15B_ENC_B+r];for(int k=0;k<46;k++)s+=w[B15B_ENC_W+r*46+k]*x[k];y[r]=b15b_gelu(s);}for(int k=0;k<48;k++)z[k]=y[k];
 if(dbg)for(int k=0;k<48;k++)dbg[node*94+46+k]=z[k];
}
static __device__ __forceinline__ void b15b_model_nodes(const B15BI*h,const B15BI*o,int j,const float*w,int pred[7][5],float*dbg,int nodes){
 float z[7][48],next[7][48],msg[48],x[102];int cat[7][12],edge[7][7][6];
 for(int i=0;i<nodes;i++)b15b_node(h,o,j,i,cat[i],z[i],w,dbg);
 for(int i=0;i<nodes;i++)for(int other=0;other<nodes;other++){const B15BI*hh=h+16*(j+i),*oh=h+16*(j+other),*oo=o+14*(j+i);for(int q=0;q<3;q++)edge[i][other][q]=(oo[2*q+1]==oh[11]&&oo[2*q]==1);edge[i][other][3]=hh[4]==oh[4]&&hh[5]==oh[5];edge[i][other][4]=hh[2]==oh[2];edge[i][other][5]=hh[11]==oh[11]&&hh[11]>=0;}
 for(int pass=0;pass<2;pass++){
  int mw=pass?B15B_MSG1_W:B15B_MSG0_W,mb=pass?B15B_MSG1_B:B15B_MSG0_B;
   for(int i=0;i<nodes;i++){
   for(int k=0;k<48;k++)msg[k]=0.0f;
    for(int other=0;other<nodes;other++){
    for(int k=0;k<48;k++){float s=w[mb+k];for(int q=0;q<48;q++)s+=w[mw+k*54+q]*z[other][q];for(int q=0;q<6;q++)s+=w[mw+k*54+48+q]*(float)edge[i][other][q];msg[k]+=b15b_gelu(s);}
   }
    for(int k=0;k<48;k++)msg[k]/=(float)nodes;
   int uw=pass?B15B_UP1_W:B15B_UP0_W,ub=pass?B15B_UP1_B:B15B_UP0_B,ug=pass?B15B_UP1_G:B15B_UP0_G,ube=pass?B15B_UP1_BETA:B15B_UP0_BETA;
   for(int k=0;k<48;k++){float s=w[ub+k];for(int q=0;q<48;q++)s+=w[uw+k*96+q]*z[i][q];for(int q=0;q<48;q++)s+=w[uw+k*96+48+q]*msg[q];x[k]=b15b_gelu(s);}b15b_ln(next[i],x,w+ug,w+ube);
  }
   for(int i=0;i<nodes;i++)for(int k=0;k<48;k++)z[i][k]=next[i][k];
   if(dbg)for(int i=0;i<nodes;i++)for(int k=0;k<48;k++)dbg[658+pass*336+i*48+k]=z[i][k];
 }
  float pool[48];for(int k=0;k<48;k++){pool[k]=0.0f;for(int i=0;i<nodes;i++)pool[k]+=z[i][k];pool[k]/=(float)nodes;}
  for(int i=0;i<nodes;i++){
  float q[64];for(int k=0;k<64;k++){float s=w[B15B_HEAD0_B+k];for(int u=0;u<48;u++)s+=w[B15B_HEAD0_W+k*96+u]*z[i][u];for(int u=0;u<48;u++)s+=w[B15B_HEAD0_W+k*96+48+u]*pool[u];q[k]=b15b_gelu(s);}
  float out[28];for(int k=0;k<28;k++){float s=w[B15B_HEAD2_B+k];for(int u=0;u<64;u++)s+=w[B15B_HEAD2_W+k*64+u]*q[u];out[k]=s;if(dbg)dbg[1330+i*28+k]=s;}
  int off=0;for(int head=0;head<5;head++){int n=head==0?2:head==1?8:head==2?2:8;int best=0;for(int k=1;k<n;k++)if(out[off+k]>out[off+best])best=k;pred[i][head]=best;off+=n;}
 }
}
static __device__ __forceinline__ void b15b_model(const B15BI*h,const B15BI*o,int j,const float*w,int pred[7][5],float*dbg){b15b_model_nodes(h,o,j,w,pred,dbg,7);}
static __device__ __forceinline__ bool b15b_accept(const B15BI*h,const B15BI*o,int j,const float*w,int*cc){
 int p[7][5];b15b_model(h,o,j,w,p,nullptr);for(int i=0;i<4;i++)if(p[i][0]!=1)return false;for(int i=4;i<7;i++)if(p[i][0]!=0)return false;
 if(p[4][1]!=3||p[5][4]!=4||p[5][1]!=0||p[6][1]!=0)return false;int node=p[5][4]-1;*cc=h[16*(j+node)+13];return true;
}
#endif
