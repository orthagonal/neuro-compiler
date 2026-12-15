#ifndef NCC_E17AL_SHA256_H
#define NCC_E17AL_SHA256_H
#include <stdint.h>
#include <stddef.h>
typedef struct {uint32_t state[8];uint64_t bytes;unsigned char buf[64];size_t used;} AkSHA256;
void ak_sha256_init(AkSHA256*);
void ak_sha256_update(AkSHA256*,const void*,size_t);
void ak_sha256_final(AkSHA256*,unsigned char out[32]);
int ak_sha256_file(const char*,char hex[65]);
#endif
