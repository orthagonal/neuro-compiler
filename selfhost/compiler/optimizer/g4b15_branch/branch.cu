#include <cuda_runtime.h>
#include <cub/device/device_scan.cuh>
#include <cstdio>
#include <cstring>
#include <vector>
#include "branch_core.h"
#include "shared_core.cuh"
extern "C" {
#include "compiler/middleend/sha256/sha256.h"
}
/* Actual model features, all inference and certification on device. The host
 * handles only immutable model IO, launch geometry and memory allocation. */
__device__ void g15_inc(unsigned*p,GI v,GI n){if(v>=0&&v<n)atomicAdd(p+v,1u);}
__global__ void g15_refs(E2SSA s,GI O,const GI*n,const unsigned*status,const GI*h,const GI*o,const GI*guard,unsigned*su,unsigned*mu,unsigned*prot,unsigned*defs){
 GI j=(GI)blockIdx.x*blockDim.x+threadIdx.x,V=3*s.C,ct=s.counts[0],np=s.counts[4];if(*s.producer||*status||ct<0||ct>s.C||np<0||np>s.P||*n<0||*n>O)return;
 if(j<ct&&s.live[j]){for(int k=0;k<32;k++)g15_inc(su,s.args[32*j+k],s.C);g15_inc(prot,s.mem[j],V);if(s.mem[j]>=0||s.call[j]>=0)g15_inc(prot,j,V);}
 if(j<s.C&&guard&&guard[j])g15_inc(prot,j,V);
 if(j<np){g15_inc(prot,s.phi[3*j],V);g15_inc(prot,s.phi[3*j+2],V);}
 if(j<*n){const GI*q=h+16*j,*p=o+14*j;GI d=q[11];g15_inc(defs,d,V);for(int k=0;k<7;k++)if(p[2*k]==1&&(k||p[1]!=d||d<0))g15_inc(mu,p[2*k+1],V);}
}
__global__ void g15_infer(E2SSA s,GI O,const GI*n,const unsigned*status,const GI*h,const GI*o,const float*w,const unsigned*su,const unsigned*mu,const unsigned*prot,const unsigned*defs,int*take,unsigned*stats){
 GI j=blockIdx.x;int t=threadIdx.x;
 if(!t)take[j]=-1;
 if(*status||*s.producer||s.counts[0]<0||s.counts[0]>s.C||*n<0||*n>O||j+6>=*n||h[16*j]!=47)return;
 if(!t)atomicAdd(stats,1u);
 __shared__ float in[7*34],local[7*24],hidden[48],logit[80];
 for(int p=t;p<7*34;p+=blockDim.x){GI cat[6];unsigned char links[5];g15_features(h,o,j,p/34,cat,links);in[p]=g15_input(w,cat,links,p%34);}__syncthreads();
 for(int p=t;p<7*24;p+=blockDim.x)local[p]=g15_gelu(g15_dense(w+W_LOCAL_0_WEIGHT,w+W_LOCAL_0_BIAS,in+(p/24)*34,34,p%24));__syncthreads();
 if(t<48)hidden[t]=g15_gelu(g15_dense(w+W_HEAD_0_WEIGHT,w+W_HEAD_0_BIAS,local,168,t));__syncthreads();
 if(t<80)logit[t]=t<17?g15_dense(w+W_COND_WEIGHT,w+W_COND_BIAS,hidden,48,t):g15_dense(w+W_EDITS_WEIGHT,w+W_EDITS_BIAS,hidden,48,t-17);__syncthreads();
 if(!t){int cc=-1,legal=g15_cert(s,O,*n,h,o,j,su,mu,prot,defs);if(legal>=0)atomicAdd(stats+1,1u);if(g15_script(logit,&cc)){atomicAdd(stats+2,1u);if(cc==legal){take[j]=cc;atomicAdd(stats+3,1u);}}}
}
__global__ void g15b_infer(E2SSA s,GI O,const GI*n,const unsigned*status,const GI*h,const GI*o,const float*w,const unsigned*su,const unsigned*mu,const unsigned*prot,const unsigned*defs,int*take,int*decoded,float*model_debug,unsigned*stats){
 GI j=blockIdx.x;int t=threadIdx.x;
 if(!t)take[j]=-1;
 if(*status||*s.producer||s.counts[0]<0||s.counts[0]>s.C||*n<0||*n>O||j+6>=*n||h[16*j]!=47)return;
 if(!t){atomicAdd(stats,1u);int p[7][5];b15b_model(h,o,j,w,p,(model_debug&&j==78)?model_debug:nullptr);if(decoded)for(int a=0;a<7;a++)for(int b=0;b<5;b++)decoded[(j*7+a)*5+b]=p[a][b];int cc=-1,legal=g15_cert(s,O,*n,h,o,j,su,mu,prot,defs);if(legal>=0)atomicAdd(stats+1,1u);bool requested=true;for(int a=0;a<4;a++)if(p[a][0]!=1)requested=false;for(int a=4;a<7;a++)if(p[a][0]!=0)requested=false;if(p[4][1]!=3||p[5][4]!=4||p[5][1]!=0||p[6][1]!=0)requested=false;if(requested){atomicAdd(stats+2,1u);cc=h[16*(j+p[5][4]-1)+13];if(cc==legal){take[j]=cc;atomicAdd(stats+3,1u);}}}
}
__global__ void g15_keep(GI O,const GI*n,const int*take,int*keep){GI j=(GI)blockIdx.x*blockDim.x+threadIdx.x;if(j>=O)return;bool k=j<*n;for(int d=0;d<4;d++)if(j>=d&&take[j-d]>=0)k=false;keep[j]=k;}
__global__ void g15_pack(GI O,const int*take,const int*keep,const int*prefix,const unsigned*stats,const GI*h,const GI*o,GI*dh,GI*do_){
 GI j=(GI)blockIdx.x*blockDim.x+threadIdx.x;if(j>=O||!stats[3])return;GI total=prefix[O-1]+keep[O-1],dest=keep[j]?prefix[j]:total+j-prefix[j];g15_edit_row(O,j,take,h,o,dh+16*dest,do_+14*dest);
}
__global__ void g15_commit(GI O,GI C,GI K,const int*keep,const int*prefix,const unsigned*stats,const GI*dh,const GI*do_,GI*h,GI*o,GI*ro,GI*bo,GI*n){
 GI j=(GI)blockIdx.x*blockDim.x+threadIdx.x;if(!stats[3])return;GI total=prefix[O-1]+keep[O-1];
 if(j<O){for(int k=0;k<16;k++)h[j*16+k]=dh[j*16+k];for(int k=0;k<14;k++)o[j*14+k]=do_[j*14+k];}
 if(j<=C){GI v=ro[j];ro[j]=v<=0?0:v>=O?total:prefix[v];}if(j<=K){GI v=bo[j];bo[j]=v<=0?0:v>=O?total:prefix[v];}if(j==0)*n=total;
}
struct G15Alloc {std::vector<void*> own;~G15Alloc(){for(void*p:own)cudaFree(p);}template<class T> cudaError_t alloc(T**p,size_t n){cudaError_t e=cudaMalloc((void**)p,n*sizeof(T));if(e==cudaSuccess)own.push_back(*p);return e;}};
#define G15_OK(x) do{cudaError_t e=(x);if(e!=cudaSuccess){fprintf(stderr,"G4B15 CUDA %s: %s\n",#x,cudaGetErrorString(e));return (int)e;}}while(0)
#define G15_LAUNCH() G15_OK(cudaPeekAtLastError())
static unsigned grid(GI n){return (unsigned)((n+127)/128);}
extern "C" int g4b15_branch_run(const E2Runtime*rt,const E2SSA*s,E2Result*r,const GI*guard){
 if(!rt||!rt->sync||!s||!r||s->B!=1||s->C<1||s->C>1000000||s->P<0||s->P>1000000||s->K<1||s->K>4096||r->O<1||r->O>65535||!s->counts||!s->rows||!s->args||!s->mem||!s->call||!s->targets||!s->live||!s->producer||(s->P&&!s->phi)||!r->count||!r->headers||!r->operands||!r->mir_status||!r->row_offsets||!r->block_offsets)return 1;
 GI O=r->O,C=s->C,K=s->K,V=3*C;if(O<7)return 0;int rc=rt->sync(rt->user);if(rc)return rc;
 const char*path="assets/weights/g4b15b_shared/weights.f32";char digest[65];if(ak_sha256_file(path,digest)||strcmp(digest,B15B_WEIGHT_SHA)){fprintf(stderr,"G4B15B frozen weights missing or invalid\n");return 1;}FILE*f=fopen(path,"rb");if(!f)return 1;std::vector<float>host(B15B_WEIGHT_COUNT);bool ok=fread(host.data(),4,host.size(),f)==host.size()&&fgetc(f)==EOF;fclose(f);if(!ok)return 1;
 G15Alloc a;float*w=nullptr,*model_debug=nullptr;unsigned *su=nullptr,*mu=nullptr,*prot=nullptr,*defs=nullptr,*stats=nullptr;int*take=nullptr,*decoded=nullptr,*keep=nullptr,*prefix=nullptr;GI *dh=nullptr,*do_=nullptr;void*scan=nullptr;
 G15_OK(a.alloc(&w,host.size()));G15_OK(cudaMemcpy(w,host.data(),host.size()*4,cudaMemcpyHostToDevice));G15_OK(a.alloc(&su,C));G15_OK(a.alloc(&mu,V));G15_OK(a.alloc(&prot,V));G15_OK(a.alloc(&defs,V));G15_OK(a.alloc(&stats,4));G15_OK(a.alloc(&take,O));G15_OK(a.alloc(&keep,O));G15_OK(a.alloc(&prefix,O));G15_OK(a.alloc(&dh,16*O));G15_OK(a.alloc(&do_,14*O));
 G15_OK(cudaMemset(su,0,C*4));G15_OK(cudaMemset(mu,0,V*4));G15_OK(cudaMemset(prot,0,V*4));G15_OK(cudaMemset(defs,0,V*4));G15_OK(cudaMemset(stats,0,16));
 bool debug=getenv("NCC_G4B15B_DIAGNOSTICS")!=nullptr;if(debug){G15_OK(a.alloc(&decoded,(size_t)O*35));G15_OK(cudaMemset(decoded,0,(size_t)O*35*sizeof(int)));G15_OK(a.alloc(&model_debug,1526));G15_OK(cudaMemset(model_debug,0,1526*sizeof(float)));}
 GI N=C>O?C:O;if(s->P>N)N=s->P;g15_refs<<<grid(N),128>>>(*s,O,r->count,r->mir_status,r->headers,r->operands,guard,su,mu,prot,defs);G15_LAUNCH();
 g15b_infer<<<(unsigned)O,128>>>(*s,O,r->count,r->mir_status,r->headers,r->operands,w,su,mu,prot,defs,take,decoded,model_debug,stats);G15_LAUNCH();
 g15_keep<<<grid(O),128>>>(O,r->count,take,keep);G15_LAUNCH();size_t bytes=0;G15_OK(cub::DeviceScan::ExclusiveSum(nullptr,bytes,keep,prefix,(int)O));unsigned char*mem=nullptr;G15_OK(a.alloc(&mem,bytes?bytes:1));scan=mem;G15_OK(cub::DeviceScan::ExclusiveSum(scan,bytes,keep,prefix,(int)O));
 g15_pack<<<grid(O),128>>>(O,take,keep,prefix,stats,r->headers,r->operands,dh,do_);G15_LAUNCH();N=O>C+1?O:C+1;if(K+1>N)N=K+1;g15_commit<<<grid(N),128>>>(O,C,K,keep,prefix,stats,dh,do_,r->headers,r->operands,r->row_offsets,r->block_offsets,r->count);G15_LAUNCH();G15_OK(cudaDeviceSynchronize());unsigned observed[4]={};G15_OK(cudaMemcpy(observed,stats,16,cudaMemcpyDeviceToHost));printf("G4B15B shared branch: broad=%u legal=%u proposed=%u committed=%u\n",observed[0],observed[1],observed[2],observed[3]);if(debug){std::vector<int>dp((size_t)O*35);G15_OK(cudaMemcpy(dp.data(),decoded,(size_t)O*35*sizeof(int),cudaMemcpyDeviceToHost));std::vector<float>md(1526);G15_OK(cudaMemcpy(md.data(),model_debug,1526*sizeof(float),cudaMemcpyDeviceToHost));printf("G4B15B debug x");for(int a=0;a<1526;a++)printf("%.9g,",md[a]);printf("\nG4B15B predictions");for(GI j=0;j<O;j++)if(dp[(size_t)j*35+0]){printf(" %lld:",(long long)j);for(int a=0;a<35;a++)printf("%d,",dp[(size_t)j*35+a]);}printf("\n");}return 0;
}
#undef G15_OK
#undef G15_LAUNCH
