#ifndef NCC_RUNTIME_STDINT_H
#define NCC_RUNTIME_STDINT_H
typedef signed char int8_t; typedef unsigned char uint8_t;
typedef short int16_t; typedef unsigned short uint16_t;
typedef int int32_t; typedef unsigned int uint32_t;
typedef long long int64_t; typedef unsigned long long uint64_t;
#if defined(_WIN32)
typedef long long intptr_t; typedef unsigned long long uintptr_t;
#else
typedef long intptr_t; typedef unsigned long uintptr_t;
#endif
#define INT32_MAX 2147483647
#define UINT32_MAX 4294967295U
#define INT64_MAX 9223372036854775807LL
#define UINT64_MAX 18446744073709551615ULL
#define INT32_MIN (-INT32_MAX-1)
#define INT64_MIN (-INT64_MAX-1LL)
#endif
