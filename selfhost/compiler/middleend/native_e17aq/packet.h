#ifndef NCC_E17AQ_PACKET_H
#define NCC_E17AQ_PACKET_H
#include "compiler/middleend/native_e17ap/arena.h"
/* Unbatched Plan/SSA/source leaves use absolute paths relative to each map.
 * Explicit symbols and types are already batched, as in resident_ssa.describe.
 * An explicit empty map is {0,NULL}; a NULL map selects defaults. All source
 * tensor storage is borrowed; only the status word is allocated on device. */
typedef struct {size_t count;const E17APLeaf *leaves;} E17AQMap;
typedef struct E17AQView E17AQView;
int e17aq_describe(const E2Runtime*,uintptr_t device,const E17AQMap *plan,const E17AQMap *ssa,const E17AQMap *source,const E17AQMap *symbols,const E17AQMap *types,E17AQView **out);
const E17APPacket *e17aq_packet(const E17AQView*);
/* Caller must ensure queued operations have finished using the view's storage. */
int e17aq_destroy(E17AQView*);
/* Native producer status words: failure returns status bits 1/2 without
 * inspecting uninitialized SSA output. Accepted packets retain the v1 ABI. */
int e17aq_describe_native(const E2Runtime*,uintptr_t,const E17AQMap*,const E17AQMap*,const E17AQMap*,const E17AQMap*,const E17AQMap*,E17AQView**,const unsigned*,const unsigned*);
#endif
