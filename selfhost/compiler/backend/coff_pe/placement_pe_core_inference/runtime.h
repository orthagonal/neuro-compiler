#ifndef NCC_E17BA_RUNTIME_H
#define NCC_E17BA_RUNTIME_H
#include "compiler/cli/gate_backend_plan_trace/backend.h"
#include "compiler/middleend/core_2/runtime.h"
/* Restricted original common LP64/LLP64 scalar source target. The result
 * owns ordinary E2Compilation buffers, but its object is AMD64 COFF. */
int e17ba_lower_source(const E2Runtime*,const E17AUSource*,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,E2I*history,E2Compilation*);
int e17bb_lower_source(const E2Runtime*,const E17AUSource*,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,E2I*,E2Compilation*,const LiveSchedulingAssets*);
int e17bb_lower_elf(const E2Runtime*,const E17AUSource*,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,const E17AWJob*,E2Compilation*,const LiveSchedulingAssets*);
#endif
