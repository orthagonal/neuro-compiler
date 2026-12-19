#include "accel.h"
#ifdef NCC_STAGE0_HOST
#include "driver_host.h"
#else
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#endif
#include "cuda_driver.h"
void ncc_avx2_linear(const float*,const float*,const float*,float*,int,int,int);
void ncc_avx2_add(float*,const float*,int);
void ncc_avx2_relu(float*,int);
void ncc_avx2_conv(const float*,float*,const float*,const float*,int,int);
void ncc_avx2_alias(const long*,long*,long);
static void fatal(const char *why){fprintf(stderr,"NCC accelerator: %s\n",why);exit(70);}
int ncc_accel_backend(void){
    static int mode=-1; if(mode>=0)return mode;
    const char *s=getenv("NCC_BACKEND");if(!s||!strcmp(s,"scalar"))return mode=0;
    if(!strcmp(s,"avx2")){
#ifdef NCC_NO_AVX2
        fatal("AVX2 not included in this build");
#else
        if(!__builtin_cpu_supports("avx2"))fatal("AVX2 unavailable");return mode=1;
#endif
    }
    if(strcmp(s,"cuda"))fatal("unknown NCC_BACKEND");
    if(ncc_cuda_probe())fatal("CUDA driver or frozen module unavailable");return mode=2;
}
void ncc_accel_linear(const float*x,const float*w,const float*b,float*y,int r,int ni,int no){int m=ncc_accel_backend();if(m==1){
#ifndef NCC_NO_AVX2
ncc_avx2_linear(x,w,b,y,r,ni,no);
#else
fatal("AVX2 not included");
#endif
}else if(m==2){if(ncc_cuda_linear(x,w,b,y,r,ni,no))fatal("CUDA linear failed");}else fatal("internal linear dispatch");}
void ncc_accel_add(float*x,const float*y,int n){int m=ncc_accel_backend();if(m==1){
#ifndef NCC_NO_AVX2
ncc_avx2_add(x,y,n);
#else
fatal("AVX2 not included");
#endif
}else if(m==2){if(ncc_cuda_add(x,y,n))fatal("CUDA add failed");}else fatal("internal add dispatch");}
void ncc_accel_relu(float*x,int n){int m=ncc_accel_backend();if(m==1){
#ifndef NCC_NO_AVX2
ncc_avx2_relu(x,n);
#else
fatal("AVX2 not included");
#endif
}else if(m==2){if(ncc_cuda_relu(x,n))fatal("CUDA relu failed");}else fatal("internal relu dispatch");}
void ncc_accel_alias(const long*x,long*y,long n){int m=ncc_accel_backend();if(m==1){
#ifndef NCC_NO_AVX2
ncc_avx2_alias(x,y,n);
#else
fatal("AVX2 not included");
#endif
}else if(m==2){if(ncc_cuda_alias(x,y,n))fatal("CUDA alias failed");}else fatal("internal alias dispatch");}

void ncc_accel_conv(const float*h,float*z,const float*w,const float*b,int n,int d){int m=ncc_accel_backend();if(m==1){
#ifndef NCC_NO_AVX2
ncc_avx2_conv(h,z,w,b,n,d);
#else
fatal("AVX2 not included");
#endif
}else if(m==2){if(ncc_cuda_conv(h,z,w,b,n,d))fatal("CUDA conv failed");}else fatal("internal conv dispatch");}

int ncc_accel_ff(const float*x,const float*w1,const float*b1,const float*w2,const float*b2,float*y,int r,int d){
    if(ncc_accel_backend()!=2||getenv("NCC_DISABLE_RESIDENT_FF"))return 0;
    if(ncc_cuda_ff(x,w1,b1,w2,b2,y,r,d))fatal("CUDA resident feed-forward failed");
    return 1;
}

int ncc_accel_attention(const float*qkv,const long*mask,float*out,int n,int d){
    if(ncc_accel_backend()!=2||!getenv("NCC_GPU_ATTENTION"))return 0;
    if(ncc_cuda_attention(qkv,mask,out,n,d))fatal("CUDA attention failed");
    return 1;
}

int ncc_accel_transition_pair(const float*x,const float*w1,const float*b1,const float*w2,const float*b2,float*y,int r,int ni,int nh,int no){
    if(ncc_accel_backend()!=2||!getenv("NCC_GPU_GELU"))return 0;
    if(ncc_cuda_transition_pair(x,w1,b1,w2,b2,y,r,ni,nh,no))fatal("CUDA GELU transition failed");
    return 1;
}

int ncc_accel_lut_pair(const float*x,const float*w1,const float*b1,const float*w2,const float*b2,const float*table,float*y,int r,int ni,int nh,int no){
    if(ncc_accel_backend()!=2||!getenv("NCC_LUT_GELU_TABLE")||getenv("NCC_LUT_GELU_HOST"))return 0;
    if(ncc_cuda_lut_pair(x,w1,b1,w2,b2,table,y,r,ni,nh,no))fatal("CUDA deterministic GELU transition failed");
    return 1;
}

int ncc_accel_conv_batch(const float*h,float*z,const float*w,const float*b,int n,int d,int batch){
    if(ncc_accel_backend()!=2||!getenv("NCC_BATCH_ENCODE"))return 0;
    if(ncc_cuda_conv_batch(h,z,w,b,n,d,batch))fatal("CUDA grouped convolution failed");return 1;
}
int ncc_accel_attention_batch(const float*qkv,const long*mask,float*out,int n,int d,int batch){
    if(ncc_accel_backend()!=2||!getenv("NCC_BATCH_ENCODE")||!getenv("NCC_GPU_ATTENTION"))return 0;
    if(ncc_cuda_attention_batch(qkv,mask,out,n,d,batch))fatal("CUDA grouped attention failed");return 1;
}
