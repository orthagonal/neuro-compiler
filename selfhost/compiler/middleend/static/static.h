#ifndef NCC_E17AI_STATIC_H
#define NCC_E17AI_STATIC_H
#include "compiler/middleend/static_2/static.h"
#include "compiler/middleend/seed_size_step/analysis.h"
/* counts: original B*2 counts, then B relocation counts, then B*N*2 relocation rows. */
int e17ai_static(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Literals*,const E4Types*,const E17ABAnalysis*,const E2I*,E2I,E17RStatic*);
#endif
