#ifndef NCC_G4B15_BRANCH_H
#define NCC_G4B15_BRANCH_H
#include "compiler/shared/device_abi/pipeline.h"
#ifdef __cplusplus
extern "C" {
#endif
int rewrite_mir_branch_edits(const E2Runtime*,const E2SSA*,E2Result*,const E2I*);
int rewrite_mir_immediate_edits(const E2Runtime*,const E2SSA*,E2Result*,const E2I*);
#ifdef __cplusplus
}
#endif
#endif
