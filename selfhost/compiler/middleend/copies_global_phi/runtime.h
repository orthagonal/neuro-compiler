#ifndef NCC_E17BO_RUNTIME_H
#define NCC_E17BO_RUNTIME_H
#include "legacy/e17_history/native_e2/pipeline.h"
/* Original G2A proof-selected identical-incoming PHIs. Independent of G2C
 * learned copy scheduling. Only mutable private finalized SSA is accepted. */
int e17bo_g2a(const E2Runtime*, E2FinalSSA*);
int e17bo_r3(const E2Runtime*, E2FinalSSA*);
int e17bo_g2b(const E2Runtime*,const E2SSA*,E2Result*,int);
int e17bo_g2c(const E2Runtime*,const E2SSA*,E2Result*,const float*);
int e17bo_global_refine(const E2Runtime*,E2I,E2I,E2I,const E2I*,const E2I*,const E2I*,const E2I*,const E2I*,const E2I*,const E2I*,const float*,E2I*);
int e17bo_global_live(const E2Runtime*,const E2SSA*,E2Result*,const float*);
int e17bo_global_live_target(const E2Runtime*,const E2SSA*,E2Result*,const float*,int);
int e17bo_global_refine_target(const E2Runtime*,E2I,E2I,E2I,int,const E2I*,const E2I*,const E2I*,const E2I*,const E2I*,const E2I*,const E2I*,const float*,E2I*);
#endif
