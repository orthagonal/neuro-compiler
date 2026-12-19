#ifndef NCC_E17AU_RESIDENT_H
#define NCC_E17AU_RESIDENT_H
#include "compiler/middleend/status_packet/packet.h"
/* Native equivalent of the finalize/describe part of compile_resident.
 * Inputs are single-unit device Plan, device Plan status, and explicit
 * already-batched metadata. Plan and metadata storage must outlive the view.
 * No host reads or copies of compiler data. */
typedef struct E17AUResident E17AUResident;
int e17au_finalize_packet(const E2Runtime*,uintptr_t,const E2Plan*,const unsigned*,const StatusPacketMap*,const StatusPacketMap*,int,int,int,int,E17AUResident**);
const E2FinalSSA*e17au_final(const E17AUResident*);
const ResidentTensorPacket*e17au_packet(const E17AUResident*);
/* Release only after all consumer launches have completed; existing SSA
 * release also synchronizes. */
int e17au_release(E17AUResident*);
#endif
