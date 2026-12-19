// Compare the native B15B probe with the original CUDA model on one GPU.
#include <cuda.h>
#include "ptx_jit_load.h"
#include <cuda_runtime.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
using E2I = long long;
#include "compiler/optimizer/g4b15_branch/shared_core.cuh"

__global__ void reference_model(const E2I *h,const E2I *o,int j,const float *w,
                                 int *pred,float *debug,int nodes) {
    if (threadIdx.x == 0 && blockIdx.x == 0)
        b15b_model_nodes(h,o,j,w,(int (*)[5])pred,debug,nodes);
}

#define CUDA_OK(call) do { cudaError_t e=(call); if(e!=cudaSuccess) { \
    fprintf(stderr,"%s: %s\n",#call,cudaGetErrorString(e)); return 2; } } while(0)
#define DRIVER_OK(call) do { CUresult e=(call); if(e!=CUDA_SUCCESS) { \
    const char *s=nullptr; cuGetErrorString(e,&s); \
    fprintf(stderr,"%s: %s\n",#call,s?s:"CUDA driver error"); return 2; } } while(0)

int main(int argc,char **argv) {
    if(argc!=3) { fprintf(stderr,"usage: probe module.ptx weights.f32\n"); return 2; }
    std::vector<float> weights(27244);
    FILE *file=fopen(argv[2],"rb");
    if(!file) { perror("weights"); return 2; }
    bool valid=fread(weights.data(),sizeof(float),weights.size(),file)==weights.size() && fgetc(file)==EOF;
    fclose(file);
    if(!valid) { fprintf(stderr,"Unexpected weight length\n"); return 2; }
    CUDA_OK(cudaSetDevice(0));
    CUDA_OK(cudaFree(nullptr));
    CUDA_OK(cudaDeviceSetLimit(cudaLimitStackSize,32768));
    DRIVER_OK(cuInit(0));
    CUmodule module; CUfunction fn;
    DRIVER_OK(load_ptx_with_log(&module,argv[1]));
    DRIVER_OK(cuModuleGetFunction(&fn,module,"ncc_native_b15b_probe"));
    E2I *h=nullptr,*o=nullptr;
    float *w=nullptr,*rd=nullptr,*nd=nullptr;
    int *rp=nullptr,*np=nullptr;
    CUDA_OK(cudaMalloc(&h,8*16*sizeof(E2I)));
    CUDA_OK(cudaMalloc(&o,8*14*sizeof(E2I)));
    CUDA_OK(cudaMalloc(&w,weights.size()*sizeof(float)));
    CUDA_OK(cudaMalloc(&rd,1526*sizeof(float)));
    CUDA_OK(cudaMalloc(&nd,1526*sizeof(float)));
    CUDA_OK(cudaMalloc(&rp,35*sizeof(int)));
    CUDA_OK(cudaMalloc(&np,35*sizeof(int)));
    CUDA_OK(cudaMemcpy(w,weights.data(),weights.size()*sizeof(float),cudaMemcpyHostToDevice));
    unsigned state=42, mismatches=0, cases=0;
    float max_error=0;
    std::vector<E2I> hh(8*16),oo(8*14);
    std::vector<int> a(35),b(35);
    std::vector<float> da(1526),db(1526);
    for(int trial=0;trial<8;trial++) {
        auto next=[&]() { state=1664525u*state+1013904223u; return state; };
        for(auto &v:hh) v=(E2I)((next()>>16)%102)-2;
        for(auto &v:oo) v=(E2I)((next()>>16)%14)-2;
        CUDA_OK(cudaMemcpy(h,hh.data(),hh.size()*sizeof(E2I),cudaMemcpyHostToDevice));
        CUDA_OK(cudaMemcpy(o,oo.data(),oo.size()*sizeof(E2I),cudaMemcpyHostToDevice));
        for(int nodes : {2,7}) {
            int j=1;
            CUDA_OK(cudaMemset(rd,0,1526*sizeof(float)));
            CUDA_OK(cudaMemset(nd,0,1526*sizeof(float)));
            CUDA_OK(cudaMemset(rp,0,35*sizeof(int)));
            CUDA_OK(cudaMemset(np,0,35*sizeof(int)));
            reference_model<<<1,1>>>(h,o,j,w,rp,rd,nodes);
            CUDA_OK(cudaGetLastError());
            void *args[]={&h,&o,&j,&w,&np,&nd,&nodes};
            DRIVER_OK(cuLaunchKernel(fn,1,1,1,1,1,1,0,nullptr,args,nullptr));
            CUDA_OK(cudaDeviceSynchronize());
            CUDA_OK(cudaMemcpy(a.data(),rp,35*sizeof(int),cudaMemcpyDeviceToHost));
            CUDA_OK(cudaMemcpy(b.data(),np,35*sizeof(int),cudaMemcpyDeviceToHost));
            CUDA_OK(cudaMemcpy(da.data(),rd,1526*sizeof(float),cudaMemcpyDeviceToHost));
            CUDA_OK(cudaMemcpy(db.data(),nd,1526*sizeof(float),cudaMemcpyDeviceToHost));
            for(int k=0;k<nodes*5;k++) if(a[k]!=b[k]) mismatches++;
            for(int k=0;k<1526;k++) {
                float err=fabsf(da[k]-db[k]);
                if(!std::isfinite(err)) { fprintf(stderr,"Nonfinite comparison\n"); return 3; }
                max_error=std::max(max_error,err);
            }
            cases++;
        }
    }
    printf("Cases=%u prediction mismatches=%u max absolute debug difference=%.9g\n",
           cases,mismatches,max_error);
    cuModuleUnload(module);
    cudaFree(h); cudaFree(o); cudaFree(w); cudaFree(rd); cudaFree(nd); cudaFree(rp); cudaFree(np);
    return mismatches ? 3 : 0;
}
