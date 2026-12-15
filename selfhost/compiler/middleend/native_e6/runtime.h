#ifndef NCC_E6_RUNTIME_H
#define NCC_E6_RUNTIME_H
#include "legacy/e17_history/native_e2/pipeline.h"
/* Weights (1345 FP32) and program (8 int64) are immutable device buffers
 * loaded once from the matching frozen assets; no Python at runtime.
 * Returned scratch owns the cloned output args/live and stats. Other fields
 * of the SSA are borrowed. Release only after consumers are finished. */
typedef struct {E2Result storage;E2SSA ssa;E2I *stats;} E6SSA;
int e6_ssa_run(const E2Runtime*,const E2SSA*,const float*,const E2I*,int,E6SSA*);
int e6_ssa_release(const E2Runtime*,E6SSA*);
/* In-place N15 pre-allocation MIR rewrite. Original row/ABI storage stays
 * resident; counts/offsets updated exactly as in n15_memory.compact. */
typedef struct {E2I B,O,blocks,row_offsets;E2I *headers,*operands,*count,*block_offsets,*row_offset;unsigned *status;} E6MIR;
int e6_mir_run(const E2Runtime*,const E2SSA*,E6MIR*,const float*,const E2I*,const E2I*,int,E2Result*,E2I**);
int e6_mir_release(const E2Runtime*,E2Result*);
typedef struct E17BNAssets E17BNAssets;
typedef struct {const float*weights;const E2I*ssa_program,*mir_program,*mir_drop;int lookup;const E17BNAssets *recovery;} E6Assets;
/* Opt-in native Plan-to-ELF schedule; links pipeline_e6.c instead of the
 * E2 pipeline.c. Does not silently enable old Round10 handwritten passes. */
int e6_compile_plan(const E2Runtime*,const E2Plan*,const E2SymbolInput*,E2I,E2I,E2I,E2I,const E6Assets*,E2Compilation*);
#endif
