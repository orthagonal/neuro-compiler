#ifndef NCC_E17BR_RUNTIME_H
#define NCC_E17BR_RUNTIME_H
#include "compiler/shared/device_abi/pipeline.h"
int rewrite_address_modes(const E2Runtime*,const E2SSA*,E2Result*,const float*,const E2I*guard);
#endif
