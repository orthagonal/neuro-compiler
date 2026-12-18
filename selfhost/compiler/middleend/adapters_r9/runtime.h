#ifndef NCC_E15_RUNTIME_H
#define NCC_E15_RUNTIME_H
#include "compiler/middleend/control_flow/runtime.h"
#include "compiler/middleend/inlining_tiles/runtime.h"
typedef struct {const E2I *bank; E14Net locator,selector; int neural; int rounds;} E15Assets;
/* In-place finalized SSA. Only accepted E14 contractions with one predecessor
 * are committed. B=1, K<=63, C<=2048, G/P<=65536. Outside this bound caller
 * must explicitly bypass this optional optimization, not use CPU fallback.
 * History has F*rounds entries, device pointer, -1 means no applied edit. */
int e15_cfg_run(const E2Runtime*,E2FinalSSA*,const E15Assets*,E2I *history);
/* Same learned E6/R19 integrated pipeline, with optional E14 CFG contraction
 * after SSA finalization and before learned SSA/MIR lowering. */
int e15_compile_plan(const E2Runtime*,const E2Runtime*,const E2Runtime*,const E2Plan*,const E2SymbolInput*,E2I,E2I,E2I,E2I,const E6Assets*,const E15Assets*,E2I*,E11Candidates*,E12Inline*,int,E2I,E2Compilation*);
/* Identical E15 pipeline, selecting E37 packed dependencies. */
int e15_compile_plan_packed(const E2Runtime*,const E2Runtime*,const E2Runtime*,const E2Plan*,const E2SymbolInput*,E2I,E2I,E2I,E2I,const E6Assets*,const E15Assets*,E2I*,E11Candidates*,E12Inline*,int,E2I,E2Compilation*);
#endif
