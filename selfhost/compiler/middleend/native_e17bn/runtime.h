#ifndef NCC_E17BN_RUNTIME_H
#define NCC_E17BN_RUNTIME_H
#include "compiler/optimizer/native_e7/runtime.h"
#include "compiler/optimizer/native_e8/runtime.h"
#include "compiler/middleend/native_e17bp/runtime.h"
#include "compiler/optimizer/native_e17bq/runtime.h"
#include "compiler/optimizer/native_e17br/runtime.h"
#include "compiler/optimizer/native_e17bu/runtime.h"
#include "compiler/optimizer/native_e17bv/runtime.h"
#include "compiler/middleend/native_e17bw/runtime.h"
typedef struct E17BNAssets {const E2I *epilogue,*forward,*delete_program;const E8R6Model *r6; E2I *r6_stats,*post_stats;const float *g2_ranker,*g4b12_cost; const E17BPAssets *k5;const E17BQAssets *g3c;const E17BWR13 *r13;const float *address;const unsigned char *fixed,*whole_region,*active;const E2I *rep,*fixed_good,*fixed_bind;unsigned *whole_used;E2I *r13_used; E2I *k5_live_stats; } E17BNAssets;
/* Restore frozen R6 only on the original homogeneous two-argument scalar SysV
 * contract. All packing, gating and home commit are device operations. */
int e17bn_r6(const E2Runtime*,const E2SSA*,E2Result*,const E8R6Model*,E2I*stats);
#endif
