// Compare the native conditional-branch edit candidate with CUDA on a legal SSA fixture.
#include <cuda.h>
#include <cuda_runtime.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "ptx_jit_load.h"
#include "compiler/optimizer/g4b15_branch/branch_core.h"

__global__ void reference(E2SSA s,const E2I*h,const E2I*o,const float*w,
                          const unsigned*su,const unsigned*mu,const unsigned*prot,
                          const unsigned*defs,int*take,unsigned*stats) {
    E2I j=blockIdx.x;
    int t=threadIdx.x;
    if(!t) take[j]=-1;
    if(j!=0) return; // fixture has seven rows and seven-row windows
    __shared__ float in[238],local[168],hidden[48],logit[80];
    if(!t) atomicAdd(stats,1u);
    for(int p=t;p<238;p+=blockDim.x) {
        E2I cat[6];unsigned char links[5];
        g15_features(h,o,j,p/34,cat,links);
        in[p]=g15_input(w,cat,links,p%34);
    }
    __syncthreads();
    for(int p=t;p<168;p+=blockDim.x)
        local[p]=g15_gelu(g15_dense(w+W_LOCAL_0_WEIGHT,w+W_LOCAL_0_BIAS,in+(p/24)*34,34,p%24));
    __syncthreads();
    if(t<48) hidden[t]=g15_gelu(g15_dense(w+W_HEAD_0_WEIGHT,w+W_HEAD_0_BIAS,local,168,t));
    __syncthreads();
    if(t<80) logit[t]=t<17?g15_dense(w+W_COND_WEIGHT,w+W_COND_BIAS,hidden,48,t):
                            g15_dense(w+W_EDITS_WEIGHT,w+W_EDITS_BIAS,hidden,48,t-17);
    __syncthreads();
    if(!t) {
        int cc=-1,legal=g15_cert(s,7,7,h,o,j,su,mu,prot,defs);
        if(legal>=0) atomicAdd(stats+1,1u);
        if(g15_script(logit,&cc)) {
            atomicAdd(stats+2,1u);
            if(cc==legal) {take[j]=cc;atomicAdd(stats+3,1u);}
        }
    }
}
#define CUDA_OK(call) do {cudaError_t e=(call);if(e!=cudaSuccess){ \
 fprintf(stderr,"%s: %s\n",#call,cudaGetErrorString(e));return 2;}}while(0)
#define DRIVER_OK(call) do {CUresult e=(call);if(e!=CUDA_SUCCESS){const char*s=nullptr; \
 cuGetErrorString(e,&s);fprintf(stderr,"%s: %s\n",#call,s?s:"CUDA error");return 2;}}while(0)
template<class T> static cudaError_t upload(T **dest,const std::vector<unsigned char>& data,size_t &off,size_t n) {
    if(off+n*sizeof(T)>data.size()) return cudaErrorInvalidValue;
    cudaError_t e=cudaMalloc(dest,n*sizeof(T));
    if(e!=cudaSuccess)return e;
    e=cudaMemcpy(*dest,data.data()+off,n*sizeof(T),cudaMemcpyHostToDevice);
    off+=n*sizeof(T);return e;
}
int main(int argc,char**argv) {
    if(argc!=4){fprintf(stderr,"usage: probe module.ptx weights.f32 fixture.bin\n");return 2;}
    FILE *f=fopen(argv[3],"rb");if(!f){perror("fixture");return 2;}
    fseek(f,0,SEEK_END);long len=ftell(f);rewind(f);
    if(len<0){fclose(f);return 2;}
    std::vector<unsigned char> data((size_t)len);
    bool ok=fread(data.data(),1,data.size(),f)==data.size();fclose(f);if(!ok)return 2;
    CUDA_OK(cudaSetDevice(0));CUDA_OK(cudaFree(nullptr));CUDA_OK(cudaDeviceSetLimit(cudaLimitStackSize,32768));
    DRIVER_OK(cuInit(0));CUmodule module;CUfunction fn;
    DRIVER_OK(load_ptx_with_log(&module,argv[1]));
    DRIVER_OK(cuModuleGetFunction(&fn,module,"ncc_native_g15_infer"));
    size_t off=0;
    E2I *counts,*rows,*args,*targets,*mem,*call,*h,*o;
    unsigned char *live;unsigned *producer,*su,*mu,*prot,*defs;
    CUDA_OK(upload(&counts,data,off,8));CUDA_OK(upload(&rows,data,off,16*7));
    CUDA_OK(upload(&args,data,off,16*32));CUDA_OK(upload(&targets,data,off,32));
    CUDA_OK(upload(&mem,data,off,16));CUDA_OK(upload(&call,data,off,16));
    CUDA_OK(upload(&live,data,off,16));CUDA_OK(upload(&producer,data,off,1));
    CUDA_OK(upload(&h,data,off,7*16));CUDA_OK(upload(&o,data,off,7*14));
    CUDA_OK(upload(&su,data,off,48));CUDA_OK(upload(&mu,data,off,48));
    CUDA_OK(upload(&prot,data,off,48));CUDA_OK(upload(&defs,data,off,48));
    if(off!=data.size()){fprintf(stderr,"Unexpected fixture length\n");return 2;}
    std::vector<float> weights(G4B15_WEIGHT_COUNT);
    f=fopen(argv[2],"rb");if(!f){perror("weights");return 2;}
    ok=fread(weights.data(),sizeof(float),weights.size(),f)==weights.size()&&fgetc(f)==EOF;
    fclose(f);if(!ok)return 2;
    float*w;int *a,*b;unsigned *sa,*sb;E2I*n;unsigned *status;
    CUDA_OK(cudaMalloc(&w,weights.size()*sizeof(float)));
    CUDA_OK(cudaMemcpy(w,weights.data(),weights.size()*sizeof(float),cudaMemcpyHostToDevice));
    CUDA_OK(cudaMalloc(&a,7*sizeof(int)));CUDA_OK(cudaMalloc(&b,7*sizeof(int)));
    CUDA_OK(cudaMalloc(&sa,4*sizeof(unsigned)));CUDA_OK(cudaMalloc(&sb,4*sizeof(unsigned)));
    CUDA_OK(cudaMemset(sa,0,4*sizeof(unsigned)));CUDA_OK(cudaMemset(sb,0,4*sizeof(unsigned)));
    CUDA_OK(cudaMalloc(&n,sizeof(E2I)));CUDA_OK(cudaMalloc(&status,sizeof(unsigned)));
    E2I seven=7,C=16,E=16,K=4;unsigned zero=0;
    CUDA_OK(cudaMemcpy(n,&seven,sizeof(seven),cudaMemcpyHostToDevice));
    CUDA_OK(cudaMemcpy(status,&zero,sizeof(zero),cudaMemcpyHostToDevice));
    E2SSA s={};s.B=1;s.C=C;s.E=E;s.K=K;s.counts=counts;s.rows=rows;s.args=args;
    s.targets=targets;s.mem=mem;s.call=call;s.live=live;s.producer=producer;
    reference<<<7,128>>>(s,h,o,w,su,mu,prot,defs,a,sa);CUDA_OK(cudaGetLastError());
    void *params[]={&C,&E,&K,&counts,&rows,&args,&targets,&mem,&call,&live,&producer,
                    &seven,&n,&status,&h,&o,&w,&su,&mu,&prot,&defs,&b,&sb};
    DRIVER_OK(cuLaunchKernel(fn,7,1,1,1,1,1,0,nullptr,params,nullptr));
    CUDA_OK(cudaDeviceSynchronize());
    int ha[7],hb[7];unsigned hsa[4],hsb[4];
    CUDA_OK(cudaMemcpy(ha,a,sizeof(ha),cudaMemcpyDeviceToHost));
    CUDA_OK(cudaMemcpy(hb,b,sizeof(hb),cudaMemcpyDeviceToHost));
    CUDA_OK(cudaMemcpy(hsa,sa,sizeof(hsa),cudaMemcpyDeviceToHost));
    CUDA_OK(cudaMemcpy(hsb,sb,sizeof(hsb),cudaMemcpyDeviceToHost));
    int diff=0;for(int i=0;i<7;i++)diff+=ha[i]!=hb[i];
    for(int i=0;i<4;i++)diff+=hsa[i]!=hsb[i];
    printf("Conditional-branch edit candidate differences=%d reference legal=%u native legal=%u\n",diff,hsa[1],hsb[1]);
    cuModuleUnload(module);
    return diff||hsa[1]!=1?3:0;
}
