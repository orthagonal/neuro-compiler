#ifndef NCC_E17AW_BACKEND_H
#define NCC_E17AW_BACKEND_H
#include "compiler/middleend/batch/batch.h"
#include "compiler/middleend/adapters_r9/runtime.h"
/* Each unit retains its original capacities. Workspace is caller-owned,
 * sized for Q=3*(LC+E) as in E15. All runtimes use one ordered device stream.
 * Batch, workspace and immutable model assets must outlive the output. */
typedef struct {E2I*history;RegionalCandidates*candidates;InlineTileWorkspace*inline_work;int tile;E2I tiles;} E17AWJob;
typedef struct E17AWObjects E17AWObjects;
int e17aw_lower_batch(const E17AVBatch*,const E2Runtime*,const E2Runtime*,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,const E17AWJob*,size_t,E17AWObjects**);
const E2Compilation*e17aw_unit(const E17AWObjects*,size_t);
int e17aw_release(E17AWObjects*);
/* Internal bounded finalized SSA consumer. Not a generic packet importer. */
int e17aw_lower_final(const E2Runtime*,const E2Runtime*,const E2Runtime*,const E2FinalSSA*,const unsigned*,const E2SymbolInput*,E2I,E2I,E2I,E2I,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,E2I*,RegionalCandidates*,InlineTileWorkspace*,int,E2I,E2Compilation*);
#endif
