#ifndef NCC_ACCEL_H
#define NCC_ACCEL_H
/* Optional hosted runtime, same row-major contracts as tensor.h. Explicit
 * selection by NCC_BACKEND=scalar|avx2|cuda; unavailable selections fail closed.
 * CUDA Driver API uses synchronous host-buffer calls and reusable scratch. */
int ncc_accel_backend(void);
void ncc_accel_linear(const float*,const float*,const float*,float*,int,int,int);
void ncc_accel_add(float*,const float*,int);
void ncc_accel_relu(float*,int);
void ncc_accel_conv(const float*,float*,const float*,const float*,int,int);
void ncc_accel_alias(const long*,long*,long);
int ncc_accel_ff(const float*,const float*,const float*,const float*,const float*,float*,int,int);
int ncc_accel_attention(const float*,const long*,float*,int,int);
int ncc_accel_transition_pair(const float*,const float*,const float*,const float*,const float*,float*,int,int,int,int);
int ncc_accel_lut_pair(const float*,const float*,const float*,const float*,const float*,const float*,float*,int,int,int,int);
int ncc_accel_conv_batch(const float*,float*,const float*,const float*,int,int,int);
int ncc_accel_attention_batch(const float*,const long*,float*,int,int,int);
#endif
