// Compare shared MIR edit and address-mode predictors with their original CUDA kernels.
#include <cuda.h>
#include <cuda_runtime.h>
#include <cstdio>
#include <algorithm>
#include <vector>
#include "ptx_jit_load.h"
#include "reference_kernels.cuh"
#include "compiler/optimizer/address_weights/g4b16c_core.cu"
#define COK(x) do{cudaError_t e=(x);if(e!=cudaSuccess){fprintf(stderr,"%s: %s\n",#x,cudaGetErrorString(e));return 2;}}while(0)
#define DOK(x) do{CUresult e=(x);if(e!=CUDA_SUCCESS){const char*t=0;cuGetErrorString(e,&t);fprintf(stderr,"%s: %s\n",#x,t?t:"CUDA error");return 2;}}while(0)
template<typename T> static cudaError_t upload(T**p,const void*h,size_t n){
    cudaError_t e=cudaMalloc(p,n*sizeof(T));return e==cudaSuccess?cudaMemcpy(*p,h,n*sizeof(T),cudaMemcpyHostToDevice):e;
}
static bool read_weights(const char*path,size_t n,std::vector<float>&v){
    FILE*f=fopen(path,"rb");if(!f)return false;v.resize(n);
    bool ok=fread(v.data(),sizeof(float),n,f)==n&&fgetc(f)==EOF;fclose(f);return ok;
}
int main(int argc,char**argv){
    if(argc!=6){fprintf(stderr,"usage: compare b15b.ptx address.ptx b15b.f32 address.f32 fixture.bin\n");return 2;}
    COK(cudaSetDevice(0));COK(cudaFree(nullptr));COK(cudaDeviceSetLimit(cudaLimitStackSize,65536));DOK(cuInit(0));
    CUmodule bm,am;CUfunction bf,im,af;
    DOK(load_ptx_with_log(&bm,argv[1]));DOK(load_ptx_with_log(&am,argv[2]));
    DOK(cuModuleGetFunction(&bf,bm,"ncc_native_g15b_infer"));
    DOK(cuModuleGetFunction(&im,bm,"ncc_native_g15b_imm_infer"));
    DOK(cuModuleGetFunction(&af,am,"ncc_native_ncc_g4b16c_kernel"));
    FILE*f=fopen(argv[5],"rb");if(!f)return 2;
    const size_t bytes=8*8+16*7*8+16*32*8+32*8+16*8+16*8+16+4+7*16*8+7*14*8+4*48*4;
    std::vector<unsigned char> buf(bytes);bool ok=fread(buf.data(),1,bytes,f)==bytes&&fgetc(f)==EOF;fclose(f);if(!ok)return 2;
    size_t off=0;
    auto next=[&](size_t n){void*p=buf.data()+off;off+=n;return p;};
    E2I *counts,*rows,*args,*targets,*mem,*call,*h,*o;
    unsigned char*live;unsigned *prod,*su,*mu,*prot,*defs;
    COK(upload(&counts,next(8*8),8));COK(upload(&rows,next(16*7*8),16*7));
    COK(upload(&args,next(16*32*8),16*32));COK(upload(&targets,next(32*8),32));
    COK(upload(&mem,next(16*8),16));COK(upload(&call,next(16*8),16));
    COK(upload(&live,next(16),16));COK(upload(&prod,next(4),1));
    COK(upload(&h,next(7*16*8),7*16));COK(upload(&o,next(7*14*8),7*14));
    COK(upload(&su,next(48*4),48));COK(upload(&mu,next(48*4),48));
    COK(upload(&prot,next(48*4),48));COK(upload(&defs,next(48*4),48));
    std::vector<float> weights;float *w;
    if(!read_weights(argv[3],B15B_WEIGHT_COUNT,weights))return 2;
    COK(upload(&w,weights.data(),weights.size()));
    E2I *dn,*guard;E2I seven=7,cv=16,ev=16,kv=4;unsigned zero=0,*status;
    COK(upload(&dn,&seven,1));E2I guards[16]={};COK(upload(&guard,guards,16));COK(upload(&status,&zero,1));
    E2SSA s={};s.B=1;s.C=cv;s.E=ev;s.K=kv;s.counts=counts;s.rows=rows;s.args=args;
    s.targets=targets;s.mem=mem;s.call=call;s.live=live;s.producer=prod;
    int *ta,*tb,*pa,*pb;unsigned *sa,*sb;E2I *da,*db,*va,*vb;
    COK(cudaMalloc(&ta,7*4));COK(cudaMalloc(&tb,7*4));COK(cudaMalloc(&pa,7*35*4));COK(cudaMalloc(&pb,7*35*4));
    COK(cudaMalloc(&sa,16));COK(cudaMalloc(&sb,16));COK(cudaMalloc(&da,7*8));COK(cudaMalloc(&db,7*8));
    COK(cudaMalloc(&va,7*8));COK(cudaMalloc(&vb,7*8));
    auto compare=[&](void*a,void*b,size_t n){std::vector<unsigned char>x(n),y(n);
            if(cudaMemcpy(x.data(),a,n,cudaMemcpyDeviceToHost)!=cudaSuccess||
               cudaMemcpy(y.data(),b,n,cudaMemcpyDeviceToHost)!=cudaSuccess)return 1;
            return (int)!std::equal(x.begin(),x.end(),y.begin());};
    int diffs=0;
    for(int mode=0;mode<2;mode++){
        COK(cudaMemset(ta,0xff,28));COK(cudaMemset(tb,0xff,28));COK(cudaMemset(pa,0,7*35*4));COK(cudaMemset(pb,0,7*35*4));
        COK(cudaMemset(sa,0,16));COK(cudaMemset(sb,0,16));COK(cudaMemset(da,0,56));COK(cudaMemset(db,0,56));
        COK(cudaMemset(va,0,56));COK(cudaMemset(vb,0,56));
        if(!mode){
            g15b_infer<<<7,1>>>(s,7,dn,status,h,o,w,su,mu,prot,defs,ta,pa,nullptr,sa);COK(cudaGetLastError());
            void*params[]={&cv,&ev,&kv,&counts,&rows,&args,&targets,&mem,&call,&live,&prod,&seven,&dn,&status,&h,&o,&w,&su,&mu,&prot,&defs,&tb,&pb};
            float*debug=nullptr;std::vector<void*> p(params,params+23);p.push_back(&debug);p.push_back(&sb);
            DOK(cuLaunchKernel(bf,7,1,1,1,1,1,0,nullptr,p.data(),nullptr));
        }else{
            g15b_imm_infer<<<7,1>>>(s,7,dn,status,guard,h,o,w,prot,ta,da,va,sa);COK(cudaGetLastError());
            void*params[]={&cv,&ev,&kv,&counts,&rows,&args,&targets,&mem,&call,&live,&prod,&seven,&dn,&status,&guard,&h,&o,&w,&prot,&tb,&db,&vb,&sb};
            DOK(cuLaunchKernel(im,7,1,1,1,1,1,0,nullptr,params,nullptr));
        }
        COK(cudaDeviceSynchronize());
        diffs+=compare(ta,tb,28)+compare(sa,sb,16);
        if(mode)diffs+=compare(da,db,56)+compare(va,vb,56);
        else diffs+=compare(pa,pb,7*35*4);
    }
    if(!read_weights(argv[4],G4B16C_WEIGHT_COUNT,weights))return 2;
    float*aw;COK(upload(&aw,weights.data(),weights.size()));
    E2I *q,*ca,*cb;unsigned *d1,*d2;COK(cudaMalloc(&q,88));COK(cudaMalloc(&ca,40));COK(cudaMalloc(&cb,40));
    COK(cudaMalloc(&d1,4));COK(cudaMalloc(&d2,4));
    const E2I cases[][11]={{1,0,0,32,0,0,0,0,8,1,0},{1,1,1,64,0,0,0,0,-32,4,0},
                          {1,1,0,32,0,0,0,0,0,1,0},{1,0,1,64,0,0,0,0,16,8,0}};
    for(const auto &query:cases){
        COK(cudaMemcpy(q,query,88,cudaMemcpyHostToDevice));COK(cudaMemset(ca,0,40));COK(cudaMemset(cb,0,40));
        COK(cudaMemset(d1,0,4));COK(cudaMemset(d2,0,4));
        ncc_g4b16c_kernel<<<1,1>>>(1,q,aw,ca,d1);COK(cudaGetLastError());
        E2I one=1;void*params[]={&one,&q,&aw,&cb,&d2};
        DOK(cuLaunchKernel(af,1,1,1,1,1,1,0,nullptr,params,nullptr));COK(cudaDeviceSynchronize());
        diffs+=compare(ca,cb,40)+compare(d1,d2,4);
    }
    cuModuleUnload(bm);cuModuleUnload(am);
    printf("Shared MIR edit/address-mode predictor differences=%d\n",diffs);return diffs?3:0;
}
