#ifndef NCC_E17AV_BATCH_H
#define NCC_E17AV_BATCH_H
#include "compiler/middleend/metadata_status_resident/source.h"
/* Independent B=1 source producers staged into one ResidentSSA arena.
 * Inputs/immutable assets remain borrowed until release. By default launches use
 * the caller's ordered runtime stream. The optional E16 lane lease uses
 * independent producer streams fenced before arena copies; stream is the
 * consumer stream's identity cookie.
 * Source rejection is represented by the existing per-unit device status;
 * a successful host return does not imply valid compilation. */
typedef struct E17AVBatch E17AVBatch;
int e17av_compile_prepared_batch(const E2Runtime*,uintptr_t,uintptr_t,const FrontendInput*,const CompilationCapacity*,size_t,const E2I*,int,int,int,int,PlannedSourceCompilation*,E17AVBatch**);
int e17av_compile_batch(const E2Runtime*,uintptr_t device,uintptr_t stream,
 const FrontendInput*,const CompilationCapacity*,size_t count,const E2I*power,
 int reach_rounds,int undef_rounds,int live_rounds,int packed,E17AVBatch**);
const ResidentTensorPacket*e17av_batch_packet(const E17AVBatch*);
size_t e17av_batch_count(const E17AVBatch*);
size_t e17av_batch_bytes(const E17AVBatch*);
const E17AUSource*e17av_batch_source(const E17AVBatch*,size_t);
const E2Runtime*e17av_batch_runtime(const E17AVBatch*);
int e17av_batch_release(E17AVBatch*);
#endif
