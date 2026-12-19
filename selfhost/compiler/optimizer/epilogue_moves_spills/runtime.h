#ifndef E7_RUNTIME_H
#define E7_RUNTIME_H
#include "compiler/middleend/ssa_mir/runtime.h"
/* Original Windows recipe and physical-MIR tensor contracts. */
typedef struct {E2I B,M,L,G,F;E2I *headers,*operands;const E2I *count;E2I *labels;const E2I *blockmap,*function_ranges;const unsigned char*valid;const unsigned*status;} NativeMIRView;
typedef struct {E2I P;const E2I *headers,*operands,*count,*frame_bytes,*callee_saved_mask;const unsigned char*valid;const unsigned*status;} PhysicalMIRView;
int remove_redundant_moves(const E2Runtime*,NativeMIRView*,const PhysicalMIRView*,const float*,const E2I*,const E2I*,int,E2Result*,E2I**);
int analyze_physical_dataflow(const E2Runtime*,NativeMIRView*,const PhysicalMIRView*,const E2I*,const E2I*,E2Result*,E2I**);
int rewrite_function_epilogues(const E2Runtime*,NativeMIRView*,const PhysicalMIRView*,const E2I*rowmap,const float*,const E2I*,int,E2Result*,E2I**);
int eliminate_spill_reloads(const E2Runtime*,NativeMIRView*,const PhysicalMIRView*,const float*,const E2I*,int,E2Result*,E2I**);
typedef struct {E2Result stages[4];E2I *stats[4];int completed;} PostAllocationResult;
int optimize_post_allocation(const E2Runtime*,NativeMIRView*,const PhysicalMIRView*,const E2I*rowmap,const float*,const E2I*epilogue,const E2I*forward,const E2I*del,int version,int lookup,int unread,PostAllocationResult*);
int release_post_allocation_result(const E2Runtime*,PostAllocationResult*);
#endif
