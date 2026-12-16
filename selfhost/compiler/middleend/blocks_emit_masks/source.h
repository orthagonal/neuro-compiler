#ifndef NCC_E17D_SOURCE_H
#define NCC_E17D_SOURCE_H
#include "structured.h"
#include "compiler/middleend/native_e6/runtime.h"
/* Bounds are selected by caller before compilation. B=1, preprocessed scalar
 * source only. No host query of logical Plan counts or symbol names. */
typedef struct {E2I K,F,V,E,G,LC,P,O,N,M,TEXT,OBJ,L;} E17DCapacity;
typedef struct {E2Compilation compiled;E2Result symbols;E17Frontend front;E17BLayout layout;E17BSignatures signatures;E17CExpressions expressions;E17CPlan plan;int completed;} E17DCompilation;
int e17d_prepare_source(const E2Runtime*,const E17Input*,const E17DCapacity*,E17DCompilation*,E2Plan*,E2SymbolInput*);
int e17d_compile_source(const E2Runtime*,const E17Input*,const E17DCapacity*,const E6Assets*,E17DCompilation*);
int e17d_compile_release(const E2Runtime*,E17DCompilation*);
#endif
