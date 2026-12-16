# 1 "/mnt/data/v2input/xxhash64.c"
# 1 "<built-in>" 1
# 1 "<built-in>" 3
# 399 "<built-in>" 3
# 1 "<command line>" 1
# 1 "<built-in>" 2
# 1 "/mnt/data/v2input/xxhash64.c" 2








# 1 "/mnt/data/v2input/xxhash.h" 1
# 562 "/mnt/data/v2input/xxhash.h"
               __attribute__((__const__)) unsigned XXH_versionNumber (void);





# 1 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 1 3
# 89 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 3
# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_header_macro.h" 1 3
# 90 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3



# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_ptrdiff_t.h" 1 3
# 18 "/usr/local/swift/usr/lib/clang/17/include/__stddef_ptrdiff_t.h" 3
typedef long int ptrdiff_t;
# 94 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3




# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_size_t.h" 1 3
# 18 "/usr/local/swift/usr/lib/clang/17/include/__stddef_size_t.h" 3
typedef long unsigned int size_t;
# 99 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3
# 108 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 3
# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_wchar_t.h" 1 3
# 24 "/usr/local/swift/usr/lib/clang/17/include/__stddef_wchar_t.h" 3
typedef int wchar_t;
# 109 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3




# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_null.h" 1 3
# 114 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3
# 128 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 3
# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_max_align_t.h" 1 3
# 19 "/usr/local/swift/usr/lib/clang/17/include/__stddef_max_align_t.h" 3
typedef struct {
  long long __clang_max_align_nonce1
      __attribute__((__aligned__(__alignof__(long long))));
  long double __clang_max_align_nonce2
      __attribute__((__aligned__(__alignof__(long double))));
} max_align_t;
# 129 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3




# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_offsetof.h" 1 3
# 134 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3
# 569 "/mnt/data/v2input/xxhash.h" 2



typedef enum {
    XXH_OK = 0,
    XXH_ERROR
} XXH_errorcode;
# 595 "/mnt/data/v2input/xxhash.h"
# 1 "/usr/local/swift/usr/lib/clang/17/include/stdint.h" 1 3
# 56 "/usr/local/swift/usr/lib/clang/17/include/stdint.h" 3
# 1 "/usr/include/stdint.h" 1 3 4
# 26 "/usr/include/stdint.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/libc-header-start.h" 1 3 4
# 33 "/usr/include/x86_64-linux-gnu/bits/libc-header-start.h" 3 4
# 1 "/usr/include/features.h" 1 3 4
# 415 "/usr/include/features.h" 3 4
# 1 "/usr/include/features-time64.h" 1 3 4
# 20 "/usr/include/features-time64.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/wordsize.h" 1 3 4
# 21 "/usr/include/features-time64.h" 2 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/timesize.h" 1 3 4
# 19 "/usr/include/x86_64-linux-gnu/bits/timesize.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/wordsize.h" 1 3 4
# 20 "/usr/include/x86_64-linux-gnu/bits/timesize.h" 2 3 4
# 22 "/usr/include/features-time64.h" 2 3 4
# 416 "/usr/include/features.h" 2 3 4
# 501 "/usr/include/features.h" 3 4
# 1 "/usr/include/stdc-predef.h" 1 3 4
# 502 "/usr/include/features.h" 2 3 4
# 523 "/usr/include/features.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/sys/cdefs.h" 1 3 4
# 730 "/usr/include/x86_64-linux-gnu/sys/cdefs.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/wordsize.h" 1 3 4
# 731 "/usr/include/x86_64-linux-gnu/sys/cdefs.h" 2 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/long-double.h" 1 3 4
# 732 "/usr/include/x86_64-linux-gnu/sys/cdefs.h" 2 3 4
# 524 "/usr/include/features.h" 2 3 4
# 547 "/usr/include/features.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/gnu/stubs.h" 1 3 4
# 10 "/usr/include/x86_64-linux-gnu/gnu/stubs.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/gnu/stubs-64.h" 1 3 4
# 11 "/usr/include/x86_64-linux-gnu/gnu/stubs.h" 2 3 4
# 548 "/usr/include/features.h" 2 3 4
# 34 "/usr/include/x86_64-linux-gnu/bits/libc-header-start.h" 2 3 4
# 27 "/usr/include/stdint.h" 2 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/types.h" 1 3 4
# 27 "/usr/include/x86_64-linux-gnu/bits/types.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/wordsize.h" 1 3 4
# 28 "/usr/include/x86_64-linux-gnu/bits/types.h" 2 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/timesize.h" 1 3 4
# 19 "/usr/include/x86_64-linux-gnu/bits/timesize.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/wordsize.h" 1 3 4
# 20 "/usr/include/x86_64-linux-gnu/bits/timesize.h" 2 3 4
# 29 "/usr/include/x86_64-linux-gnu/bits/types.h" 2 3 4


typedef unsigned char __u_char;
typedef unsigned short int __u_short;
typedef unsigned int __u_int;
typedef unsigned long int __u_long;


typedef signed char __int8_t;
typedef unsigned char __uint8_t;
typedef signed short int __int16_t;
typedef unsigned short int __uint16_t;
typedef signed int __int32_t;
typedef unsigned int __uint32_t;

typedef signed long int __int64_t;
typedef unsigned long int __uint64_t;






typedef __int8_t __int_least8_t;
typedef __uint8_t __uint_least8_t;
typedef __int16_t __int_least16_t;
typedef __uint16_t __uint_least16_t;
typedef __int32_t __int_least32_t;
typedef __uint32_t __uint_least32_t;
typedef __int64_t __int_least64_t;
typedef __uint64_t __uint_least64_t;



typedef long int __quad_t;
typedef unsigned long int __u_quad_t;







typedef long int __intmax_t;
typedef unsigned long int __uintmax_t;
# 141 "/usr/include/x86_64-linux-gnu/bits/types.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/typesizes.h" 1 3 4
# 142 "/usr/include/x86_64-linux-gnu/bits/types.h" 2 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/time64.h" 1 3 4
# 143 "/usr/include/x86_64-linux-gnu/bits/types.h" 2 3 4


typedef unsigned long int __dev_t;
typedef unsigned int __uid_t;
typedef unsigned int __gid_t;
typedef unsigned long int __ino_t;
typedef unsigned long int __ino64_t;
typedef unsigned int __mode_t;
typedef unsigned long int __nlink_t;
typedef long int __off_t;
typedef long int __off64_t;
typedef int __pid_t;
typedef struct { int __val[2]; } __fsid_t;
typedef long int __clock_t;
typedef unsigned long int __rlim_t;
typedef unsigned long int __rlim64_t;
typedef unsigned int __id_t;
typedef long int __time_t;
typedef unsigned int __useconds_t;
typedef long int __suseconds_t;
typedef long int __suseconds64_t;

typedef int __daddr_t;
typedef int __key_t;


typedef int __clockid_t;


typedef void * __timer_t;


typedef long int __blksize_t;




typedef long int __blkcnt_t;
typedef long int __blkcnt64_t;


typedef unsigned long int __fsblkcnt_t;
typedef unsigned long int __fsblkcnt64_t;


typedef unsigned long int __fsfilcnt_t;
typedef unsigned long int __fsfilcnt64_t;


typedef long int __fsword_t;

typedef long int __ssize_t;


typedef long int __syscall_slong_t;

typedef unsigned long int __syscall_ulong_t;



typedef __off64_t __loff_t;
typedef char *__caddr_t;


typedef long int __intptr_t;


typedef unsigned int __socklen_t;




typedef int __sig_atomic_t;
# 28 "/usr/include/stdint.h" 2 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/wchar.h" 1 3 4
# 29 "/usr/include/stdint.h" 2 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/wordsize.h" 1 3 4
# 30 "/usr/include/stdint.h" 2 3 4




# 1 "/usr/include/x86_64-linux-gnu/bits/stdint-intn.h" 1 3 4
# 24 "/usr/include/x86_64-linux-gnu/bits/stdint-intn.h" 3 4
typedef __int8_t int8_t;
typedef __int16_t int16_t;
typedef __int32_t int32_t;
typedef __int64_t int64_t;
# 35 "/usr/include/stdint.h" 2 3 4


# 1 "/usr/include/x86_64-linux-gnu/bits/stdint-uintn.h" 1 3 4
# 24 "/usr/include/x86_64-linux-gnu/bits/stdint-uintn.h" 3 4
typedef __uint8_t uint8_t;
typedef __uint16_t uint16_t;
typedef __uint32_t uint32_t;
typedef __uint64_t uint64_t;
# 38 "/usr/include/stdint.h" 2 3 4



# 1 "/usr/include/x86_64-linux-gnu/bits/stdint-least.h" 1 3 4
# 25 "/usr/include/x86_64-linux-gnu/bits/stdint-least.h" 3 4
typedef __int_least8_t int_least8_t;
typedef __int_least16_t int_least16_t;
typedef __int_least32_t int_least32_t;
typedef __int_least64_t int_least64_t;


typedef __uint_least8_t uint_least8_t;
typedef __uint_least16_t uint_least16_t;
typedef __uint_least32_t uint_least32_t;
typedef __uint_least64_t uint_least64_t;
# 42 "/usr/include/stdint.h" 2 3 4





typedef signed char int_fast8_t;

typedef long int int_fast16_t;
typedef long int int_fast32_t;
typedef long int int_fast64_t;
# 60 "/usr/include/stdint.h" 3 4
typedef unsigned char uint_fast8_t;

typedef unsigned long int uint_fast16_t;
typedef unsigned long int uint_fast32_t;
typedef unsigned long int uint_fast64_t;
# 76 "/usr/include/stdint.h" 3 4
typedef long int intptr_t;


typedef unsigned long int uintptr_t;
# 90 "/usr/include/stdint.h" 3 4
typedef __intmax_t intmax_t;
typedef __uintmax_t uintmax_t;
# 57 "/usr/local/swift/usr/lib/clang/17/include/stdint.h" 2 3
# 596 "/mnt/data/v2input/xxhash.h" 2

    typedef uint32_t XXH32_hash_t;
# 643 "/mnt/data/v2input/xxhash.h"
               __attribute__((__pure__)) XXH32_hash_t XXH32 (const void* input, size_t length, XXH32_hash_t seed);
# 653 "/mnt/data/v2input/xxhash.h"
typedef struct XXH32_state_s XXH32_state_t;
# 665 "/mnt/data/v2input/xxhash.h"
               __attribute__((__malloc__)) XXH32_state_t* XXH32_createState(void);
# 678 "/mnt/data/v2input/xxhash.h"
               XXH_errorcode XXH32_freeState(XXH32_state_t* statePtr);
# 687 "/mnt/data/v2input/xxhash.h"
               void XXH32_copyState(XXH32_state_t* dst_state, const XXH32_state_t* src_state);
# 705 "/mnt/data/v2input/xxhash.h"
               XXH_errorcode XXH32_reset (XXH32_state_t* statePtr, XXH32_hash_t seed);
# 728 "/mnt/data/v2input/xxhash.h"
               XXH_errorcode XXH32_update (XXH32_state_t* statePtr, const void* input, size_t length);
# 746 "/mnt/data/v2input/xxhash.h"
               __attribute__((__pure__)) XXH32_hash_t XXH32_digest (const XXH32_state_t* statePtr);







typedef struct {
    unsigned char digest[4];
} XXH32_canonical_t;
# 769 "/mnt/data/v2input/xxhash.h"
               void XXH32_canonicalFromHash(XXH32_canonical_t* dst, XXH32_hash_t hash);
# 783 "/mnt/data/v2input/xxhash.h"
               __attribute__((__pure__)) XXH32_hash_t XXH32_hashFromCanonical(const XXH32_canonical_t* src);
# 875 "/mnt/data/v2input/xxhash.h"
   typedef uint64_t XXH64_hash_t;
# 917 "/mnt/data/v2input/xxhash.h"
               __attribute__((__pure__)) XXH64_hash_t XXH64(__attribute__((__noescape__)) const void* input, size_t length, XXH64_hash_t seed);
# 927 "/mnt/data/v2input/xxhash.h"
typedef struct XXH64_state_s XXH64_state_t;
# 939 "/mnt/data/v2input/xxhash.h"
               __attribute__((__malloc__)) XXH64_state_t* XXH64_createState(void);
# 952 "/mnt/data/v2input/xxhash.h"
               XXH_errorcode XXH64_freeState(XXH64_state_t* statePtr);
# 962 "/mnt/data/v2input/xxhash.h"
               void XXH64_copyState(__attribute__((__noescape__)) XXH64_state_t* dst_state, const XXH64_state_t* src_state);
# 980 "/mnt/data/v2input/xxhash.h"
               XXH_errorcode XXH64_reset (__attribute__((__noescape__)) XXH64_state_t* statePtr, XXH64_hash_t seed);
# 1003 "/mnt/data/v2input/xxhash.h"
               XXH_errorcode XXH64_update (__attribute__((__noescape__)) XXH64_state_t* statePtr, __attribute__((__noescape__)) const void* input, size_t length);
# 1021 "/mnt/data/v2input/xxhash.h"
               __attribute__((__pure__)) XXH64_hash_t XXH64_digest (__attribute__((__noescape__)) const XXH64_state_t* statePtr);






typedef struct { unsigned char digest[sizeof(XXH64_hash_t)]; } XXH64_canonical_t;
# 1041 "/mnt/data/v2input/xxhash.h"
               void XXH64_canonicalFromHash(__attribute__((__noescape__)) XXH64_canonical_t* dst, XXH64_hash_t hash);
# 1055 "/mnt/data/v2input/xxhash.h"
               __attribute__((__pure__)) XXH64_hash_t XXH64_hashFromCanonical(__attribute__((__noescape__)) const XXH64_canonical_t* src);
# 1672 "/mnt/data/v2input/xxhash.h"
struct XXH32_state_s {
   XXH32_hash_t total_len_32;
   XXH32_hash_t large_len;
   XXH32_hash_t acc[4];
   unsigned char buffer[16];
   XXH32_hash_t bufferedSize;
   XXH32_hash_t reserved;
};
# 1696 "/mnt/data/v2input/xxhash.h"
struct XXH64_state_s {
   XXH64_hash_t total_len;
   XXH64_hash_t acc[4];
   unsigned char buffer[32];
   XXH32_hash_t bufferedSize;
   XXH32_hash_t reserved32;
   XXH64_hash_t reserved64;
};
# 2378 "/mnt/data/v2input/xxhash.h"
# 1 "/usr/include/stdlib.h" 1 3 4
# 26 "/usr/include/stdlib.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/libc-header-start.h" 1 3 4
# 27 "/usr/include/stdlib.h" 2 3 4





# 1 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 1 3 4
# 98 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 3 4
# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_size_t.h" 1 3 4
# 99 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3 4
# 108 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 3 4
# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_wchar_t.h" 1 3 4
# 109 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3 4




# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_null.h" 1 3 4
# 114 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3 4
# 33 "/usr/include/stdlib.h" 2 3 4
# 56 "/usr/include/stdlib.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/floatn.h" 1 3 4
# 83 "/usr/include/x86_64-linux-gnu/bits/floatn.h" 3 4
typedef _Complex float __cfloat128 __attribute__ ((__mode__ (__TC__)));
# 97 "/usr/include/x86_64-linux-gnu/bits/floatn.h" 3 4
typedef __float128 _Float128;
# 131 "/usr/include/x86_64-linux-gnu/bits/floatn.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/floatn-common.h" 1 3 4
# 24 "/usr/include/x86_64-linux-gnu/bits/floatn-common.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/long-double.h" 1 3 4
# 25 "/usr/include/x86_64-linux-gnu/bits/floatn-common.h" 2 3 4
# 214 "/usr/include/x86_64-linux-gnu/bits/floatn-common.h" 3 4
typedef float _Float32;
# 251 "/usr/include/x86_64-linux-gnu/bits/floatn-common.h" 3 4
typedef double _Float64;
# 268 "/usr/include/x86_64-linux-gnu/bits/floatn-common.h" 3 4
typedef double _Float32x;
# 285 "/usr/include/x86_64-linux-gnu/bits/floatn-common.h" 3 4
typedef long double _Float64x;
# 132 "/usr/include/x86_64-linux-gnu/bits/floatn.h" 2 3 4
# 57 "/usr/include/stdlib.h" 2 3 4


typedef struct
  {
    int quot;
    int rem;
  } div_t;



typedef struct
  {
    long int quot;
    long int rem;
  } ldiv_t;





__extension__ typedef struct
  {
    long long int quot;
    long long int rem;
  } lldiv_t;
# 98 "/usr/include/stdlib.h" 3 4
extern size_t __ctype_get_mb_cur_max (void) __attribute__ ((__nothrow__ )) ;



extern double atof (const char *__nptr)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1))) ;

extern int atoi (const char *__nptr)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1))) ;

extern long int atol (const char *__nptr)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1))) ;



__extension__ extern long long int atoll (const char *__nptr)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1))) ;



extern double strtod (const char *__restrict __nptr,
        char **__restrict __endptr)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1)));



extern float strtof (const char *__restrict __nptr,
       char **__restrict __endptr) __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1)));

extern long double strtold (const char *__restrict __nptr,
       char **__restrict __endptr)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1)));
# 177 "/usr/include/stdlib.h" 3 4
extern long int strtol (const char *__restrict __nptr,
   char **__restrict __endptr, int __base)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1)));

extern unsigned long int strtoul (const char *__restrict __nptr,
      char **__restrict __endptr, int __base)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1)));
# 200 "/usr/include/stdlib.h" 3 4
__extension__
extern long long int strtoll (const char *__restrict __nptr,
         char **__restrict __endptr, int __base)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1)));

__extension__
extern unsigned long long int strtoull (const char *__restrict __nptr,
     char **__restrict __endptr, int __base)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1)));
# 480 "/usr/include/stdlib.h" 3 4
extern __inline __attribute__ ((__gnu_inline__)) int
__attribute__ ((__nothrow__ )) atoi (const char *__nptr)
{
  return (int) strtol (__nptr, (char **) ((void*)0), 10);
}
extern __inline __attribute__ ((__gnu_inline__)) long int
__attribute__ ((__nothrow__ )) atol (const char *__nptr)
{
  return strtol (__nptr, (char **) ((void*)0), 10);
}


__extension__ extern __inline __attribute__ ((__gnu_inline__)) long long int
__attribute__ ((__nothrow__ )) atoll (const char *__nptr)
{
  return strtoll (__nptr, (char **) ((void*)0), 10);
}
# 573 "/usr/include/stdlib.h" 3 4
extern int rand (void) __attribute__ ((__nothrow__ ));

extern void srand (unsigned int __seed) __attribute__ ((__nothrow__ ));
# 672 "/usr/include/stdlib.h" 3 4
extern void *malloc (size_t __size) __attribute__ ((__nothrow__ )) __attribute__ ((__malloc__))
                                         ;

extern void *calloc (size_t __nmemb, size_t __size)
     __attribute__ ((__nothrow__ )) __attribute__ ((__malloc__)) ;






extern void *realloc (void *__ptr, size_t __size)
     __attribute__ ((__nothrow__ )) __attribute__ ((__warn_unused_result__)) ;


extern void free (void *__ptr) __attribute__ ((__nothrow__ ));
# 724 "/usr/include/stdlib.h" 3 4
extern void *aligned_alloc (size_t __alignment, size_t __size)
     __attribute__ ((__nothrow__ )) __attribute__ ((__malloc__)) __attribute__ ((__alloc_align__ (1)))
                                         ;



extern void abort (void) __attribute__ ((__nothrow__ )) __attribute__ ((__noreturn__)) __attribute__ ((__cold__));



extern int atexit (void (*__func) (void)) __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1)));







extern int at_quick_exit (void (*__func) (void)) __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1)));
# 756 "/usr/include/stdlib.h" 3 4
extern void exit (int __status) __attribute__ ((__nothrow__ )) __attribute__ ((__noreturn__));





extern void quick_exit (int __status) __attribute__ ((__nothrow__ )) __attribute__ ((__noreturn__));





extern void _Exit (int __status) __attribute__ ((__nothrow__ )) __attribute__ ((__noreturn__));




extern char *getenv (const char *__name) __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1))) ;
# 923 "/usr/include/stdlib.h" 3 4
extern int system (const char *__command) ;
# 948 "/usr/include/stdlib.h" 3 4
typedef int (*__compar_fn_t) (const void *, const void *);
# 960 "/usr/include/stdlib.h" 3 4
extern void *bsearch (const void *__key, const void *__base,
        size_t __nmemb, size_t __size, __compar_fn_t __compar)
     __attribute__ ((__nonnull__ (1, 2, 5))) ;


# 1 "/usr/include/x86_64-linux-gnu/bits/stdlib-bsearch.h" 1 3 4
# 19 "/usr/include/x86_64-linux-gnu/bits/stdlib-bsearch.h" 3 4
extern __inline __attribute__ ((__gnu_inline__)) void *
bsearch (const void *__key, const void *__base, size_t __nmemb, size_t __size,
  __compar_fn_t __compar)
{
  const void *__p;
  int __comparison;

  while (__nmemb)
    {
      __p = (const void *) (((const char *) __base) + ((__nmemb >> 1) * __size));
      __comparison = (*__compar) (__key, __p);
      if (__comparison == 0)
 {




   return (void *) __p;



 }
      if (__comparison > 0)
 {
   __base = ((const char *) __p) + __size;
   --__nmemb;
 }
      __nmemb >>= 1;
    }

  return ((void*)0);
}
# 966 "/usr/include/stdlib.h" 2 3 4




extern void qsort (void *__base, size_t __nmemb, size_t __size,
     __compar_fn_t __compar) __attribute__ ((__nonnull__ (1, 4)));
# 980 "/usr/include/stdlib.h" 3 4
extern int abs (int __x) __attribute__ ((__nothrow__ )) __attribute__ ((__const__)) ;
extern long int labs (long int __x) __attribute__ ((__nothrow__ )) __attribute__ ((__const__)) ;


__extension__ extern long long int llabs (long long int __x)
     __attribute__ ((__nothrow__ )) __attribute__ ((__const__)) ;






extern div_t div (int __numer, int __denom)
     __attribute__ ((__nothrow__ )) __attribute__ ((__const__)) ;
extern ldiv_t ldiv (long int __numer, long int __denom)
     __attribute__ ((__nothrow__ )) __attribute__ ((__const__)) ;


__extension__ extern lldiv_t lldiv (long long int __numer,
        long long int __denom)
     __attribute__ ((__nothrow__ )) __attribute__ ((__const__)) ;
# 1062 "/usr/include/stdlib.h" 3 4
extern int mblen (const char *__s, size_t __n) __attribute__ ((__nothrow__ ));


extern int mbtowc (wchar_t *__restrict __pwc,
     const char *__restrict __s, size_t __n) __attribute__ ((__nothrow__ ));


extern int wctomb (char *__s, wchar_t __wchar) __attribute__ ((__nothrow__ ));



extern size_t mbstowcs (wchar_t *__restrict __pwcs,
   const char *__restrict __s, size_t __n) __attribute__ ((__nothrow__ ))
                                      ;

extern size_t wcstombs (char *__restrict __s,
   const wchar_t *__restrict __pwcs, size_t __n)
     __attribute__ ((__nothrow__ ))

                                    ;
# 1155 "/usr/include/stdlib.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/stdlib-float.h" 1 3 4
# 24 "/usr/include/x86_64-linux-gnu/bits/stdlib-float.h" 3 4
extern __inline __attribute__ ((__gnu_inline__)) double
__attribute__ ((__nothrow__ )) atof (const char *__nptr)
{
  return strtod (__nptr, (char **) ((void*)0));
}
# 1156 "/usr/include/stdlib.h" 2 3 4
# 2379 "/mnt/data/v2input/xxhash.h" 2





static __attribute__((__malloc__)) void* XXH_malloc(size_t s) { return malloc(s); }





static void XXH_free(void* p) { free(p); }



# 1 "/usr/include/string.h" 1 3 4
# 26 "/usr/include/string.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/libc-header-start.h" 1 3 4
# 27 "/usr/include/string.h" 2 3 4






# 1 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 1 3 4
# 98 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 3 4
# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_size_t.h" 1 3 4
# 99 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3 4
# 113 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 3 4
# 1 "/usr/local/swift/usr/lib/clang/17/include/__stddef_null.h" 1 3 4
# 114 "/usr/local/swift/usr/lib/clang/17/include/stddef.h" 2 3 4
# 34 "/usr/include/string.h" 2 3 4
# 43 "/usr/include/string.h" 3 4
extern void *memcpy (void *__restrict __dest, const void *__restrict __src,
       size_t __n) __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1, 2)));


extern void *memmove (void *__dest, const void *__src, size_t __n)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1, 2)));
# 61 "/usr/include/string.h" 3 4
extern void *memset (void *__s, int __c, size_t __n) __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1)));


extern int memcmp (const void *__s1, const void *__s2, size_t __n)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1, 2)));
# 80 "/usr/include/string.h" 3 4
extern int __memcmpeq (const void *__s1, const void *__s2, size_t __n)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1, 2)));
# 107 "/usr/include/string.h" 3 4
extern void *memchr (const void *__s, int __c, size_t __n)
      __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1)));
# 141 "/usr/include/string.h" 3 4
extern char *strcpy (char *__restrict __dest, const char *__restrict __src)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1, 2)));

extern char *strncpy (char *__restrict __dest,
        const char *__restrict __src, size_t __n)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1, 2)));


extern char *strcat (char *__restrict __dest, const char *__restrict __src)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1, 2)));

extern char *strncat (char *__restrict __dest, const char *__restrict __src,
        size_t __n) __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (1, 2)));


extern int strcmp (const char *__s1, const char *__s2)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1, 2)));

extern int strncmp (const char *__s1, const char *__s2, size_t __n)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1, 2)));


extern int strcoll (const char *__s1, const char *__s2)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1, 2)));

extern size_t strxfrm (char *__restrict __dest,
         const char *__restrict __src, size_t __n)
    __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (2))) ;
# 246 "/usr/include/string.h" 3 4
extern char *strchr (const char *__s, int __c)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1)));
# 273 "/usr/include/string.h" 3 4
extern char *strrchr (const char *__s, int __c)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1)));
# 293 "/usr/include/string.h" 3 4
extern size_t strcspn (const char *__s, const char *__reject)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1, 2)));


extern size_t strspn (const char *__s, const char *__accept)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1, 2)));
# 323 "/usr/include/string.h" 3 4
extern char *strpbrk (const char *__s, const char *__accept)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1, 2)));
# 350 "/usr/include/string.h" 3 4
extern char *strstr (const char *__haystack, const char *__needle)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1, 2)));




extern char *strtok (char *__restrict __s, const char *__restrict __delim)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (2)));



extern char *__strtok_r (char *__restrict __s,
    const char *__restrict __delim,
    char **__restrict __save_ptr)
     __attribute__ ((__nothrow__ )) __attribute__ ((__nonnull__ (2, 3)));
# 407 "/usr/include/string.h" 3 4
extern size_t strlen (const char *__s)
     __attribute__ ((__nothrow__ )) __attribute__ ((__pure__)) __attribute__ ((__nonnull__ (1)));
# 419 "/usr/include/string.h" 3 4
extern char *strerror (int __errnum) __attribute__ ((__nothrow__ ));
# 2395 "/mnt/data/v2input/xxhash.h" 2





static void* XXH_memcpy(void* dest, const void* src, size_t size)
{
    return memcpy(dest,src,size);
}

# 1 "/usr/local/swift/usr/lib/clang/17/include/limits.h" 1 3
# 25 "/usr/local/swift/usr/lib/clang/17/include/limits.h" 3
# 1 "/usr/include/limits.h" 1 3 4
# 26 "/usr/include/limits.h" 3 4
# 1 "/usr/include/x86_64-linux-gnu/bits/libc-header-start.h" 1 3 4
# 27 "/usr/include/limits.h" 2 3 4
# 26 "/usr/local/swift/usr/lib/clang/17/include/limits.h" 2 3
# 2406 "/mnt/data/v2input/xxhash.h" 2
# 2550 "/mnt/data/v2input/xxhash.h"
    typedef uint8_t xxh_u8;



typedef XXH32_hash_t xxh_u32;
# 2640 "/mnt/data/v2input/xxhash.h"
static xxh_u32 XXH_read32(const void* ptr)
{
    typedef __attribute__((__aligned__(1))) xxh_u32 xxh_unalign32;
    return *((const xxh_unalign32*)ptr);
}
# 2813 "/mnt/data/v2input/xxhash.h"
static xxh_u32 XXH_swap32 (xxh_u32 x)
{
    return ((x << 24) & 0xff000000 ) |
            ((x << 8) & 0x00ff0000 ) |
            ((x >> 8) & 0x0000ff00 ) |
            ((x >> 24) & 0x000000ff );
}
# 2831 "/mnt/data/v2input/xxhash.h"
typedef enum {
    XXH_aligned,
    XXH_unaligned
} XXH_alignment;
# 2862 "/mnt/data/v2input/xxhash.h"
static __attribute__((__unused__)) xxh_u32 XXH_readLE32(const void* ptr)
{
    return 1 ? XXH_read32(ptr) : XXH_swap32(XXH_read32(ptr));
}

static xxh_u32 XXH_readBE32(const void* ptr)
{
    return 1 ? XXH_swap32(XXH_read32(ptr)) : XXH_read32(ptr);
}


static __attribute__((__unused__)) xxh_u32
XXH_readLE32_align(const void* ptr, XXH_alignment align)
{
    if (align==XXH_unaligned) {
        return XXH_readLE32(ptr);
    } else {
        return 1 ? *(const xxh_u32*)ptr : XXH_swap32(*(const xxh_u32*)ptr);
    }
}






               unsigned XXH_versionNumber (void) { return (0 *100*100 + 8 *100 + 3); }
# 2928 "/mnt/data/v2input/xxhash.h"
static xxh_u32 XXH32_round(xxh_u32 acc, xxh_u32 input)
{
    acc += input * 0x85EBCA77U;
    acc = __builtin_rotateleft32(acc, 13);
    acc *= 0x9E3779B1U;
# 2972 "/mnt/data/v2input/xxhash.h"
    return acc;
}
# 2985 "/mnt/data/v2input/xxhash.h"
static xxh_u32 XXH32_avalanche(xxh_u32 hash)
{
    hash ^= hash >> 15;
    hash *= 0x85EBCA77U;
    hash ^= hash >> 13;
    hash *= 0xC2B2AE3DU;
    hash ^= hash >> 16;
    return hash;
}







static __attribute__((__unused__)) void
XXH32_initAccs(xxh_u32 *acc, xxh_u32 seed)
{
    __builtin_assume(acc != ((void*)0));
    acc[0] = seed + 0x9E3779B1U + 0x85EBCA77U;
    acc[1] = seed + 0x85EBCA77U;
    acc[2] = seed + 0;
    acc[3] = seed - 0x9E3779B1U;
}







static __attribute__((__unused__)) const xxh_u8 *
XXH32_consumeLong(
    xxh_u32 *restrict acc,
    xxh_u8 const *restrict input,
    size_t len,
    XXH_alignment align
)
{
    const xxh_u8* const bEnd = input + len;
    const xxh_u8* const limit = bEnd - 15;
    __builtin_assume(acc != ((void*)0));
    __builtin_assume(input != ((void*)0));
    __builtin_assume(len >= 16);
    do {
        acc[0] = XXH32_round(acc[0], XXH_readLE32_align(input, align)); input += 4;
        acc[1] = XXH32_round(acc[1], XXH_readLE32_align(input, align)); input += 4;
        acc[2] = XXH32_round(acc[2], XXH_readLE32_align(input, align)); input += 4;
        acc[3] = XXH32_round(acc[3], XXH_readLE32_align(input, align)); input += 4;
    } while (input < limit);

    return input;
}





static __attribute__((__unused__)) __attribute__((__pure__)) xxh_u32
XXH32_mergeAccs(const xxh_u32 *acc)
{
    __builtin_assume(acc != ((void*)0));
    return __builtin_rotateleft32(acc[0], 1) + __builtin_rotateleft32(acc[1], 7)
         + __builtin_rotateleft32(acc[2], 12) + __builtin_rotateleft32(acc[3], 18);
}
# 3067 "/mnt/data/v2input/xxhash.h"
static __attribute__((__pure__)) xxh_u32
XXH32_finalize(xxh_u32 hash, const xxh_u8* ptr, size_t len, XXH_alignment align)
{
# 3081 "/mnt/data/v2input/xxhash.h"
    if (ptr==((void*)0)) __builtin_assume(len == 0);


    if (!0) {
        len &= 15;
        while (len >= 4) {
            do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
            len -= 4;
        }
        while (len > 0) {
            do { hash += (*ptr++) * 0x165667B1U; hash = __builtin_rotateleft32(hash, 11) * 0x9E3779B1U; } while (0);
            --len;
        }
        return XXH32_avalanche(hash);
    } else {
         switch(len&15) {
           case 12: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         __attribute__ ((__fallthrough__));
           case 8: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         __attribute__ ((__fallthrough__));
           case 4: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         return XXH32_avalanche(hash);

           case 13: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         __attribute__ ((__fallthrough__));
           case 9: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         __attribute__ ((__fallthrough__));
           case 5: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         do { hash += (*ptr++) * 0x165667B1U; hash = __builtin_rotateleft32(hash, 11) * 0x9E3779B1U; } while (0);
                         return XXH32_avalanche(hash);

           case 14: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         __attribute__ ((__fallthrough__));
           case 10: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         __attribute__ ((__fallthrough__));
           case 6: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         do { hash += (*ptr++) * 0x165667B1U; hash = __builtin_rotateleft32(hash, 11) * 0x9E3779B1U; } while (0);
                         do { hash += (*ptr++) * 0x165667B1U; hash = __builtin_rotateleft32(hash, 11) * 0x9E3779B1U; } while (0);
                         return XXH32_avalanche(hash);

           case 15: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         __attribute__ ((__fallthrough__));
           case 11: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         __attribute__ ((__fallthrough__));
           case 7: do { hash += XXH_readLE32_align(ptr, align) * 0xC2B2AE3DU; ptr += 4; hash = __builtin_rotateleft32(hash, 17) * 0x27D4EB2FU; } while (0);
                         __attribute__ ((__fallthrough__));
           case 3: do { hash += (*ptr++) * 0x165667B1U; hash = __builtin_rotateleft32(hash, 11) * 0x9E3779B1U; } while (0);
                         __attribute__ ((__fallthrough__));
           case 2: do { hash += (*ptr++) * 0x165667B1U; hash = __builtin_rotateleft32(hash, 11) * 0x9E3779B1U; } while (0);
                         __attribute__ ((__fallthrough__));
           case 1: do { hash += (*ptr++) * 0x165667B1U; hash = __builtin_rotateleft32(hash, 11) * 0x9E3779B1U; } while (0);
                         __attribute__ ((__fallthrough__));
           case 0: return XXH32_avalanche(hash);
        }
        __builtin_assume(0);
        return hash;
    }
}
# 3156 "/mnt/data/v2input/xxhash.h"
static __attribute__((__unused__)) __attribute__((__pure__)) xxh_u32
XXH32_endian_align(const xxh_u8* input, size_t len, xxh_u32 seed, XXH_alignment align)
{
    xxh_u32 h32;

    if (input==((void*)0)) __builtin_assume(len == 0);

    if (len>=16) {
        xxh_u32 acc[4];
        XXH32_initAccs(acc, seed);

        input = XXH32_consumeLong(acc, input, len, align);

        h32 = XXH32_mergeAccs(acc);
    } else {
        h32 = seed + 0x165667B1U;
    }

    h32 += (xxh_u32)len;

    return XXH32_finalize(h32, input, len&15, align);
}


               XXH32_hash_t XXH32 (const void* input, size_t len, XXH32_hash_t seed)
{







    if (0) {
        if ((((size_t)input) & 3) == 0) {
            return XXH32_endian_align((const xxh_u8*)input, len, seed, XXH_aligned);
    } }

    return XXH32_endian_align((const xxh_u8*)input, len, seed, XXH_unaligned);

}






               XXH32_state_t* XXH32_createState(void)
{
    return (XXH32_state_t*)XXH_malloc(sizeof(XXH32_state_t));
}

               XXH_errorcode XXH32_freeState(XXH32_state_t* statePtr)
{
    XXH_free(statePtr);
    return XXH_OK;
}


               void XXH32_copyState(XXH32_state_t* dstState, const XXH32_state_t* srcState)
{
    XXH_memcpy(dstState, srcState, sizeof(*dstState));
}


               XXH_errorcode XXH32_reset(XXH32_state_t* statePtr, XXH32_hash_t seed)
{
    __builtin_assume(statePtr != ((void*)0));
    memset(statePtr, 0, sizeof(*statePtr));
    XXH32_initAccs(statePtr->acc, seed);
    return XXH_OK;
}



               XXH_errorcode
XXH32_update(XXH32_state_t* state, const void* input, size_t len)
{
    if (input==((void*)0)) {
        __builtin_assume(len == 0);
        return XXH_OK;
    }

    state->total_len_32 += (XXH32_hash_t)len;
    state->large_len |= (XXH32_hash_t)((len>=16) | (state->total_len_32>=16));

    __builtin_assume(state->bufferedSize < sizeof(state->buffer));
    if (len < sizeof(state->buffer) - state->bufferedSize) {
        XXH_memcpy(state->buffer + state->bufferedSize, input, len);
        state->bufferedSize += (XXH32_hash_t)len;
        return XXH_OK;
    }

    { const xxh_u8* xinput = (const xxh_u8*)input;
        const xxh_u8* const bEnd = xinput + len;

        if (state->bufferedSize) {
            XXH_memcpy(state->buffer + state->bufferedSize, xinput, sizeof(state->buffer) - state->bufferedSize);
            xinput += sizeof(state->buffer) - state->bufferedSize;

            (void)XXH32_consumeLong(state->acc, state->buffer, sizeof(state->buffer), XXH_aligned);
            state->bufferedSize = 0;
        }

        __builtin_assume(xinput <= bEnd);
        if ((size_t)(bEnd - xinput) >= sizeof(state->buffer)) {

            xinput = XXH32_consumeLong(state->acc, xinput, (size_t)(bEnd - xinput), XXH_unaligned);
        }

        if (xinput < bEnd) {

            XXH_memcpy(state->buffer, xinput, (size_t)(bEnd-xinput));
            state->bufferedSize = (unsigned)(bEnd-xinput);
        }
    }

    return XXH_OK;
}



               XXH32_hash_t XXH32_digest(const XXH32_state_t* state)
{
    xxh_u32 h32;

    if (state->large_len) {
        h32 = XXH32_mergeAccs(state->acc);
    } else {
        h32 = state->acc[2] + 0x165667B1U;
    }

    h32 += state->total_len_32;

    return XXH32_finalize(h32, state->buffer, state->bufferedSize, XXH_aligned);
}





               void XXH32_canonicalFromHash(XXH32_canonical_t* dst, XXH32_hash_t hash)
{
    do { _Static_assert(((sizeof(XXH32_canonical_t) == sizeof(XXH32_hash_t))),"sizeof(XXH32_canonical_t) == sizeof(XXH32_hash_t)"); } while(0);
    if (1) hash = XXH_swap32(hash);
    XXH_memcpy(dst, &hash, sizeof(*dst));
}

               XXH32_hash_t XXH32_hashFromCanonical(const XXH32_canonical_t* src)
{
    return XXH_readBE32(src);
}
# 3322 "/mnt/data/v2input/xxhash.h"
typedef XXH64_hash_t xxh_u64;
# 3353 "/mnt/data/v2input/xxhash.h"
static xxh_u64 XXH_read64(const void* ptr)
{
    typedef __attribute__((__aligned__(1))) xxh_u64 xxh_unalign64;
    return *((const xxh_unalign64*)ptr);
}
# 3379 "/mnt/data/v2input/xxhash.h"
static xxh_u64 XXH_swap64(xxh_u64 x)
{
    return ((x << 56) & 0xff00000000000000ULL) |
            ((x << 40) & 0x00ff000000000000ULL) |
            ((x << 24) & 0x0000ff0000000000ULL) |
            ((x << 8) & 0x000000ff00000000ULL) |
            ((x >> 8) & 0x00000000ff000000ULL) |
            ((x >> 24) & 0x0000000000ff0000ULL) |
            ((x >> 40) & 0x000000000000ff00ULL) |
            ((x >> 56) & 0x00000000000000ffULL);
}
# 3423 "/mnt/data/v2input/xxhash.h"
static __attribute__((__unused__)) xxh_u64 XXH_readLE64(const void* ptr)
{
    return 1 ? XXH_read64(ptr) : XXH_swap64(XXH_read64(ptr));
}

static xxh_u64 XXH_readBE64(const void* ptr)
{
    return 1 ? XXH_swap64(XXH_read64(ptr)) : XXH_read64(ptr);
}


static __attribute__((__unused__)) xxh_u64
XXH_readLE64_align(const void* ptr, XXH_alignment align)
{
    if (align==XXH_unaligned)
        return XXH_readLE64(ptr);
    else
        return 1 ? *(const xxh_u64*)ptr : XXH_swap64(*(const xxh_u64*)ptr);
}
# 3469 "/mnt/data/v2input/xxhash.h"
static xxh_u64 XXH64_round(xxh_u64 acc, xxh_u64 input)
{
    acc += input * 0xC2B2AE3D27D4EB4FULL;
    acc = __builtin_rotateleft64(acc, 31);
    acc *= 0x9E3779B185EBCA87ULL;
# 3491 "/mnt/data/v2input/xxhash.h"
    return acc;
}

static xxh_u64 XXH64_mergeRound(xxh_u64 acc, xxh_u64 val)
{
    val = XXH64_round(0, val);
    acc ^= val;
    acc = acc * 0x9E3779B185EBCA87ULL + 0x85EBCA77C2B2AE63ULL;
    return acc;
}


static xxh_u64 XXH64_avalanche(xxh_u64 hash)
{
    hash ^= hash >> 33;
    hash *= 0xC2B2AE3D27D4EB4FULL;
    hash ^= hash >> 29;
    hash *= 0x165667B19E3779F9ULL;
    hash ^= hash >> 32;
    return hash;
}
# 3520 "/mnt/data/v2input/xxhash.h"
static __attribute__((__unused__)) void
XXH64_initAccs(xxh_u64 *acc, xxh_u64 seed)
{
    __builtin_assume(acc != ((void*)0));
    acc[0] = seed + 0x9E3779B185EBCA87ULL + 0xC2B2AE3D27D4EB4FULL;
    acc[1] = seed + 0xC2B2AE3D27D4EB4FULL;
    acc[2] = seed + 0;
    acc[3] = seed - 0x9E3779B185EBCA87ULL;
}







static __attribute__((__unused__)) const xxh_u8 *
XXH64_consumeLong(
    xxh_u64 *restrict acc,
    xxh_u8 const *restrict input,
    size_t len,
    XXH_alignment align
)
{
    const xxh_u8* const bEnd = input + len;
    const xxh_u8* const limit = bEnd - 31;
    __builtin_assume(acc != ((void*)0));
    __builtin_assume(input != ((void*)0));
    __builtin_assume(len >= 32);
    do {

        if (sizeof(void *) < sizeof(xxh_u64)) {
            size_t i;
            for (i = 0; i < 4; i++) {
                acc[i] = XXH64_round(acc[i], XXH_readLE64_align(input, align));
                input += 8;
            }
        } else {
            acc[0] = XXH64_round(acc[0], XXH_readLE64_align(input, align)); input += 8;
            acc[1] = XXH64_round(acc[1], XXH_readLE64_align(input, align)); input += 8;
            acc[2] = XXH64_round(acc[2], XXH_readLE64_align(input, align)); input += 8;
            acc[3] = XXH64_round(acc[3], XXH_readLE64_align(input, align)); input += 8;
        }
    } while (input < limit);

    return input;
}





static __attribute__((__unused__)) __attribute__((__pure__)) xxh_u64
XXH64_mergeAccs(const xxh_u64 *acc)
{
    __builtin_assume(acc != ((void*)0));
    {
        xxh_u64 h64 = __builtin_rotateleft64(acc[0], 1) + __builtin_rotateleft64(acc[1], 7)
                    + __builtin_rotateleft64(acc[2], 12) + __builtin_rotateleft64(acc[3], 18);

        if (sizeof(void *) < sizeof(xxh_u64)) {
            size_t i;
            for (i = 0; i < 4; i++) {
                h64 = XXH64_mergeRound(h64, acc[i]);
            }
        } else {
            h64 = XXH64_mergeRound(h64, acc[0]);
            h64 = XXH64_mergeRound(h64, acc[1]);
            h64 = XXH64_mergeRound(h64, acc[2]);
            h64 = XXH64_mergeRound(h64, acc[3]);
        }
        return h64;
    }
}
# 3610 "/mnt/data/v2input/xxhash.h"
static __attribute__((__pure__)) xxh_u64
XXH64_finalize(xxh_u64 hash, const xxh_u8* ptr, size_t len, XXH_alignment align)
{
    if (ptr==((void*)0)) __builtin_assume(len == 0);
    len &= 31;
    while (len >= 8) {
        xxh_u64 const k1 = XXH64_round(0, XXH_readLE64_align(ptr, align));
        ptr += 8;
        hash ^= k1;
        hash = __builtin_rotateleft64(hash,27) * 0x9E3779B185EBCA87ULL + 0x85EBCA77C2B2AE63ULL;
        len -= 8;
    }
    if (len >= 4) {
        hash ^= (xxh_u64)(XXH_readLE32_align(ptr, align)) * 0x9E3779B185EBCA87ULL;
        ptr += 4;
        hash = __builtin_rotateleft64(hash, 23) * 0xC2B2AE3D27D4EB4FULL + 0x165667B19E3779F9ULL;
        len -= 4;
    }
    while (len > 0) {
        hash ^= (*ptr++) * 0x27D4EB2F165667C5ULL;
        hash = __builtin_rotateleft64(hash, 11) * 0x9E3779B185EBCA87ULL;
        --len;
    }
    return XXH64_avalanche(hash);
}
# 3654 "/mnt/data/v2input/xxhash.h"
static __attribute__((__unused__)) __attribute__((__pure__)) xxh_u64
XXH64_endian_align(const xxh_u8* input, size_t len, xxh_u64 seed, XXH_alignment align)
{
    xxh_u64 h64;
    if (input==((void*)0)) __builtin_assume(len == 0);

    if (len>=32) {
        xxh_u64 acc[4];
        XXH64_initAccs(acc, seed);

        input = XXH64_consumeLong(acc, input, len, align);

        h64 = XXH64_mergeAccs(acc);
    } else {
        h64 = seed + 0x27D4EB2F165667C5ULL;
    }

    h64 += (xxh_u64) len;

    return XXH64_finalize(h64, input, len, align);
}



               XXH64_hash_t XXH64 (__attribute__((__noescape__)) const void* input, size_t len, XXH64_hash_t seed)
{







    if (0) {
        if ((((size_t)input) & 7)==0) {
            return XXH64_endian_align((const xxh_u8*)input, len, seed, XXH_aligned);
    } }

    return XXH64_endian_align((const xxh_u8*)input, len, seed, XXH_unaligned);


}




               XXH64_state_t* XXH64_createState(void)
{
    return (XXH64_state_t*)XXH_malloc(sizeof(XXH64_state_t));
}

               XXH_errorcode XXH64_freeState(XXH64_state_t* statePtr)
{
    XXH_free(statePtr);
    return XXH_OK;
}


               void XXH64_copyState(__attribute__((__noescape__)) XXH64_state_t* dstState, const XXH64_state_t* srcState)
{
    XXH_memcpy(dstState, srcState, sizeof(*dstState));
}


               XXH_errorcode XXH64_reset(__attribute__((__noescape__)) XXH64_state_t* statePtr, XXH64_hash_t seed)
{
    __builtin_assume(statePtr != ((void*)0));
    memset(statePtr, 0, sizeof(*statePtr));
    XXH64_initAccs(statePtr->acc, seed);
    return XXH_OK;
}


               XXH_errorcode
XXH64_update (__attribute__((__noescape__)) XXH64_state_t* state, __attribute__((__noescape__)) const void* input, size_t len)
{
    if (input==((void*)0)) {
        __builtin_assume(len == 0);
        return XXH_OK;
    }

    state->total_len += len;

    __builtin_assume(state->bufferedSize <= sizeof(state->buffer));
    if (len < sizeof(state->buffer) - state->bufferedSize) {
        XXH_memcpy(state->buffer + state->bufferedSize, input, len);
        state->bufferedSize += (XXH32_hash_t)len;
        return XXH_OK;
    }

    { const xxh_u8* xinput = (const xxh_u8*)input;
        const xxh_u8* const bEnd = xinput + len;

        if (state->bufferedSize) {
            XXH_memcpy(state->buffer + state->bufferedSize, xinput, sizeof(state->buffer) - state->bufferedSize);
            xinput += sizeof(state->buffer) - state->bufferedSize;

            (void)XXH64_consumeLong(state->acc, state->buffer, sizeof(state->buffer), XXH_aligned);
            state->bufferedSize = 0;
        }

        __builtin_assume(xinput <= bEnd);
        if ((size_t)(bEnd - xinput) >= sizeof(state->buffer)) {

            xinput = XXH64_consumeLong(state->acc, xinput, (size_t)(bEnd - xinput), XXH_unaligned);
        }

        if (xinput < bEnd) {

            XXH_memcpy(state->buffer, xinput, (size_t)(bEnd-xinput));
            state->bufferedSize = (unsigned)(bEnd-xinput);
        }
    }

    return XXH_OK;
}



               XXH64_hash_t XXH64_digest(__attribute__((__noescape__)) const XXH64_state_t* state)
{
    xxh_u64 h64;

    if (state->total_len >= 32) {
        h64 = XXH64_mergeAccs(state->acc);
    } else {
        h64 = state->acc[2] + 0x27D4EB2F165667C5ULL;
    }

    h64 += (xxh_u64) state->total_len;

    return XXH64_finalize(h64, state->buffer, (size_t)state->total_len, XXH_aligned);
}





               void XXH64_canonicalFromHash(__attribute__((__noescape__)) XXH64_canonical_t* dst, XXH64_hash_t hash)
{
    do { _Static_assert(((sizeof(XXH64_canonical_t) == sizeof(XXH64_hash_t))),"sizeof(XXH64_canonical_t) == sizeof(XXH64_hash_t)"); } while(0);
    if (1) hash = XXH_swap64(hash);
    XXH_memcpy(dst, &hash, sizeof(*dst));
}


               XXH64_hash_t XXH64_hashFromCanonical(__attribute__((__noescape__)) const XXH64_canonical_t* src)
{
    return XXH_readBE64(src);
}
# 10 "/mnt/data/v2input/xxhash64.c" 2

