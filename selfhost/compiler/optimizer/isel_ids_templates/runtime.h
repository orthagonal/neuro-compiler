#ifndef NCC_E17BQ_RUNTIME_H
#define NCC_E17BQ_RUNTIME_H
#include "legacy/e17_history/native_e2/pipeline.h"
typedef struct {const E2I*templates;const float*cost;} E17BQAssets;
int e17bq_isel(const E2Runtime*,const E2SSA*,E2Result*,const E17BQAssets*,const E2I*guard);
#endif
