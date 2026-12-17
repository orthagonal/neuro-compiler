#ifndef NCC_R20_LIVE_STAGE_H
#define NCC_R20_LIVE_STAGE_H
#include "eligibility.h"
#ifdef __cplusplus
extern "C" {
#endif
struct E17AUSource;
/* Only allocation-size metadata returns to the host. Decisions and edits stay on device. */
int r20_live_cuda(const E2Runtime*, E2FinalSSA*, R20ISemantic, E2I*);
int r20_live_source(const E2Runtime*, const struct E17AUSource*, E2FinalSSA*, E2I*);
#ifdef __cplusplus
}
#endif
#endif
