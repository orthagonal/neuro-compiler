#ifndef NCC_E16_CUDA_H
#define NCC_E16_CUDA_H
#include "compiler/shared/device_abi/pipeline.h"
typedef struct CudaRuntime CudaRuntime;
typedef struct {unsigned long long allocations,allocated_bytes,releases,d2d_calls,d2d_bytes,syncs,lookup_probes,cache_misses,launches,h2d_calls,h2d_bytes,d2h_calls,d2h_bytes,driver_allocations,driver_releases,pool_hits,pool_cached_bytes,graph_captures,graph_replays,graph_kernel_replays;} CudaRuntimeStats;
int enable_cuda_graphs(CudaRuntime*);
int cuda_graph_enabled(const E2Runtime*);
int begin_cuda_graph(const E2Runtime*);
int end_cuda_graph(const E2Runtime*,void**);
int abort_cuda_graph(const E2Runtime*);
int replay_cuda_graph(const E2Runtime*,void*);
int destroy_cuda_graph(const E2Runtime*,void*);
int enable_cuda_memory_pool(CudaRuntime*,size_t bytes);
int read_cuda_runtime_stats(CudaRuntime*,CudaRuntimeStats*,int reset);
/* Shared ordered default stream across all converted stages. device=-1 borrows
 * an existing context; >=0 creates an owned context only if none is current.
 * All module paths must be original emitted PTX. No CPU fallback. */
int open_cuda_runtime(CudaRuntime**,const char*const*,size_t,const char*,int device);
const E2Runtime* cuda_device_runtime(CudaRuntime*);
int cuda_upload(CudaRuntime*,void*,const void*,size_t);
int cuda_download(CudaRuntime*,void*,const void*,size_t);
int resolve_cuda_kernel(CudaRuntime*,const char*);
int enable_cuda_agendas(CudaRuntime*);
int enable_cuda_ssa_chaining(CudaRuntime*);
/* Independent stream-affine producer lanes; the batch must remain alive
 * until all output consumers complete. Borrowed lanes remain cached in
 * the owned context; count is 1..8. Cannot combine with graph replay yet. */
int enable_cuda_batch_lanes(CudaRuntime*,unsigned count);
int e16_batch_begin(const E2Runtime*,size_t,const E2Runtime**);
int e16_batch_wait(const E2Runtime*);
void e16_batch_end(const E2Runtime*,int failed);
int close_cuda_runtime(CudaRuntime*);
/* GPU conditional queue: records one fixed tile; no host queue reads. */
int run_cuda_queue_loop(const E2Runtime*,E2I*,const E2I*,E2I,E2I,int(*)(const E2Runtime*,void*),void*);
#endif
