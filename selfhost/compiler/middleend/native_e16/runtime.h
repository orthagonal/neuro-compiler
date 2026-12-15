#ifndef NCC_E16_CUDA_H
#define NCC_E16_CUDA_H
#include "legacy/e17_history/native_e2/pipeline.h"
typedef struct E16Cuda E16Cuda;
typedef struct {unsigned long long allocations,allocated_bytes,releases,d2d_calls,d2d_bytes,syncs,lookup_probes,cache_misses,launches,h2d_calls,h2d_bytes,d2h_calls,d2h_bytes,driver_allocations,driver_releases,pool_hits,pool_cached_bytes,graph_captures,graph_replays,graph_kernel_replays;} E16Stats;
int e16_cuda_enable_graphs(E16Cuda*);
int e16_graph_enabled(const E2Runtime*);
int e16_graph_begin(const E2Runtime*);
int e16_graph_end(const E2Runtime*,void**);
int e16_graph_abort(const E2Runtime*);
int e16_graph_replay(const E2Runtime*,void*);
int e16_graph_destroy(const E2Runtime*,void*);
int e16_cuda_enable_pool(E16Cuda*,size_t bytes);
int e16_cuda_stats(E16Cuda*,E16Stats*,int reset);
/* Shared ordered default stream across all converted stages. device=-1 borrows
 * an existing context; >=0 creates an owned context only if none is current.
 * All module paths must be original emitted PTX. No CPU fallback. */
int e16_cuda_open(E16Cuda**,const char*const*,size_t,const char*,int device);
const E2Runtime* e16_cuda_runtime(E16Cuda*);
int e16_cuda_upload(E16Cuda*,void*,const void*,size_t);
int e16_cuda_download(E16Cuda*,void*,const void*,size_t);
int e16_cuda_resolve(E16Cuda*,const char*);
int e16_cuda_enable_agendas(E16Cuda*);
int e16_cuda_enable_chain_ssa(E16Cuda*);
/* Independent stream-affine producer lanes; the batch must remain alive
 * until all output consumers complete. Borrowed lanes remain cached in
 * the owned context; count is 1..8. Cannot combine with graph replay yet. */
int e16_cuda_enable_batch_lanes(E16Cuda*,unsigned count);
int e16_batch_begin(const E2Runtime*,size_t,const E2Runtime**);
int e16_batch_wait(const E2Runtime*);
void e16_batch_end(const E2Runtime*,int failed);
int e16_cuda_close(E16Cuda*);
/* GPU conditional queue: records one fixed tile; no host queue reads. */
int e16_cuda_queue_loop(const E2Runtime*,E2I*,const E2I*,E2I,E2I,int(*)(const E2Runtime*,void*),void*);
#endif
