#ifndef NCC_E17BQ_RUNTIME_H
#define NCC_E17BQ_RUNTIME_H
#include "compiler/shared/device_abi/pipeline.h"
typedef struct {const E2I*templates;const float*cost;} E17BQAssets;
int e17bq_isel(const E2Runtime*,const E2SSA*,E2Result*,const E17BQAssets*,const E2I*guard);
#endif
