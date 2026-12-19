#include <cuda_runtime.h>
#include "compiler/optimizer/g4b15_branch/branch_core.h"
#include "compiler/optimizer/g4b15_branch/shared_core.cuh"
__global__ void g15b_infer(E2SSA s,GI O,const GI*n,const unsigned*status,const GI*h,const GI*o,const float*w,const unsigned*su,const unsigned*mu,const unsigned*prot,const unsigned*defs,int*take,int*decoded,float*model_debug,unsigned*stats){
 GI j=blockIdx.x;int t=threadIdx.x;
 if(!t)take[j]=-1;
 if(*status||*s.producer||s.counts[0]<0||s.counts[0]>s.C||*n<0||*n>O||j+6>=*n||h[16*j]!=47)return;
 if(!t){atomicAdd(stats,1u);int p[7][5];b15b_model(h,o,j,w,p,(model_debug&&j==78)?model_debug:nullptr);if(decoded)for(int a=0;a<7;a++)for(int b=0;b<5;b++)decoded[(j*7+a)*5+b]=p[a][b];int cc=-1,legal=g15_cert(s,O,*n,h,o,j,su,mu,prot,defs);if(legal>=0)atomicAdd(stats+1,1u);bool requested=true;for(int a=0;a<4;a++)if(p[a][0]!=1)requested=false;for(int a=4;a<7;a++)if(p[a][0]!=0)requested=false;if(p[4][1]!=3||p[5][4]!=4||p[5][1]!=0||p[6][1]!=0)requested=false;if(requested){atomicAdd(stats+2,1u);cc=h[16*(j+p[5][4]-1)+13];if(cc==legal){take[j]=cc;atomicAdd(stats+3,1u);}}}
}
__global__ void g15b_imm_infer(E2SSA s,GI O,const GI*n,const unsigned*status,const GI*guard,const GI*h,const GI*o,const float*w,const unsigned*prot,int*take,GI*idef,GI*ival,unsigned*stats){
 GI j=(GI)blockIdx.x;int t=threadIdx.x;if(t)return;bool broad=j<*n&&(h[16*j]==50||h[16*j]==63);if(broad)atomicAdd(stats,1u);if(*status||*s.producer||s.counts[0]<0||s.counts[0]>s.C||*n<0||*n>O||j>=*n)return;
 const GI*hh=h+16*j,*oo=o+14*j;GI C=s.C,v=oo[3],q=v<0?0:v>=C?C-1:v,wid=hh[1],want=wid==32?50:63;GI di=O,val=0;int defs=0;
 if((wid!=32&&wid!=64)||hh[0]!=want||hh[11]!=-1||hh[14]!=0||hh[15]!=G15_FLAGS||oo[0]!=1||oo[2]!=1||oo[4]||oo[6]||oo[8]||oo[10]||oo[12]||v<0||v>=C||!s.live[q])return;
 const GI*sr=s.rows+7*q;val=sr[5];if(sr[0]!=3||g15_width(sr[1])!=(int)wid||sr[3]!=hh[5]||(wid==64&&(val<-2147483648LL||val>2147483647LL)))return;
 for(GI i=0;i<*n;i++)if(h[16*i+11]==q){if(!defs)di=i;defs++;}if(defs!=1||di>=j)return;
 const GI*dh=h+16*di,*do_=o+14*di;if(dh[2]!=v||dh[11]!=v||dh[0]!=(wid==32?47:60)||dh[1]!=wid||dh[4]!=hh[4]||dh[5]!=hh[5]||dh[14]!=0||dh[15]!=0||do_[0]!=1||do_[1]!=v||do_[2]!=4||do_[3]!=val)return;
 for(int k=2;k<7;k++)if(do_[2*k]!=0)return;
 int use=0,sa=0;for(GI i=0;i<*n;i++){const GI*ih=h+16*i,*io=o+14*i;for(int k=0;k<7;k++)if(io[2*k]==1&&io[2*k+1]==q&&!(k==0&&ih[11]==q&&ih[11]>=0))use++;}
 for(GI i=0;i<s.counts[0];i++)if(s.live[i])for(int k=0;k<32;k++)if(s.args[32*i+k]==q)sa++;if(use!=1||sa!=1||prot[q])return;
 GI ih[7*16]={},io[7*14]={};for(int k=0;k<16;k++)ih[k]=dh[k],ih[16+k]=hh[k];for(int k=0;k<14;k++)io[k]=do_[k],io[14+k]=oo[k];int p[7][5]={};b15b_model_nodes(ih,io,0,w,p,nullptr,2);
 bool req=false,ok=true;for(int a=0;a<2;a++)for(int b=0;b<5;b++)if(p[a][b])req=true;ok&=p[0][0]==1&&p[0][1]==0&&p[0][2]==0&&p[0][3]==0&&p[0][4]==0;ok&=p[1][0]==0&&p[1][1]==0&&p[1][2]==1&&p[1][3]>0&&p[1][4]==0;if(!req)return;if(!ok){atomicAdd(stats+2,1u);return;}
 GI proposed=p[1][3]==1?do_[3]:p[1][3]==2?oo[3]:LLONG_MIN;if(proposed!=val||hh[0]+p[1][2]!=hh[0]+1)return;atomicAdd(stats+1,1u);take[j]=1;idef[j]=di;ival[j]=val;atomicAdd(stats+3,1u);
}
