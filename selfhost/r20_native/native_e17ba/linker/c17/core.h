#ifndef NL_CORE_H
#define NL_CORE_H
#include <stddef.h>
#include <stdint.h>
#if defined(_WIN32) && defined(NL_SHARED)
#define NL_API __declspec(dllexport)
#else
#define NL_API
#endif
/* Caller owns buffers; capacities in elements. No overlapping buffers. */
NL_API int nl_decode(uint32_t kind,const unsigned char *p,size_t len,int64_t *out,size_t cap);
NL_API int64_t nl_archive(const unsigned char *p,size_t len,int64_t *out,size_t cap);
NL_API int64_t nl_partition(size_t n,size_t cap,const int64_t *e,const double *w,size_t k,int64_t *members,int64_t *offsets);
NL_API int nl_score_scalar(const int64_t *p,const int64_t *e,const int64_t *w,int64_t *out,int64_t batch,int64_t nodes,int64_t edges);
NL_API int nl_score(const int64_t *p,const int64_t *e,const int64_t *w,int64_t *out,int64_t batch,int64_t nodes,int64_t edges);
NL_API int nl_has_avx2(void);
NL_API int nl_score_validate(const int64_t *p,const int64_t *e,const int64_t *w,int64_t *out,int64_t batch,int64_t nodes,int64_t edges);
/* ELF RELA modulo-2^64 value arithmetic; semantic fit only. Caller validates
 * relocation kind, addresses, overlap and section bounds separately. */
NL_API int nl_elf_reloc(const int64_t *s,const int64_t *a,const int64_t *p,const int64_t *t,int64_t *out,unsigned char *fit,size_t b,size_t k);
/* Aligned offsets in permutation order, inverse scatter; rejects overflow and
 * invalid/duplicate IDs. Caller provides seen[n] scratch. */
NL_API int nl_layout(const int64_t *sizes,const int64_t *aligns,const int64_t *orders,int64_t *out,unsigned char *seen,size_t b,size_t n,int64_t base);
#endif
