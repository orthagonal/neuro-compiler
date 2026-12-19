#ifndef NCC_SSA_MIR_REWRITE_RUNTIME_H
#define NCC_SSA_MIR_REWRITE_RUNTIME_H
#include "compiler/shared/device_abi/pipeline.h"
/* Weights (1345 FP32) and program (8 int64) are immutable device buffers
 * loaded once from the matching frozen assets; no Python at runtime.
 * Returned scratch owns the cloned output args/live and stats. Other fields
 * of the SSA are borrowed. Release only after consumers are finished. */
typedef struct {E2Result storage;E2SSA ssa;E2I *stats;} SSARewriteResult;
int rewrite_ssa_branch_conditions(const E2Runtime*,const E2SSA*,const float*,const E2I*,int,SSARewriteResult*);
int release_ssa_rewrite(const E2Runtime*,SSARewriteResult*);
/* In-place N15 pre-allocation MIR rewrite. Original row/ABI storage stays
 * resident; counts/offsets updated exactly as in n15_memory.compact. */
typedef struct {E2I B,O,blocks,row_offsets;E2I *headers,*operands,*count,*block_offsets,*row_offset;unsigned *status;} MIRRewriteView;
int rewrite_mir_compare_branches(const E2Runtime*,const E2SSA*,MIRRewriteView*,const float*,const E2I*,const E2I*,int,E2Result*,E2I**);
int release_mir_rewrite(const E2Runtime*,E2Result*);
typedef struct RecoveredOptimizationAssets RecoveredOptimizationAssets;
typedef struct {const float*weights;const E2I*ssa_program,*mir_program,*mir_drop;int lookup;const RecoveredOptimizationAssets *recovery;} BackendOptimizationAssets;
/* Opt-in native Plan-to-ELF schedule; links pipeline_e6.c instead of the
 * E2 pipeline.c. Does not silently enable old Round10 handwritten passes. */
int compile_plan_with_backend_rewrites(const E2Runtime*,const E2Plan*,const E2SymbolInput*,E2I,E2I,E2I,E2I,const BackendOptimizationAssets*,E2Compilation*);
#endif
