#ifndef NCC_R20_REGION_COMPOSE_H
#define NCC_R20_REGION_COMPOSE_H
#include "compiler/middleend/inlining_tiles/runtime.h"
#ifdef __cplusplus
extern "C" {
#endif
int r20_fixed_gate(const E2Runtime*,const E2SSA*,const E2I*,const E2I*,E2I*);
int r20_region_filter(const E2Runtime*,const E2SSA*,RegionalCandidates*);
int r20_region_prune(const E2Runtime*,const E2SSA*,const E2Result*,const E2I*,const E2I*,const E2I*,const E2I*,const E2I*,const RegionalCandidates*,InlineTileWorkspace*);
#ifdef __cplusplus
}
#endif
#endif
