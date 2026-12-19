#ifndef NCC_E17AU_SOURCE_H
#define NCC_E17AU_SOURCE_H
#include "resident.h"
#include "compiler/middleend/masks_prepare_plan/plan.h"
/* Native source -> ResidentSSA. All source/grammar/immutable inputs are device
 * pointers; capacities are host metadata. No ISEL invocation. Returned packet
 * owns frontend, Plan, packed metadata and finalized SSA lifetimes; source
 * storage and immutable inputs remain borrowed. B=1, preprocessed C. */
typedef struct E17AUSource E17AUSource;
int e17au_compile_prepared_source_resident(const E2Runtime*,uintptr_t,const FrontendInput*,const CompilationCapacity*,const E2I*,int,int,int,int,PlannedSourceCompilation*,E17AUSource**);
int e17au_compile_source_resident(const E2Runtime*,uintptr_t,const FrontendInput*,const CompilationCapacity*,const E2I*,int,int,int,int,E17AUSource**);
const ResidentTensorPacket*e17au_source_packet(const E17AUSource*);
/* Exposed for native consumers and differential testing; borrowed views. */
const PlannedSourceCompilation*e17au_source_compilation(const E17AUSource*);
const E2Plan*e17au_source_plan(const E17AUSource*);
const E2FinalSSA*e17au_source_final(const E17AUSource*);
const E2SymbolInput*e17au_source_symbols(const E17AUSource*);
const CompilationCapacity*e17au_source_capacity(const E17AUSource*);
int e17au_source_release(E17AUSource*);
#endif
