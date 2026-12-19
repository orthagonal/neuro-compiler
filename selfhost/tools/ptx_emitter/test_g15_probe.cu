// Compare the native G15 model probe against the original CUDA forward pass.
#include <cuda.h>
#include <cuda_runtime.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "ptx_jit_load.h"
#include "compiler/optimizer/g4b15_branch/branch_core.h"

__global__ void reference_g15(const E2I *h,const E2I *o,const float *w,int j,float *out) {
    int t=threadIdx.x;
    __shared__ float in[238], local[168], hidden[48];
    for(int p=t;p<238;p+=blockDim.x) {
        E2I cat[6]; unsigned char links[5];
        g15_features(h,o,j,p/34,cat,links);
        in[p]=g15_input(w,cat,links,p%34);
    }
    __syncthreads();
    for(int p=t;p<168;p+=blockDim.x)
        local[p]=g15_gelu(g15_dense(w+W_LOCAL_0_WEIGHT,w+W_LOCAL_0_BIAS,in+(p/24)*34,34,p%24));
    __syncthreads();
    if(t<48) hidden[t]=g15_gelu(g15_dense(w+W_HEAD_0_WEIGHT,w+W_HEAD_0_BIAS,local,168,t));
    __syncthreads();
    if(t<80) out[t]=t<17?g15_dense(w+W_COND_WEIGHT,w+W_COND_BIAS,hidden,48,t):
                         g15_dense(w+W_EDITS_WEIGHT,w+W_EDITS_BIAS,hidden,48,t-17);
}
#define CUDA_OK(call) do { cudaError_t e=(call); if(e!=cudaSuccess) { \
 fprintf(stderr,"%s: %s\n",#call,cudaGetErrorString(e)); return 2; } } while(0)
#define DRIVER_OK(call) do { CUresult e=(call); if(e!=CUDA_SUCCESS) { const char *s=nullptr; \
 cuGetErrorString(e,&s); fprintf(stderr,"%s: %s\n",#call,s?s:"CUDA driver error"); return 2; } } while(0)
int main(int argc,char **argv) {
    if(argc!=3) { fprintf(stderr,"usage: probe module.ptx weights.f32\n"); return 2; }
    std::vector<float> weights(G4B15_WEIGHT_COUNT);
    FILE *f=fopen(argv[2],"rb");
    if(!f) { perror("weights"); return 2; }
    bool valid=fread(weights.data(),sizeof(float),weights.size(),f)==weights.size() && fgetc(f)==EOF;
    fclose(f);
    if(!valid) { fprintf(stderr,"Unexpected weight length\n"); return 2; }
    CUDA_OK(cudaSetDevice(0)); CUDA_OK(cudaFree(nullptr)); DRIVER_OK(cuInit(0));
    CUmodule module; CUfunction fn;
    DRIVER_OK(load_ptx_with_log(&module,argv[1]));
    DRIVER_OK(cuModuleGetFunction(&fn,module,"ncc_native_g15_probe"));
    E2I *h=nullptr,*o=nullptr; float *w=nullptr,*a=nullptr,*b=nullptr;
    CUDA_OK(cudaMalloc(&h,8*16*sizeof(E2I))); CUDA_OK(cudaMalloc(&o,8*14*sizeof(E2I)));
    CUDA_OK(cudaMalloc(&w,weights.size()*sizeof(float)));
    CUDA_OK(cudaMalloc(&a,80*sizeof(float))); CUDA_OK(cudaMalloc(&b,80*sizeof(float)));
    CUDA_OK(cudaMemcpy(w,weights.data(),weights.size()*sizeof(float),cudaMemcpyHostToDevice));
    std::vector<E2I> hh(8*16),oo(8*14); float ra[80],rb[80];
    unsigned state=42; int mismatches=0; float max_error=0;
    auto next=[&]() { state=1664525u*state+1013904223u; return state; };
    for(int trial=0;trial<16;trial++) {
        for(auto &v:hh) v=(E2I)((next()>>16)%140)-2;
        for(auto &v:oo) v=(E2I)((next()>>16)%14)-2;
        CUDA_OK(cudaMemcpy(h,hh.data(),hh.size()*sizeof(E2I),cudaMemcpyHostToDevice));
        CUDA_OK(cudaMemcpy(o,oo.data(),oo.size()*sizeof(E2I),cudaMemcpyHostToDevice));
        int j=1;
        reference_g15<<<1,128>>>(h,o,w,j,a); CUDA_OK(cudaGetLastError());
        void *args[]={&h,&o,&w,&j,&b};
        DRIVER_OK(cuLaunchKernel(fn,1,1,1,1,1,1,0,nullptr,args,nullptr));
        CUDA_OK(cudaDeviceSynchronize());
        CUDA_OK(cudaMemcpy(ra,a,sizeof(ra),cudaMemcpyDeviceToHost));
        CUDA_OK(cudaMemcpy(rb,b,sizeof(rb),cudaMemcpyDeviceToHost));
        for(int k=0;k<80;k++) {
            float err=std::fabs(ra[k]-rb[k]);
            if(!std::isfinite(err)) { fprintf(stderr,"Nonfinite logits\n"); return 3; }
            max_error=std::max(max_error,err);
        }
        for(int head=0;head<8;head++) {
            int start=head?17+(head-1)*9:0, n=head?9:17, ia=0,ib=0;
            for(int k=1;k<n;k++) {
                if(ra[start+k]>ra[start+ia]) ia=k;
                if(rb[start+k]>rb[start+ib]) ib=k;
            }
            if(ia!=ib) mismatches++;
        }
    }
    printf("G15 cases=16 prediction mismatches=%d max absolute logit difference=%.9g\n",mismatches,max_error);
    cuModuleUnload(module);
    cudaFree(h); cudaFree(o); cudaFree(w); cudaFree(a); cudaFree(b);
    return mismatches?3:0;
}
