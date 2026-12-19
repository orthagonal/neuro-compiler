#ifndef NCC_CUDA_DRIVER_H
#define NCC_CUDA_DRIVER_H
/* Linux/WSL x86-64 LP64, synchronous single-threaded compiler runtime. */
int ncc_cuda_probe(void);
int ncc_cuda_linear(const float*,const float*,const float*,float*,int,int,int);
int ncc_cuda_add(float*,const float*,int);
int ncc_cuda_relu(float*,int);
int ncc_cuda_conv(const float*,float*,const float*,const float*,int,int);
int ncc_cuda_alias(const long*,long*,long);
int ncc_cuda_ff(const float*,const float*,const float*,const float*,const float*,float*,int,int);
void ncc_cuda_shutdown(void);
int ncc_cuda_attention(const float*,const long*,float*,int,int);
int ncc_cuda_transition_pair(const float*,const float*,const float*,const float*,const float*,float*,int,int,int,int);
int ncc_cuda_lut_pair(const float*,const float*,const float*,const float*,const float*,const float*,float*,int,int,int,int);
int ncc_cuda_conv_batch(const float*,float*,const float*,const float*,int,int,int);
int ncc_cuda_attention_batch(const float*,const long*,float*,int,int,int);
#endif
