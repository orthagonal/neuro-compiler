#ifndef NCC_E17AQ_PACKET_H
#define NCC_E17AQ_PACKET_H
#include "compiler/middleend/arena/arena.h"
/* Unbatched Plan/SSA/source leaves use absolute paths relative to each map.
 * Explicit symbols and types are already batched, as in resident_ssa.describe.
 * An explicit empty map is {0,NULL}; a NULL map selects defaults. All source
 * tensor storage is borrowed; only the status word is allocated on device. */
typedef struct {size_t count;const ResidentTensorLeaf *leaves;} StatusPacketMap;
typedef struct StatusPacketView StatusPacketView;
int create_status_packet_view(const E2Runtime*,uintptr_t device,const StatusPacketMap *plan,const StatusPacketMap *ssa,const StatusPacketMap *source,const StatusPacketMap *symbols,const StatusPacketMap *types,StatusPacketView **out);
const ResidentTensorPacket *e17aq_packet(const StatusPacketView*);
/* Caller must ensure queued operations have finished using the view's storage. */
int destroy_status_packet_view(StatusPacketView*);
/* Native producer status words: failure returns status bits 1/2 without
 * inspecting uninitialized SSA output. Accepted packets retain the v1 ABI. */
int e17aq_describe_native(const E2Runtime*,uintptr_t,const StatusPacketMap*,const StatusPacketMap*,const StatusPacketMap*,const StatusPacketMap*,const StatusPacketMap*,StatusPacketView**,const unsigned*,const unsigned*);
#endif
