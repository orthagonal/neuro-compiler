#ifndef NCC_TENSOR_H
#define NCC_TENSOR_H
void ncc_linear(const float *,const float *,const float *,float *,int,int,int);
void ncc_add(float *,const float *,int);
void ncc_relu(float *,int);
#endif
