#ifdef NCC_ACCEL
#include "accel.h"
#endif
/* CPU row-major FP32 kernels; no Python or PyTorch dependency. */
void ncc_linear(const float *x, const float *w, const float *b, float *y, int rows, int ni, int no) {
#ifdef NCC_ACCEL
    if(ncc_accel_backend()){ncc_accel_linear(x,w,b,y,rows,ni,no);return;}
#endif
    for (int r=0;r<rows;r++) {
        for (int j=0;j<no;j++) {
            float v=b[j];
            for (int k=0;k<ni;k++) v+=x[r*ni+k]*w[j*ni+k];
            y[r*no+j]=v;
        }
    }
}
void ncc_add(float *x, const float *y, int n) {
#ifdef NCC_ACCEL
    if(ncc_accel_backend()){ncc_accel_add(x,y,n);return;}
#endif
    for (int i=0;i<n;i++) x[i]+=y[i];
}
void ncc_relu(float *x, int n) {
#ifdef NCC_ACCEL
    if(ncc_accel_backend()){ncc_accel_relu(x,n);return;}
#endif
    for (int i=0;i<n;i++) if (x[i]<0.0f) x[i]=0.0f;
}
