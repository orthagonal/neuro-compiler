// N8 native weighted-distance scoring. CPU only. AVX2 runtime dispatch on GCC/Clang x86.
#include "core.h"
#if (defined(__x86_64__) || defined(__i386__) || defined(_M_X64)) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#define NL_AVX2 1
#if defined(_MSC_VER)
#include <intrin.h>
#endif
#endif
static uint64_t scalar(const int64_t* p,const int64_t* e,const int64_t* w,int64_t n) {
    uint64_t sum=0;for(int64_t i=0;i<n;i++){int64_t x=p[e[2*i]],y=p[e[2*i+1]];sum+=(uint64_t)(x>=y?x-y:y-x)*(uint64_t)w[i];}return sum;
}
#ifdef NL_AVX2
__attribute__((target("avx2"))) static uint64_t avx2(const int64_t* p,const int64_t* e,const int64_t* w,int64_t n){
    __m256i sum=_mm256_setzero_si256();int64_t i=0;
    for(;i<=n-4;i+=4){
        __m256i a=_mm256_set_epi64x(e[2*i+6],e[2*i+4],e[2*i+2],e[2*i]);
        __m256i b=_mm256_set_epi64x(e[2*i+7],e[2*i+5],e[2*i+3],e[2*i+1]);
        __m256i x=_mm256_i64gather_epi64((const long long*)p,a,8);__m256i y=_mm256_i64gather_epi64((const long long*)p,b,8);
        __m256i d=_mm256_sub_epi64(x,y);__m256i sign=_mm256_cmpgt_epi64(_mm256_setzero_si256(),d);d=_mm256_sub_epi64(_mm256_xor_si256(d,sign),sign);
        __m256i z=_mm256_loadu_si256((const __m256i*)(w+i));
        // Exact low 64 bits of 64x64 multiplication using 32-bit partial products.
        __m256i lo=_mm256_mul_epu32(d,z);__m256i cross=_mm256_add_epi64(_mm256_mul_epu32(_mm256_srli_epi64(d,32),z),_mm256_mul_epu32(d,_mm256_srli_epi64(z,32)));
        sum=_mm256_add_epi64(sum,_mm256_add_epi64(lo,_mm256_slli_epi64(cross,32)));
    }
    uint64_t v[4];_mm256_storeu_si256((__m256i*)v,sum);return v[0]+v[1]+v[2]+v[3]+scalar(p,e+2*i,w+i,n-i);
}
#endif
#if defined(NL_AVX2) && defined(_MSC_VER)
__attribute__((target("xsave"))) static uint64_t nl_xcr0(void){return _xgetbv(0);}
#endif
int nl_has_avx2(void){
#ifdef NL_AVX2
#if defined(_MSC_VER)
    int r[4];__cpuidex(r,0,0);if(r[0]<7)return 0;
    __cpuidex(r,1,0);if((r[2]&((1<<27)|(1<<28)))!=((1<<27)|(1<<28)))return 0;
    if((nl_xcr0()&6)!=6)return 0;
    __cpuidex(r,7,0);return (r[1]&(1<<5))!=0;
#elif defined(NL_FREESTANDING_SIMD)
    unsigned a,b,c,d;
    __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0),"c"(0));if(a<7)return 0;
    __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(1),"c"(0));if((c&((1u<<27)|(1u<<28)))!=((1u<<27)|(1u<<28)))return 0;
    __asm__ volatile("xgetbv":"=a"(a),"=d"(d):"c"(0));if((a&6)!=6)return 0;
    __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(7),"c"(0));return (b&(1u<<5))!=0;
#else
    return __builtin_cpu_supports("avx2")?1:0;
#endif
#else
    return 0;
#endif
}
int nl_score(const int64_t* p,const int64_t* e,const int64_t* w,int64_t* out,int64_t batch,int64_t nodes,int64_t edges){
    if(nl_score_validate(p,e,w,out,batch,nodes,edges))return -1;
    if(!edges){for(int64_t j=0;j<batch;j++)out[j]=0;return 0;}
    for(int64_t j=0;j<batch;j++){
        uint64_t v;
#ifdef NL_AVX2
        if(nl_has_avx2())v=avx2(p+j*nodes,e,w,edges);else
#endif
        v=edges?scalar(p+j*nodes,e,w,edges):0;
        out[j]=v<=INT64_MAX?(int64_t)v:-1-(int64_t)(UINT64_MAX-v);
    }return 0;
}
