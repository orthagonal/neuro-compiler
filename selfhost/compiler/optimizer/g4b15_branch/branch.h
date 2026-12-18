#ifndef NCC_G4B15_BRANCH_H
#define NCC_G4B15_BRANCH_H
#include "legacy/e17_history/native_e2/pipeline.h"
#ifdef __cplusplus
extern "C" {
#endif
int g4b15_branch_run(const E2Runtime*,const E2SSA*,E2Result*,const E2I*);
int g4b15_immediate_run(const E2Runtime*,const E2SSA*,E2Result*,const E2I*);
#ifdef __cplusplus
}
#endif
#endif
