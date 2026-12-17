/* Exact CUDA/cuBLAS inference from the qualified R20 model gate. */
#include <cuda_runtime.h>
#include <cublas_v2.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cmath>
#include <cfloat>
#include <cstdint>
constexpr int D=1024,H=128,S=4395,MB=256,N=32426,OLD=32416;
#define CUDA(x) do{cudaError_t e=(x);if(e!=cudaSuccess){fprintf(stderr,"CUDA %s: %s\n",#x,cudaGetErrorString(e));return 2;}}while(0)
#define BLAS(x) do{cublasStatus_t e=(x);if(e!=CUBLAS_STATUS_SUCCESS){fprintf(stderr,"cuBLAS %s: %d\n",#x,(int)e);return 2;}}while(0)
struct Model {float *w1,*b1,*w2,*b2;int out;};
static bool readfloats(FILE*f,float **d,size_t n){std::vector<float>h(n);if(fread(h.data(),sizeof(float),n,f)!=n)return false;return cudaMalloc((void**)d,n*sizeof(float))==cudaSuccess&&cudaMemcpy(*d,h.data(),n*sizeof(float),cudaMemcpyHostToDevice)==cudaSuccess;}
static bool readmodel(FILE*f,Model &m,int out){m.out=out;return readfloats(f,&m.w1,H*D)&&readfloats(f,&m.b1,H)&&readfloats(f,&m.w2,out*H)&&readfloats(f,&m.b2,out);}
static void release(Model &m){cudaFree(m.w1);cudaFree(m.b1);cudaFree(m.w2);cudaFree(m.b2);}
__global__ void biasrelu(float *x,const float *bias,int rows,int n){int i=blockIdx.x*blockDim.x+threadIdx.x;if(i<rows*n){float z=x[i]+bias[i%rows];x[i]=z>0?z:0;}}
__global__ void locator_decision(const float*x,const float*b,int*result,int n){int i=blockIdx.x*blockDim.x+threadIdx.x;if(i<n){float z=x[i]+b[0];result[i]=isfinite(z)?(z>0?1:0):-1;}}
__global__ void selector_decision(const float*x,const float*b,int*result,int n){int i=blockIdx.x,t=threadIdx.x;if(i>=n)return;__shared__ float val[128];__shared__ int idx[128],bad[128];float best=-FLT_MAX;int id=S,err=0;
 for(int j=t;j<S;j+=128){float z=x[i*S+j]+b[j];if(!isfinite(z)){err=1;continue;}if(z>best||(z==best&&j<id)){best=z;id=j;}}
 val[t]=best;idx[t]=id;bad[t]=err;__syncthreads();for(int step=64;step;step/=2){if(t<step){if(val[t+step]>val[t]||(val[t+step]==val[t]&&idx[t+step]<idx[t])){val[t]=val[t+step];idx[t]=idx[t+step];}bad[t]|=bad[t+step];}__syncthreads();}if(!t)result[i]=bad[0]?-1:idx[0];}
static cublasStatus_t inference(cublasHandle_t handle,Model m,const float*x,float*h,float*y,int n){float one=1,zero=0;cublasStatus_t s=cublasSgemm(handle,CUBLAS_OP_T,CUBLAS_OP_N,H,n,D,&one,m.w1,D,x,D,&zero,h,H);if(s!=CUBLAS_STATUS_SUCCESS)return s;biasrelu<<<(H*n+255)/256,256>>>(h,m.b1,H,n);if(cudaPeekAtLastError()!=cudaSuccess)return CUBLAS_STATUS_EXECUTION_FAILED;return cublasSgemm(handle,CUBLAS_OP_T,CUBLAS_OP_N,m.out,n,H,&one,m.w2,H,h,H,&zero,y,m.out);}
