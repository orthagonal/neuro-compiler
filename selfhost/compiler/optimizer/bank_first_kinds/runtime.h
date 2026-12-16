#ifndef NCC_E17BT_RUNTIME_H
#define NCC_E17BT_RUNTIME_H
#include "legacy/e17_history/native_e2/pipeline.h"
typedef struct {E2I K,L,M,R;const E2I *pattern,*roles,*types,*first,*length,*target,*target_roles,*outlength;const float *locator_w0,*locator_b0,*locator_w1,*locator_b1,*selector_w0,*selector_b0,*selector_w1,*selector_b1;} E17BTBank;
/* Match, neural-score and select on normalized query tensors. No proof or
 * write to live IR is implied by a successful proposal. */
int e17bt_propose(const E2Runtime*,E2I,const E17BTBank*,const E2I*,const E2I*,const E2I*,const float*,E2I*,float*,float*,E2I*);
int e17bt_bind(const E2Runtime*,E2I,const E17BTBank*,const E2I*,const E2I*,const E2I*,E2I*,E2I*);
#endif
