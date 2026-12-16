#ifndef NCC_E17V_SOURCE_H
#define NCC_E17V_SOURCE_H
#include "combined.h"
#include "compiler/middleend/blocks_emit_masks/source.h"
#include "compiler/middleend/native_e6/runtime.h"
/* Bounds are selected by caller before compilation. B=1, preprocessed bounded
 * source only. No host query of logical Plan counts or symbol names. */

typedef struct {E2Compilation compiled;E2Result symbols;E17Frontend front;E17BLayout layout;E17BSignatures signatures;E17EMembers members;E17EExpressions expressions;E17CPlan plan;E17RStatic static_data;int completed;} E17VCompilation;
int e17v_prepare_source(const E2Runtime*,const E17Input*,const E17DCapacity*,E17VCompilation*,E2Plan*,E2SymbolInput*);
int e17v_compile_source(const E2Runtime*,const E17Input*,const E17DCapacity*,const E6Assets*,E17VCompilation*);
int e17v_compile_release(const E2Runtime*,E17VCompilation*);
#endif
