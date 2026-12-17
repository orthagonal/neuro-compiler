#ifndef NCC_R9_ALLOCATE_H
#define NCC_R9_ALLOCATE_H
#include "legacy/e17_history/native_e2/pipeline.h"
#ifdef __cplusplus
extern "C" {
#endif
int e17_r9_allocate(const E2Runtime*rt,E2I V,E2I K,E2I O,E2I W,
 const E2I*owner,const E2I*block,const E2I*begin,const E2I*end,const E2I*first,const E2I*last,
 const E2I*home,const E2I*bank,const E2I*li,const E2I*lo,const E2I*use,const E2I*defs,const E2I*eu,
 const E2I*phi,const E2I*counts,const E2I*headers,const E2I*operands,const E2I*count,E2I F,
 const E2I*rows,const unsigned char*live,const E2I*object_owner,const E2I*object_size,const E2I*width,E2I*scratch0,E2I*scratch1);
#ifdef __cplusplus
}
#endif
#endif
