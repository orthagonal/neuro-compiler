#ifndef NCC_E17AS_BITS_H
#define NCC_E17AS_BITS_H
#include "legacy/e17_history/native_e2/device.h"
static I ncc_dev_e17as_pop(I x){unsigned long long u=(unsigned long long)x;u-=((u>>1)&0x5555555555555555ull);u=(u&0x3333333333333333ull)+((u>>2)&0x3333333333333333ull);u=(u+(u>>4))&0x0f0f0f0f0f0f0f0full;u+=u>>8;u+=u>>16;u+=u>>32;return (I)(u&127ull);}
static I ncc_dev_e17as_select(I bits,I rank){I which=0;for(int step=32;step;step>>=1){I lowmask=((I)1<<step)-1,low=ncc_dev_e17as_pop(bits&lowmask);if(rank>=low){which+=step;rank-=low;bits>>=step;}else bits&=lowmask;}return which;}
#endif
