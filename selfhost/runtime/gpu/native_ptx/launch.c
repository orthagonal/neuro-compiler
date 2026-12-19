/* Asynchronous default-stream launches for native-emitted device kernels. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cuda.h>
#include <cuda_runtime_api.h>
#include <stdlib.h>
#include <string.h>
#include "native_batch_ptx.h"
#include "g15_ptx.h"
#include "b15b_ptx.h"
#include "address_ptx.h"
#include "packed_ptx.h"
#include <stdio.h>
#include <stdint.h>

typedef struct Function {
    const char *name;
    CUfunction handle;
    struct Function *next;
} Function;
typedef struct ContextModule {
    unsigned long long id;
    CUmodule modules[5];
    Function *functions;
    struct ContextModule *next;
} ContextModule;
static SRWLOCK lock = SRWLOCK_INIT;
static ContextModule *contexts;

/* Each entry belongs to exactly one independently emitted PTX module. */
static int module_index(const char *name) {
    if (!strcmp(name, "ncc_native_g15_infer")) return 1;
    if (!strcmp(name, "ncc_native_g15b_infer") ||
        !strcmp(name, "ncc_native_g15b_imm_infer")) return 2;
    if (!strcmp(name, "ncc_native_ncc_g4b16c_kernel")) return 3;
    if (!strcmp(name, "ncc_native_packed_features")) return 4;
    return 0;
}
static const unsigned char *module_data(int index) {
    switch (index) {
    case 1: return ncc_g15_ptx;
    case 2: return ncc_b15b_ptx;
    case 3: return ncc_address_ptx;
    case 4: return ncc_packed_ptx;
    default: return native_batch_ptx;
    }
}
static CUresult load_module(CUmodule *module, int index) {
    char error[16384] = {0};
    CUjit_option options[] = {CU_JIT_ERROR_LOG_BUFFER, CU_JIT_ERROR_LOG_BUFFER_SIZE_BYTES,
                              CU_JIT_OPTIMIZATION_LEVEL};
    /* Packed features have deeply nested control flow. Keep its JIT compilation
       at level zero to limit compiler resource use on the Windows driver. */
    void *values[] = {error, (void *)(uintptr_t)sizeof(error), (void *)(uintptr_t)0};
    CUresult result = cuModuleLoadDataEx(module, module_data(index), index == 4 ? 3 : 2, options, values);
    error[sizeof(error)-1] = 0;
    if (result != CUDA_SUCCESS && error[0]) fprintf(stderr, "Native PTX JIT: %s\n", error);
    return result;
}

static CUresult get_function(const char *name, CUfunction *out) {
    CUcontext ctx = NULL;
    unsigned long long id = 0;
    CUresult r = cuInit(0);
    if (r != CUDA_SUCCESS) return r;
    r = cuCtxGetCurrent(&ctx);
    if (r != CUDA_SUCCESS) return r;
    if (!ctx) {
        if (cudaFree(NULL) != cudaSuccess) return CUDA_ERROR_INVALID_CONTEXT;
        r = cuCtxGetCurrent(&ctx);
        if (r != CUDA_SUCCESS || !ctx) return CUDA_ERROR_INVALID_CONTEXT;
    }
    r = cuCtxGetId(ctx, &id);
    if (r != CUDA_SUCCESS) return r;
    AcquireSRWLockExclusive(&lock);
    ContextModule *m = contexts;
    while (m && m->id != id) m = m->next;
    if (!m) {
        m = (ContextModule *)calloc(1, sizeof(*m));
        if (!m) { r = CUDA_ERROR_OUT_OF_MEMORY; goto done; }
        m->id = id;
        m->next = contexts;
        contexts = m;
    }
    for (Function *f = m->functions; f; f = f->next) {
        if (!strcmp(f->name, name)) { *out = f->handle; goto done; }
    }
    int index = module_index(name);
    if (!m->modules[index]) {
        r = load_module(&m->modules[index], index);
        if (r != CUDA_SUCCESS) goto done;
    }
    Function *f = (Function *)calloc(1, sizeof(*f));
    if (!f) { r = CUDA_ERROR_OUT_OF_MEMORY; goto done; }
    r = cuModuleGetFunction(&f->handle, m->modules[index], name);
    if (r != CUDA_SUCCESS) { free(f); goto done; }
    // Names are string literals in generated wrappers.
    f->name = name;
    f->next = m->functions;
    m->functions = f;
    *out = f->handle;
done:
    ReleaseSRWLockExclusive(&lock);
    return r;
}

int ncc_native_launch(const char *name, unsigned grid, unsigned block, void **args) {
    CUfunction fn = NULL;
    CUresult r = get_function(name, &fn);
    if (r != CUDA_SUCCESS) return (int)r;
    return (int)cuLaunchKernel(fn, grid, 1, 1, block, 1, 1, 0, NULL, args, NULL);
}
