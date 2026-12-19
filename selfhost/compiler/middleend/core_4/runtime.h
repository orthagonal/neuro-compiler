#ifndef NCC_E17BN_RUNTIME_H
#define NCC_E17BN_RUNTIME_H
#include "compiler/optimizer/epilogue_moves_spills/runtime.h"
#include "compiler/optimizer/register_allocation/runtime.h"
#include "compiler/middleend/graph_bdd/runtime.h"
#include "compiler/optimizer/isel_ids_templates/runtime.h"
#include "compiler/optimizer/address_weights/runtime.h"
#include "compiler/optimizer/loop_fixed_fuse_runtime/runtime.h"
#include "compiler/optimizer/regions_layout_dispatch/runtime.h"
#include "compiler/middleend/memory_cfg_placement_alternative/runtime.h"
typedef struct RecoveredOptimizationAssets {const E2I *epilogue,*forward,*delete_program;const AllocationRefinementModel *r6; E2I *r6_stats,*post_stats;const float *g2_ranker,*g4b12_cost; const GraphRewriteAssets *k5;const InstructionSelectionAssets *g3c;const FunctionDecisionAssets *r13;const float *address;const unsigned char *fixed,*whole_region,*active;const E2I *rep,*fixed_good,*fixed_bind;unsigned *whole_used;E2I *r13_used; E2I *k5_live_stats; } RecoveredOptimizationAssets;
/* Restore frozen R6 only on the original homogeneous two-argument scalar SysV
 * contract. All packing, gating and home commit are device operations. */
int e17bn_r6(const E2Runtime*,const E2SSA*,E2Result*,const AllocationRefinementModel*,E2I*stats);
#endif
