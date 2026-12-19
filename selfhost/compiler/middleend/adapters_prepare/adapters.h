#ifndef NCC_E17AR_ADAPTERS_H
#define NCC_E17AR_ADAPTERS_H
#include "compiler/middleend/arena/arena.h"
#include "compiler/frontend/legacy/ast_lexer/semantic_structure.h"
/* Single-unit E37 envelope view. All tensor descriptors and capacities are
 * host metadata; all pointed-to data, including counts, is device-resident.
 * Caller owns tensor and workspace lifetime through stream completion. */
enum {AR_CST,AR_CC,AR_NODES,AR_VALID,AR_DESC,AR_STRUCTURAL,AR_NODEPTR,AR_TERMS,AR_SPELL,AR_SOURCE,AR_SPANS,AR_TC,AR_FIELDS};
typedef struct {ResidentTensorLeaf field[AR_FIELDS];} PreparationEnvelope;
/* Optional token count: rank-zero descriptor with data=NULL requests default.
 * tc_default and status are disjoint caller-owned device scalars. Result
 * borrows all source data except optional default count. Nonzero device
 * status rejects the view; topology/sibling checks remain in E3 structure. */
int prepare_analysis_envelope(const E2Runtime*,uintptr_t,const PreparationEnvelope*,size_t,size_t,E2I*tc_default,unsigned*status,PreparationEnvelope*);
/* Optional single-unit bounded structural stage; consume status from the envelope
 * without a host read. Caller releases structure with release_syntax_structure. */
int prepare_bounded_analysis(const E2Runtime*,uintptr_t,const PreparationEnvelope*,size_t,size_t,E2I*,unsigned*,PreparationEnvelope*,SyntaxStructure*);
/* Six disjoint N-element int64 buffers: degree, sole, parent[2], seed[2].
 * Status bits: 1 invalid input, 2 residual (insufficient rounds). The result
 * is a borrowed pointer into workspace. No CPU tensor reads or sync. */
typedef struct {E2I *degree,*sole,*parent[2],*seed[2];unsigned*status;} DependencyClosure;
int build_dependency_closure(const E2Runtime*,E2I N,E2I E,const E2I*seed,const E2I*src,const E2I*dst,const E2I*gate,int rounds,DependencyClosure*,const E2I**out);
#endif
