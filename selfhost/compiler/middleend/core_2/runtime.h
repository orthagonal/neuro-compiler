#ifndef NCC_E17BB_RUNTIME_H
#define NCC_E17BB_RUNTIME_H
#include "compiler/middleend/features_counts_length/runtime.h"
#include "compiler/middleend/core_3/runtime.h"
typedef struct {ScheduleDecisionAssets bank;const E2I*perm;E2I*stats;DefUseRewriteAssets defuse;E2I*defuse_stats;int defuse_apply;const E2I*region_guard;int identity_guard;} LiveSchedulingAssets;
/* Independent live MIR certification; all frozen permutation IDs, subject to native operand representation and proof. Caller owns stats
 * [eligible,compatible,selected,applied], device-resident until output. */
int schedule_live_instructions(const E2Runtime*,const E2SSA*,E2Result*,const LiveSchedulingAssets*);
#endif
