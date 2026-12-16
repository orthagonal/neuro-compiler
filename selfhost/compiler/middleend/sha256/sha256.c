/* C17 SHA-256 integrity verification for frozen input assets and PTX files.
 * File hashing is host I/O, not a compilation stage. */
#include "sha256.h"
#include <stdio.h>
#include <string.h>
static const uint32_t K[64]={
0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u};
static uint32_t rotr(uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));}
static void transform(AkSHA256*s,const unsigned char*p){uint32_t w[64];for(unsigned i=0;i<16;i++)w[i]=((uint32_t)p[4*i]<<24)|((uint32_t)p[4*i+1]<<16)|((uint32_t)p[4*i+2]<<8)|p[4*i+3];for(unsigned i=16;i<64;i++){uint32_t a=w[i-15],b=w[i-2];w[i]=w[i-16]+(rotr(a,7)^rotr(a,18)^(a>>3))+w[i-7]+(rotr(b,17)^rotr(b,19)^(b>>10));}uint32_t a=s->state[0],b=s->state[1],c=s->state[2],d=s->state[3],e=s->state[4],f=s->state[5],g=s->state[6],h=s->state[7];for(unsigned i=0;i<64;i++){uint32_t t1=h+(rotr(e,6)^rotr(e,11)^rotr(e,25))+((e&f)^(~e&g))+K[i]+w[i],t2=(rotr(a,2)^rotr(a,13)^rotr(a,22))+((a&b)^(a&c)^(b&c));h=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;}s->state[0]+=a;s->state[1]+=b;s->state[2]+=c;s->state[3]+=d;s->state[4]+=e;s->state[5]+=f;s->state[6]+=g;s->state[7]+=h;}
void ak_sha256_init(AkSHA256*s){static const uint32_t initial[8]={0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};memcpy(s->state,initial,sizeof initial);s->bytes=0;s->used=0;}
void ak_sha256_update(AkSHA256*s,const void*data,size_t n){const unsigned char*p=data;s->bytes+=(uint64_t)n;while(n){size_t take=64-s->used;if(take>n)take=n;memcpy(s->buf+s->used,p,take);s->used+=take;p+=take;n-=take;if(s->used==64){transform(s,s->buf);s->used=0;}}}
void ak_sha256_final(AkSHA256*s,unsigned char out[32]){uint64_t bits=s->bytes*8;s->buf[s->used++]=0x80;if(s->used>56){memset(s->buf+s->used,0,64-s->used);transform(s,s->buf);s->used=0;}memset(s->buf+s->used,0,56-s->used);for(unsigned i=0;i<8;i++)s->buf[63-i]=(unsigned char)(bits>>(8*i));transform(s,s->buf);for(unsigned i=0;i<8;i++)for(unsigned j=0;j<4;j++)out[4*i+j]=(unsigned char)(s->state[i]>>(24-8*j));}
int ak_sha256_file(const char*path,char hex[65]){static const char digit[]="0123456789abcdef";FILE*f=fopen(path,"rb");if(!f)return 1;AkSHA256 s;ak_sha256_init(&s);unsigned char b[65536],out[32];size_t n;while((n=fread(b,1,sizeof b,f)))ak_sha256_update(&s,b,n);int bad=ferror(f);if(fclose(f))bad=1;if(bad)return 1;ak_sha256_final(&s,out);for(unsigned i=0;i<32;i++){hex[2*i]=digit[out[i]>>4];hex[2*i+1]=digit[out[i]&15];}hex[64]=0;return 0;}
