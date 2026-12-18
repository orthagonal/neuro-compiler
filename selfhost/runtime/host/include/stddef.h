#ifndef NCC_RUNTIME_STDDEF_H
#define NCC_RUNTIME_STDDEF_H
#if defined(_WIN32)
typedef unsigned long long size_t;
typedef long long ptrdiff_t;
#else
typedef unsigned long size_t;
typedef long ptrdiff_t;
#endif
#define NULL 0
#endif
