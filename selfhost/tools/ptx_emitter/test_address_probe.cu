// Compare the native address-model PTX with the original CUDA model.
#include <cuda.h>
#include "ptx_jit_load.h"
#include <cuda_runtime.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "compiler/optimizer/address_weights/g4b16c_core.cu"

__global__ void address_reference(const long long *q,const float *w,int *pred) {
    if(threadIdx.x==0 && blockIdx.x==0) model(q,w,(int (*)[7])pred);
}
#define CUDA_OK(call) do { cudaError_t e=(call); if(e!=cudaSuccess) { \
    fprintf(stderr,"%s: %s\n",#call,cudaGetErrorString(e)); return 2; } } while(0)
#define DRIVER_OK(call) do { CUresult e=(call); if(e!=CUDA_SUCCESS) { \
    const char *s=nullptr; cuGetErrorString(e,&s); \
    fprintf(stderr,"%s: %s\n",#call,s?s:"CUDA driver error"); return 2; } } while(0)

int main(int argc,char **argv) {
    if(argc!=3) { fprintf(stderr,"usage: probe module.ptx weights.f32\n"); return 2; }
    std::vector<float> weights(G4B16C_WEIGHT_COUNT);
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
    DRIVER_OK(cuModuleGetFunction(&fn,module,"ncc_native_address_probe"));
    long long *q=nullptr;
    float *w=nullptr,*work=nullptr;
    int *a=nullptr,*b=nullptr;
    CUDA_OK(cudaMalloc(&q,11*sizeof(long long)));
    CUDA_OK(cudaMalloc(&w,weights.size()*sizeof(float)));
    CUDA_OK(cudaMalloc(&work,5137*sizeof(float)));
    CUDA_OK(cudaMalloc(&a,56*sizeof(int)));
    CUDA_OK(cudaMalloc(&b,56*sizeof(int)));
    CUDA_OK(cudaMemcpy(w,weights.data(),weights.size()*sizeof(float),cudaMemcpyHostToDevice));
    const long long cases[][11]={
        {1,0,0,32,0,0,0,0,8,1,0}, {1,1,1,64,0,0,0,0,-32,4,0},
        {1,1,0,32,0,0,0,0,0,1,0}, {1,0,1,64,0,0,0,0,16,8,0}
    };
    int mismatches=0;
    for(const auto &query:cases) {
        CUDA_OK(cudaMemcpy(q,query,sizeof(query),cudaMemcpyHostToDevice));
        CUDA_OK(cudaMemset(a,0,56*sizeof(int)));
        CUDA_OK(cudaMemset(b,0,56*sizeof(int)));
        address_reference<<<1,1>>>(q,w,a);
        CUDA_OK(cudaGetLastError());
        void *args[]={&q,&w,&b,&work};
        DRIVER_OK(cuLaunchKernel(fn,1,1,1,1,1,1,0,nullptr,args,nullptr));
        CUDA_OK(cudaDeviceSynchronize());
        int ha[56],hb[56];
        CUDA_OK(cudaMemcpy(ha,a,sizeof(ha),cudaMemcpyDeviceToHost));
        CUDA_OK(cudaMemcpy(hb,b,sizeof(hb),cudaMemcpyDeviceToHost));
        for(int i=0;i<56;i++) if(ha[i]!=hb[i]) mismatches++;
    }
    printf("Address cases=4 prediction mismatches=%d\n",mismatches);
    cuModuleUnload(module);
    cudaFree(q); cudaFree(w); cudaFree(work); cudaFree(a); cudaFree(b);
    return mismatches ? 3 : 0;
}
