#ifndef NCC_E17AP_ARENA_H
#define NCC_E17AP_ARENA_H
#include <stdint.h>
#include "compiler/shared/device_abi/pipeline.h"
/* E19 ResidentBatchArena: host-visible descriptors only. Tensor pointers are
 * opaque device addresses. JSON Pointer paths encode recursive metadata keys
 * without ambiguity (~0 for '~', ~1 for '/'). Rank cap is explicit. */
#define E17AP_MAX_RANK 8
#define E17AP_VERSION "ResidentSSA v1"
#define E17AP_LAYOUT "legacy-b3-padded-32-v1"
typedef enum {E17AP_I8=1,E17AP_I16,E17AP_I32,E17AP_I64,E17AP_U8,E17AP_U16,E17AP_U32,E17AP_U64,E17AP_F16,E17AP_BF16,E17AP_F32,E17AP_F64,E17AP_C64,E17AP_C128,E17AP_BOOL} ResidentDataType;
typedef struct {
 const char *path; void *data; const void *storage_base; size_t storage_bytes;
 uintptr_t device; unsigned dtype,rank,contiguous; size_t dim[E17AP_MAX_RANK];
} ResidentTensorLeaf;
typedef struct {
 const char *version,*layout; uintptr_t device; size_t leaf_count; const ResidentTensorLeaf *leaves;
} ResidentTensorPacket;
typedef struct DeviceBatchArena DeviceBatchArena;
/* Explicit current-stream cookie must match between create/load. Caller orders
 * producer and consumer work and preserves device storage until copies finish.
 * No allocation or synchronization in load. batch==0 selects template count. */
int create_resident_batch_arena(const E2Runtime*,uintptr_t stream,const ResidentTensorPacket*,size_t template_count,size_t batch,DeviceBatchArena**);
int load_resident_batch_arena(DeviceBatchArena*,uintptr_t stream,const ResidentTensorPacket*,size_t count,const ResidentTensorPacket** borrowed);
size_t resident_batch_arena_bytes(const DeviceBatchArena*);
/* Only returns a view after a successful load. Invalid after enqueue failure;
 * previously borrowed descriptors must not be used until a new successful load. */
const ResidentTensorPacket* resident_batch_arena_view(const DeviceBatchArena*);
int destroy_resident_batch_arena(DeviceBatchArena*);
#endif
