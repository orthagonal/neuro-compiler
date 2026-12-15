#ifndef NCC_E17AR_ADAPTERS_H
#define NCC_E17AR_ADAPTERS_H
#include "compiler/middleend/native_e17ap/arena.h"
#include "legacy/e17_history/native_e3/semantic_structure.h"
/* Single-unit E37 envelope view. All tensor descriptors and capacities are
 * host metadata; all pointed-to data, including counts, is device-resident.
 * Caller owns tensor and workspace lifetime through stream completion. */
enum {AR_CST,AR_CC,AR_NODES,AR_VALID,AR_DESC,AR_STRUCTURAL,AR_NODEPTR,AR_TERMS,AR_SPELL,AR_SOURCE,AR_SPANS,AR_TC,AR_FIELDS};
typedef struct {E17APLeaf field[AR_FIELDS];} E17AREnvelope;
/* Optional token count: rank-zero descriptor with data=NULL requests default.
 * tc_default and status are disjoint caller-owned device scalars. Result
 * borrows all source data except optional default count. Nonzero device
 * status rejects the view; topology/sibling checks remain in E3 structure. */
int e17ar_envelope(const E2Runtime*,uintptr_t,const E17AREnvelope*,size_t,size_t,E2I*tc_default,unsigned*status,E17AREnvelope*);
/* Optional single-unit bounded structural stage; consume status from the envelope
 * without a host read. Caller releases structure with e3_structure_release. */
int e17ar_prepare_bounded(const E2Runtime*,uintptr_t,const E17AREnvelope*,size_t,size_t,E2I*,unsigned*,E17AREnvelope*,E3Structure*);
/* Six disjoint N-element int64 buffers: degree, sole, parent[2], seed[2].
 * Status bits: 1 invalid input, 2 residual (insufficient rounds). The result
 * is a borrowed pointer into workspace. No CPU tensor reads or sync. */
typedef struct {E2I *degree,*sole,*parent[2],*seed[2];unsigned*status;} E17ARClosure;
int e17ar_chain(const E2Runtime*,E2I N,E2I E,const E2I*seed,const E2I*src,const E2I*dst,const E2I*gate,int rounds,E17ARClosure*,const E2I**out);
#endif
