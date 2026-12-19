/* CUDA driver launches for the native-emitted compaction module.
 * The public C ABI and device synchronization match g3c_compact.cu. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cuda.h>
#include <cuda_runtime_api.h>
#include <stdint.h>
#include <stdlib.h>
#include "../g3c_compact.h"
#include "compiler/optimizer/epilogue_moves_spills/ep_pack.h"
#include "compact_ptx.h"

typedef struct Module {
    unsigned long long context_id;
    CUfunction keep, snapshot, preserve, ep_pack;
    CUmodule module;
    struct Module *next;
} Module;

/* Modules belong to their CUDA contexts. The driver releases them when the
 * context is destroyed. Context IDs prevent reuse after a context reset. */
static SRWLOCK module_lock = SRWLOCK_INIT;
static Module *modules;

static CUresult get_module(Module **out) {
    CUcontext ctx = NULL;
    unsigned long long id = 0;
    CUresult r = cuInit(0);
    if (r != CUDA_SUCCESS) return r;
    r = cuCtxGetCurrent(&ctx);
    if (r != CUDA_SUCCESS) return r;
    if (!ctx) {
        cudaError_t e = cudaFree(NULL);
        if (e != cudaSuccess) return CUDA_ERROR_INVALID_CONTEXT;
        r = cuCtxGetCurrent(&ctx);
        if (r != CUDA_SUCCESS || !ctx) return CUDA_ERROR_INVALID_CONTEXT;
    }
    r = cuCtxGetId(ctx, &id);
    if (r != CUDA_SUCCESS) return r;
    AcquireSRWLockExclusive(&module_lock);
    for (Module *m = modules; m; m = m->next) {
        if (m->context_id == id) {
            *out = m;
            ReleaseSRWLockExclusive(&module_lock);
            return CUDA_SUCCESS;
        }
    }
    Module *m = (Module *)calloc(1, sizeof(*m));
    if (!m) {
        ReleaseSRWLockExclusive(&module_lock);
        return CUDA_ERROR_OUT_OF_MEMORY;
    }
    r = cuModuleLoadData(&m->module, compact_ptx);
    if (r == CUDA_SUCCESS) r = cuModuleGetFunction(&m->keep, m->module, "ncc_g3c_keep_kernel");
    if (r == CUDA_SUCCESS) r = cuModuleGetFunction(&m->snapshot, m->module, "ncc_g3c_snapshot_kernel");
    if (r == CUDA_SUCCESS) r = cuModuleGetFunction(&m->preserve, m->module, "ncc_g3c_preserve_kernel");
    if (r == CUDA_SUCCESS) r = cuModuleGetFunction(&m->ep_pack, m->module, "ncc_r20_ep_pack_kernel");
    if (r == CUDA_SUCCESS) {
        m->context_id = id;
        m->next = modules;
        modules = m;
        *out = m;
    } else {
        if (m->module) cuModuleUnload(m->module);
        free(m);
    }
    ReleaseSRWLockExclusive(&module_lock);
    return r;
}

static int launch(long long rows, const void *count, const void *old,
                  const void *headers, void *output, int kind) {
    if (rows < 1 || rows > 4000000 || !count || !headers || !output ||
        (kind == 2 && !old)) return 1;
    Module *m = NULL;
    CUresult r = get_module(&m);
    if (r != CUDA_SUCCESS) return (int)r;
    CUdeviceptr c = (CUdeviceptr)(uintptr_t)count;
    CUdeviceptr h = (CUdeviceptr)(uintptr_t)headers;
    CUdeviceptr o = (CUdeviceptr)(uintptr_t)old;
    CUdeviceptr dst = (CUdeviceptr)(uintptr_t)output;
    void *standard[] = { &rows, &c, &h, &dst };
    void *preserve[] = { &rows, &c, &o, &h, &dst };
    CUfunction fn = kind == 0 ? m->keep : kind == 1 ? m->snapshot : m->preserve;
    r = cuLaunchKernel(fn, (unsigned)((rows + 255) / 256), 1, 1,
                       256, 1, 1, 0, NULL, kind == 2 ? preserve : standard, NULL);
    if (r == CUDA_SUCCESS) r = cuCtxSynchronize();
    return (int)r;
}

int ncc_g3c_keep_cuda(long long rows, const void *count, const void *headers, void *keep) {
    return launch(rows, count, NULL, headers, keep, 0);
}
int ncc_g3c_snapshot_tombstones_cuda(long long rows, const void *count,
                                    const void *headers, void *old) {
    return launch(rows, count, NULL, headers, old, 1);
}
int ncc_g3c_keep_preserve_cuda(long long rows, const void *count, const void *old,
                               const void *headers, void *keep) {
    return launch(rows, count, old, headers, keep, 2);
}

/* Preserve the runtime's pre-launch synchronization and ordered prefix ABI. */
int r20_ep_pack(const E2Runtime *rt, E2I n, E2I k, const E2I *ret,
                const E2I *prefix, E2I *ids) {
    if (!rt || !rt->sync || n < 1 || n > 2000000 || k < 1 || k > n ||
        !ret || !prefix || !ids) return 1;
    int status = rt->sync(rt->user);
    if (status) return status;
    Module *m = NULL;
    CUresult r = get_module(&m);
    if (r != CUDA_SUCCESS) return (int)r;
    CUdeviceptr a = (CUdeviceptr)(uintptr_t)ret;
    CUdeviceptr b = (CUdeviceptr)(uintptr_t)prefix;
    CUdeviceptr c = (CUdeviceptr)(uintptr_t)ids;
    void *args[] = { &n, &k, &a, &b, &c };
    r = cuLaunchKernel(m->ep_pack, (unsigned)((n + 127) / 128), 1, 1,
                       128, 1, 1, 0, NULL, args, NULL);
    if (r == CUDA_SUCCESS) r = cuCtxSynchronize();
    return (int)r;
}
