// CUDA-only graph-control ABI shim. No compiler optimization or graph data
// processing takes place on the CPU. All other kernels remain C17-derived PTX.
#include <cuda_runtime.h>
#include "queue_cursor.h"
extern "C" __global__ void ncc_k5_queue_gate(cudaGraphConditionalHandle handle,
    long long* cursor, const long long* stats, long long capacity,
    long long tile, int advance) {
  if (blockIdx.x || threadIdx.x) return;
  cudaGraphSetConditional(handle, k5_queue_step(cursor, stats[0], capacity, tile, advance));
}
