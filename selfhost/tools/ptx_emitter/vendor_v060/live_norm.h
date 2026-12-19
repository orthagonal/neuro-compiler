#ifndef NCC_LIVE_NORM_H
#define NCC_LIVE_NORM_H
/* New opt-in FP32 contract for beam log-softmax. Defined operation order,
 * no FMA, no libm dependency. Inputs are finite logits; exp domain x<=0,
 * log domain 1<=x<=186. Values below -80 contribute zero to the sum. */
#ifndef LIVE_MATH
#define LIVE_MATH
#endif
LIVE_MATH static float live_from_bits(uint32_t u){
#ifdef __CUDA_ARCH__
    return __uint_as_float(u);
#else
    float x;memcpy(&x,&u,4);return x;
#endif
}
LIVE_MATH static uint32_t live_bits(float x){
#ifdef __CUDA_ARCH__
    return __float_as_uint(x);
#else
    uint32_t u;memcpy(&u,&x,4);return u;
#endif
}
LIVE_MATH static float live_exp_neg(float x){
    if(x < -80.f)return 0.f;
    int k=(int)(x*1.4426950408889634f-0.5f);
    float r=(x-(float)k*0.693145751953125f)-(float)k*0.000001428606765330187f;
    float p=1.f/5040.f;p=1.f/720.f+r*p;p=1.f/120.f+r*p;p=1.f/24.f+r*p;p=1.f/6.f+r*p;p=0.5f+r*p;p=1.f+r*p;p=1.f+r*p;
    return p*live_from_bits((uint32_t)(k+127)<<23);
}
LIVE_MATH static float live_log_sum(float x){
    uint32_t u=live_bits(x);int k=(int)((u>>23)&255)-127;
    float m=live_from_bits((u&0x7fffffU)|0x3f800000U),t=(m-1.f)/(m+1.f),q=t*t;
    float p=1.f/15.f;p=1.f/13.f+q*p;p=1.f/11.f+q*p;p=1.f/9.f+q*p;p=1.f/7.f+q*p;p=1.f/5.f+q*p;p=1.f/3.f+q*p;p=1.f+q*p;
    return (float)k*0.6931471805599453f+2.f*t*p;
}
LIVE_MATH static int live_norm_row(float *z,int n){
    float mx=z[0];for(int i=0;i<n;i++){if(!(z[i]<=3.402823466e38f&&z[i]>=-3.402823466e38f))return 1;if(z[i]>mx)mx=z[i];}
    float sum=0.f;for(int i=0;i<n;i++)sum+=live_exp_neg(z[i]-mx);
    float l=live_log_sum(sum);for(int i=0;i<n;i++)z[i]=(z[i]-mx)-l;return 0;
}
#endif
