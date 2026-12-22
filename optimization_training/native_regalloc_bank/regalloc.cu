/* R17 learned register placement. CPU mode is qualification only. */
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
#include "graph.h"
#include "weights.inc"
#define TILE 64
#define BATCH 0
#define R17_BSWAP32 97
#define R17_OPCODE_COUNT 16
using U=unsigned;
XR_FN int reg(I x){return x==3||x==12||x==13||x==14||x==15||x==6||x==7;}
XR_FN int legal_reg(I x,I win){return reg(x)&&(win||x!=6&&x!=7);}
XR_FN int binding(I V,const I*h,const I*a,const I*owner,const I*bank,const I*width,I*d,I*s){
 *d=h[11];*s=a[3];return (h[10]&64)&&a[0]==1&&a[2]==1&&a[1]==*d&&*d>=0&&*d<V&&*s>=0&&*s<V&&*d!=*s&&owner[*d]==h[5]&&owner[*s]==h[5]&&!bank[*d]&&!bank[*s]&&(width[*d]==32||width[*d]==64)&&width[*d]==width[*s]&&h[1]==width[*d];
}
XR_FN int bswap_binding(I op,I w){return op==R17_BSWAP32&&(w==32||w==64);}
XR_FN void ra_feature(float*x,I code,I w,I src,I dst,const I*begin,const I*end,const I*home){for(int i=0;i<1024;i++)x[i]=0;const char*op="native_tied";pg::tok(x,1,"abi","win64");pg::tok(x,1,"substage","pre_ra");pg::tok(x,1,"size",3);pg::tok(x,2,"root",op,(int)w);pg::tok(x,1,"node",op,(int)w,true);pg::tok(x,1,"position",0,op,(int)w);pg::tok(x,1,"attr",op,"native_opcode",(int)code,true);pg::tok(x,1,"positionattr",0,"native_opcode",(int)code);I v[2]={src,dst};I base=begin[src]<begin[dst]?begin[src]:begin[dst];for(int k=0;k<2;k++){int j=k+1;pg::tok(x,1,"node","register",(int)w,false);pg::tok(x,1,"position",j,"register",(int)w);pg::tok(x,1,"attr","register","port",k,false);pg::tok(x,1,"positionattr",j,"port",k);pg::tok(x,1,"attr","register","physical",false,false);pg::tok(x,1,"positionattr",j,"physical",false);pg::tok(x,1,"attr","register","first",(pg::U)(begin[v[k]]-base),false);pg::tok(x,1,"positionattr",j,"first",(pg::U)(begin[v[k]]-base));pg::tok(x,1,"attr","register","last",(pg::U)(end[v[k]]-base),false);pg::tok(x,1,"positionattr",j,"last",(pg::U)(end[v[k]]-base));if(home[v[k]]>=0){pg::tok(x,1,"attr","register","home",(pg::U)home[v[k]],false);pg::tok(x,1,"positionattr",j,"home",(pg::U)home[v[k]]);}else{pg::tok(x,1,"attr","register","home","spill",false);pg::tok(x,1,"positionattr",j,"home","spill");}}
 pg::tok(x,1,"edge","register",op,"read",0,false,true);pg::tok(x,1,"edge-position",1,0,"read",0);pg::tok(x,1,"edge",op,"register","write",0,true,false);pg::tok(x,1,"edge-position",0,2,"write",0);pg::Text t={{0},0};pg::raw(t,"[\"rootpath\",[[\"read\",0,\"register\",");pg::num(t,w);pg::raw(t,"]]]");pg::add(x,t,2);float norm=0;for(int k=0;k<1024;k++)norm+=x[k]*x[k];float s=8.0f/fmaxf(1.0f,sqrtf(norm));for(int k=0;k<1024;k++)x[k]*=s;}
XR_KERNEL void ncc_r17_ra_propose(I O,I V,I F,I K,I W,I win,const I*map,const I*length,const I*base,const I*inverse,const U*prod,const U*ms,const U*rs,const I*count,const I*h,const I*a,const I*owner,const I*bank,const I*width,const I*begin,const I*end,const U*lo,const I*home,const I*table,I*gain){
 I j=LANE;if(j>=O||*count<0||*count>O||j>=*count)return;gain[j]=0;I f=h[j*16+5];if(*prod||*ms||*rs||f<0||f>=F||length[f]<=0||length[f]>*count||inverse[j]<0||inverse[j]>=length[f]||base[f]<0||map[base[f]*TILE+inverse[j]]!=j)return;
 if(W<(V+31)/32)return; I d,s;if(!binding(V,h+j*16,a+j*14,owner,bank,width,&d,&s))return;I dd=home[d],ss=home[s],block=h[j*16+4],op=h[j*16];if((dd!=-1&&!legal_reg(dd,win))||!legal_reg(ss,win)||dd==ss||begin[d]!=j||begin[s]>=j||end[s]!=j||block<0||block>=K||(lo[block*W+s/32]&(1u<<(s%32))))return;
 if(begin[s]<0||begin[d]<0||end[d]<begin[d]||end[d]>=*count)return;
 if(op==R17_BSWAP32&&!bswap_binding(op,width[d]))return;
 float feat[1024],score;ra_feature(feat,op,width[d],s,d,begin,end,home);int slot=r17_predict(feat,&score);if(!(score>0)||slot<0||r17_map[slot]<0||r17_map[slot]>=R17_OPCODE_COUNT)return;
 I binding_id=r17_map[slot];
 /* The compiler's legacy opcode table has 15 entries. BSWAP uses a local
  * adapter opcode and is checked here so the native bank never reads past it. */
 if(binding_id==15){if(!bswap_binding(op,width[d]))return;}
 else if(table[binding_id]!=op)return;
 /* Inclusive CFG interval hulls cover PHI edge uses and calls. Only the
  * exact dying tied source can share the new destination at its endpoint. */
 for(I v=0;v<V;v++)if(v!=d&&v!=s&&owner[v]==f&&!bank[v]&&home[v]==ss&&begin[d]<=end[v]&&begin[v]<=end[d])return;
 /* Frame records are assigned after R6, so moving a spilled destination into a
  * certified dead source register does not invalidate an existing frame.
  * Original tied-copy gain. Do not break an already-coalesced edge, so the
  * broader adapter never trades one known copy against another. */
 I g=0;for(I k=0;k<length[f];k++){I i=map[base[f]*TILE+k];if(i<0||i>=count[0]||h[i*16+5]!=f)return;I x,y;if(!binding(V,h+i*16,a+i*14,owner,bank,width,&x,&y))continue;I hx=home[x],hy=home[y],nx=x==d?ss:hx,ny=y==d?ss:hy;if(hx==hy&&nx!=ny)return;g+=(hx!=hy)-(nx!=ny);}
 if(g>0)gain[j]=g;
}

XR_KERNEL void ncc_r17_ra_replay(I N,const I*records,I*out,float*features){I j=LANE;if(j>=N)return;const I*r=records+j*8;I begin[2]={r[2],r[4]},end[2]={r[3],r[5]},home[2]={r[6],r[7]};float *x=features+j*1024;float score;ra_feature(x,r[0],r[1],0,1,begin,end,home);int id=r17_predict(x,&score);out[j]=score>0?r17_map[id]:-1;}
XR_KERNEL void ncc_r17_ra_report(I O,const I*gain){if(LANE)return;I n=0;for(I j=0;j<O;j++)n+=gain[j]>0;printf("R17 RegAlloc certified_proposals=%lld\n",n);}
#ifndef __CUDACC__
extern "C" void r17_lane(I j){test_lane=j;}
#endif
