#ifndef NCC_E17BQ_RUNTIME_H
#define NCC_E17BQ_RUNTIME_H
#include "compiler/shared/device_abi/pipeline.h"
typedef struct {const E2I*templates;const float*cost;} UnifiedIselTemplates;
int apply_unified_isel_templates(const E2Runtime*,const E2SSA*,E2Result*,const UnifiedIselTemplates*,const E2I*guard,const int*unified_phase_masks);
#endif
