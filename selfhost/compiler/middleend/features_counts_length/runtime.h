#ifndef NCC_E17AY_RUNTIME_H
#define NCC_E17AY_RUNTIME_H
#include "compiler/middleend/banks_transactions/runtime.h"
typedef struct {const float*w0,*b0,*w1,*b1;} E17AYNet;
typedef struct {const E2I*count,*length;const unsigned char*shape;E17AYNet locator,selector;} E17AYScheduleAssets;
typedef struct {E2Result storage;E2I B,C,K;float*features,*locator,*selector;E2I*compatible,*raw_ids,*masked_ids,*certified_ids;unsigned*status;} E17AYResult;
/* Bounded original normalized R11 scheduling windows. `certified` is an
 * independent proof mask [B,18], not inferred from a learned score. NULL
 * disables certified output (all -1). This API proposes; never commits edits. */
int e17ay_schedule_run(const E2Runtime*,E2I B,E2I N,E2I L,const E2I*count,const E2I*length,const unsigned char*raw,const float*extra,const E17AYScheduleAssets*,const E2I*certified,E17AYResult*);
int e17ay_release(const E2Runtime*,E17AYResult*);
#endif
