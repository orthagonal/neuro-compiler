#ifndef NCC_E17AY_RUNTIME_H
#define NCC_E17AY_RUNTIME_H
#include "compiler/middleend/banks_transactions/runtime.h"
typedef struct {const float*w0,*b0,*w1,*b1;} PackedDecisionNetwork;
typedef struct {const E2I*count,*length;const unsigned char*shape;PackedDecisionNetwork locator,selector;} ScheduleDecisionAssets;
typedef struct {E2Result storage;E2I B,C,K;float*features,*locator,*selector;E2I*compatible,*raw_ids,*masked_ids,*certified_ids;unsigned*status;} ScheduleDecisionResult;
/* Bounded original normalized R11 scheduling windows. `certified` is an
 * independent proof mask [B,18], not inferred from a learned score. NULL
 * disables certified output (all -1). This API proposes; never commits edits. */
int score_schedule_decisions(const E2Runtime*,E2I B,E2I N,E2I L,const E2I*count,const E2I*length,const unsigned char*raw,const float*extra,const ScheduleDecisionAssets*,const E2I*certified,ScheduleDecisionResult*);
int release_schedule_decisions(const E2Runtime*,ScheduleDecisionResult*);
#endif
