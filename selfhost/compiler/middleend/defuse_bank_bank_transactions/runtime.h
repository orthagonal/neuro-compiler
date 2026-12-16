#ifndef NCC_E17BC_RUNTIME_H
#define NCC_E17BC_RUNTIME_H
#include "compiler/middleend/features_counts_length/runtime.h"
/* Proposal-only adapter to original R11 def-use model. Caller supplies
 * prepacked unique definitions (E13 bank ABI), distinct candidate pairs per
 * destination, original MIR text windows, and optionally independently
 * proven per-pair certificates. All arrays device-resident. */
typedef struct {E17AYNet locator,selector;const E2I*bank;} E17BCAssets;
typedef struct {E2I B,V,Q,N,L;const E2I *count,*length,*metadata,*dst,*definitions,*pairs,*proof;const unsigned char*raw;} E17BCInput;
typedef struct {E17AYResult neural;E2I *pair_ids,*bindings,*selected_sources,*options;} E17BCResult;
int e17bc_defuse_run(const E2Runtime*,const E17BCInput*,const E17BCAssets*,E17BCResult*);
int e17bc_release(const E2Runtime*,E17BCResult*);
#endif
