#ifndef NCC_R20_INLINE_H
#define NCC_R20_INLINE_H
#include "legacy/e17_history/native_e2/pipeline.h"
#define R20I_EXTRA 16
/* All inputs/outputs are device addresses. proposal[b]={call value ID,
 * staged selector ID}; -1 abstains. One selected site per unit per round.
 * Production eligibility is derived from the same native source object;
 * the external binding array exists only in qualification builds. */
typedef struct { E2I call,pos,n,ret,incoming_mem,src[R20I_EXTRA+1],a[R20I_EXTRA+1][2]; } R20IPlan;
typedef struct { E2Result storage; E2SSA ssa; R20IPlan *plan; unsigned char *eligibility,*dominance; } R20IResult;
/* No public caller-supplied certificate in production. */
struct E17AUSource;
int r20i_run_source(const E2Runtime*,const struct E17AUSource*,const E2I*,R20IResult*);
#ifdef R20_INLINE_QUALIFICATION
int r20i_run(const E2Runtime*,const E2SSA*,const E2I*,const unsigned char*,R20IResult*);
#endif
int r20i_release(const E2Runtime*,R20IResult*);
#endif
