// Load PTX with driver JIT diagnostics for qualification probes.
#pragma once
#include <cuda.h>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <cstdint>

static CUresult load_ptx_with_log(CUmodule *module, const char *path, int optimization = -1) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        std::fprintf(stderr, "Cannot open PTX: %s\n", path);
        return CUDA_ERROR_FILE_NOT_FOUND;
    }
    std::string ptx((std::istreambuf_iterator<char>(input)),
                    std::istreambuf_iterator<char>());
    char error[16384] = {}, info[16384] = {};
    CUjit_option options[] = {CU_JIT_ERROR_LOG_BUFFER, CU_JIT_ERROR_LOG_BUFFER_SIZE_BYTES,
                              CU_JIT_INFO_LOG_BUFFER, CU_JIT_INFO_LOG_BUFFER_SIZE_BYTES,
                              CU_JIT_OPTIMIZATION_LEVEL};
    void *values[] = {error, reinterpret_cast<void *>(static_cast<uintptr_t>(sizeof(error))),
                      info, reinterpret_cast<void *>(static_cast<uintptr_t>(sizeof(info))),
                      reinterpret_cast<void *>(static_cast<uintptr_t>(optimization < 0 ? 0 : optimization))};
    CUresult result = cuModuleLoadDataEx(module, ptx.c_str(), optimization < 0 ? 4 : 5, options, values);
    error[sizeof(error)-1] = info[sizeof(info)-1] = 0;
    if (error[0]) std::fprintf(stderr, "PTX JIT error log:\n%s\n", error);
    if (info[0]) std::fprintf(stderr, "PTX JIT info log:\n%s\n", info);
    return result;
}
