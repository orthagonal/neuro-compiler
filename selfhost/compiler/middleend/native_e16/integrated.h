#ifndef NCC_E16_INTEGRATED_H
#define NCC_E16_INTEGRATED_H
#include "runtime.h"
#include "compiler/middleend/native_e15/runtime.h"
#include "compiler/middleend/native_e17/runtime.h"
/* Common runtime, one context and ordered stream. Still accepts a Plan, not
 * source. Other exported research launchers require separate certified ABIs. */
int e16_compile_plan(E16Cuda*,const E2Plan*,const E2SymbolInput*,E2I,E2I,E2I,E2I,const E6Assets*,const E15Assets*,E2I*,E11Candidates*,E12Inline*,int,E2I,E2Compilation*);
#endif
