// Compare the actual production PTX entry with the original CUDA serializer.
#include <cuda.h>
#include <cuda_runtime.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "ptx_jit_load.h"
#include "compiler/middleend/r20_live/feature.h"

__global__ void reference(E2SSA s,const E2I*list,int off,int n,float*x,int*valid) {
    int i=blockIdx.x*blockDim.x+threadIdx.x;
    if(i>=n)return;
    FGraph g;float*z=x+(size_t)i*1024;
    bool yes=extract_graph(s,list[off+i],g)&&pack_graph(g,z);
    valid[off+i]=yes?1:0;
    if(!yes)for(int k=0;k<1024;k++)z[k]=0;
}
#define COK(x) do{cudaError_t e=(x);if(e!=cudaSuccess){fprintf(stderr,"%s: %s\n",#x,cudaGetErrorString(e));return 2;}}while(0)
#define DOK(x) do{CUresult e=(x);if(e!=CUDA_SUCCESS){const char*t=0;cuGetErrorString(e,&t);fprintf(stderr,"%s: %s\n",#x,t?t:"CUDA error");return 2;}}while(0)
template<typename T> static cudaError_t upload(T**p,const T*h,size_t n){
    cudaError_t e=cudaMalloc(p,n*sizeof(T));return e==cudaSuccess?cudaMemcpy(*p,h,n*sizeof(T),cudaMemcpyHostToDevice):e;
}
int main(int argc,char**argv){
    if(argc!=2)return 2;
    COK(cudaSetDevice(0));COK(cudaFree(nullptr));
    COK(cudaDeviceSetLimit(cudaLimitStackSize,65536));
    DOK(cuInit(0));CUmodule mod;CUfunction fn;
    DOK(load_ptx_with_log(&mod,argv[1],0));DOK(cuModuleGetFunction(&fn,mod,"ncc_native_packed_features"));
    int total=0;
    for(int trial=0;trial<16;trial++){
        E2I counts[8]={6,0,0,5,0,0,0,2},rows[42]={},args[192],targets[12],mem[6],call[6],order[5]={0,1,2,3,4};
        unsigned char live[6]={1,1,1,1,1,1};unsigned producer=0;
        std::fill(args,args+192,-1);std::fill(targets,targets+12,-1);
        std::fill(mem,mem+6,-1);std::fill(call,call+6,-1);
        int ops[6]={OP_arg,OP_arg,OP_const,trial%2?OP_add:OP_xor,OP_ret,OP_call};
        for(int i=0;i<6;i++){rows[7*i]=ops[i];rows[7*i+1]=trial%2?6:8;rows[7*i+3]=i==5?0:1;}
        rows[5]=0;rows[12]=1;rows[19]=(E2I)trial*1234567890123LL;
        args[96]=0;args[97]=2;args[128]=3;args[160]=0;args[161]=1;call[5]=1;
        E2I *dc,*dr,*da,*dt,*dm,*dcall,*dorder,*list;
        unsigned char*dl;unsigned*dp;
        COK(upload(&dc,counts,8));COK(upload(&dr,rows,42));COK(upload(&da,args,192));
        COK(upload(&dt,targets,12));COK(upload(&dm,mem,6));COK(upload(&dcall,call,6));
        COK(upload(&dorder,order,5));COK(upload(&dl,live,6));COK(upload(&dp,&producer,1));
        E2I sites[2]={5,trial%2?4:5};COK(upload(&list,sites,2));
        E2SSA s={};s.B=1;s.C=6;s.E=6;s.F=2;s.counts=dc;s.rows=dr;s.args=da;s.targets=dt;
        s.mem=dm;s.call=dcall;s.order=dorder;s.live=dl;s.producer=dp;
        float *a,*b;int *va,*vb;
        COK(cudaMalloc(&a,2048*sizeof(float)));COK(cudaMalloc(&b,2048*sizeof(float)));
        COK(cudaMalloc(&va,2*sizeof(int)));COK(cudaMalloc(&vb,2*sizeof(int)));
        reference<<<1,2>>>(s,list,0,2,a,va);COK(cudaGetLastError());
        int off=0,n=2;void*params[]={&s.B,&s.C,&s.E,&s.F,&dc,&dr,&da,&dt,&dm,&dcall,&dorder,&dl,&dp,&list,&off,&n,&b,&vb};
        DOK(cuLaunchKernel(fn,1,1,1,2,1,1,0,nullptr,params,nullptr));COK(cudaDeviceSynchronize());
        float ha[2048],hb[2048];int hva[2],hvb[2];
        COK(cudaMemcpy(ha,a,sizeof(ha),cudaMemcpyDeviceToHost));COK(cudaMemcpy(hb,b,sizeof(hb),cudaMemcpyDeviceToHost));
        COK(cudaMemcpy(hva,va,sizeof(hva),cudaMemcpyDeviceToHost));COK(cudaMemcpy(hvb,vb,sizeof(hvb),cudaMemcpyDeviceToHost));
        for(int i=0;i<2;i++)if(hva[i]!=hvb[i]){fprintf(stderr,"valid mismatch %d/%d\n",trial,i);return 3;}
        for(int i=0;i<2048;i++)if(!std::isfinite(hb[i])||fabsf(ha[i]-hb[i])>2e-5f){fprintf(stderr,"feature mismatch %d/%d %.9g %.9g\n",trial,i,ha[i],hb[i]);return 3;}
        total+=2;
        void*allocs[]={dc,dr,da,dt,dm,dcall,dorder,list,dl,dp,a,b,va,vb};
        for(void*p:allocs)cudaFree(p);
    }
    cuModuleUnload(mod);printf("PASS: %d packed GPU cases\n",total);return 0;
}
