#define R20_FN static __device__
#define R20_BANK static __device__ __constant__
#include "kernels.h"
#include "eligibility_body.h"
extern "C" __global__ void ncc_r20_inline_eligibility(E2SSA s,R20ISemantic v,const E2I *p,B *out){I f=(I)blockIdx.x*blockDim.x+threadIdx.x;if(f<s.F)out[f]=r20_eligibility(s,v,p,f);}
/* Three independent CTAs per selected proposal. Parallel CFG edge relaxation
 * in shared memory; no host reads, no serial CPU graph traversal. The runtime
 * launch contract uses 128 threads/CTA (E16). */
extern "C" __global__ void ncc_r20_inline_dominance(E2SSA s,const E2I *p,B *out){
 I batch=blockIdx.y,which=blockIdx.x,lane=threadIdx.x;
 if(which>=3)return;
 __shared__ R20Dom d;__shared__ int ok;__shared__ unsigned invalid,changed;
 __shared__ unsigned ra[4096],rb[4096];
 if(!lane){out[3*batch+which]=0;ok=r20_dom_prepare(s,p,batch,which,&d);invalid=0;}
 __syncthreads();if(!ok)return;
 const I *bl=s.blocks+4*s.K*batch,*edges=s.edges+2*s.G*batch;
 for(I i=lane;i<d.nblock;i+=blockDim.x)ra[i]=r20_dom_seed(bl,d,i);
 for(I e=lane;e<d.nedge;e+=blockDim.x)if(!r20_dom_edge(bl,d,edges[2*e],edges[2*e+1]))atomicOr(&invalid,1u);
 __syncthreads();if(invalid)return;
 unsigned *old=ra,*next=rb;
 for(I round=0;round<d.nblock;round++){
  if(!lane)changed=0;
  for(I i=lane;i<d.nblock;i+=blockDim.x)next[i]=old[i];
  __syncthreads();
  for(I e=lane;e<d.nedge;e+=blockDim.x){I a=edges[2*e],z=edges[2*e+1];unsigned bits=r20_dom_step(d,z,old[a]);if(bits&&(old[z]|bits)!=old[z]){atomicOr(next+z,bits);atomicOr(&changed,1u);}}
  __syncthreads();unsigned *tmp=old;old=next;next=tmp;unsigned stable=!changed;__syncthreads();if(stable)break;
 }
 if(!lane)out[3*batch+which]=(B)r20_dom_result(d,old);
}
extern "C" __global__ void ncc_r20_inline_plan_checked(E2SSA s,const E2I *p,const B *b,const B *dom,R20IPlan *o){if(blockIdx.x==0&&threadIdx.x==0)r20_plan_checked(s,p,b,dom,o,blockIdx.y);}
extern "C" __global__ void ncc_r20_inline_write(E2SSA s,E2SSA d,const R20IPlan *p){r20_write(s,d,p,blockIdx.y,(E2I)blockIdx.x*blockDim.x+threadIdx.x);}
