#ifndef NCC_E17AD_PLAN_H
#define NCC_E17AD_PLAN_H
#include "compiler/middleend/control/control.h"
#include "compiler/middleend/initializer_masks_combined/source.h"
/* Native source analysis plus bounded Plan with literal and assertion events. */
typedef struct {E2Compilation compiled;E2Result symbols;E17Frontend front;E17ABAnalysis analysis;E17ACControl control;E17CPlan plan;E17RStatic static_data;E17EExpressions expressions;E2I*semantic;int completed;} E17ADCompilation;
/* Workspace reservation uses only the input byte capacity, never a host read of device counts. */
static inline E2I e17ad_static_capacity(E2I source_bytes){E2I cap=4096;while(cap<source_bytes&&cap<2097152)cap*=2;return cap;}
int e17ad_front_plan(const E2Runtime*,const E17Input*,const E2I*,E17ADCompilation*);
int e17ad_finish_source(const E2Runtime*,const E17Input*,const E17DCapacity*,E17ADCompilation*,E2Plan*,E2SymbolInput*);
int e17ad_prepare_source(const E2Runtime*,const E17Input*,const E17DCapacity*,const E2I*,E17ADCompilation*,E2Plan*,E2SymbolInput*);
int e17ad_compile_source(const E2Runtime*,const E17Input*,const E17DCapacity*,const E6Assets*,const E2I*,E17ADCompilation*);
int e17ad_release(const E2Runtime*,E17ADCompilation*);
#endif
