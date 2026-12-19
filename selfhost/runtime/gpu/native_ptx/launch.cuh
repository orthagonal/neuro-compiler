#ifndef NCC_NATIVE_PTX_LAUNCH_CUH
#define NCC_NATIVE_PTX_LAUNCH_CUH
#ifdef __cplusplus
extern "C" {
#endif
int ncc_native_launch(const char *name, unsigned grid, unsigned block, void **args);
#ifdef __cplusplus
}
#include "native_launch_wrappers.cuh"
#include "neural_wrappers.cuh"
// R20 feature extraction uses the same by-value SSA ABI as the original launch.
template<typename S>
inline int ncc_launch_packed_features(unsigned grid,unsigned block,S s,
    const long long *list,int off,int n,float *x,int *valid) {
    void *args[]={(void*)&s.B,(void*)&s.C,(void*)&s.E,(void*)&s.F,
        (void*)&s.counts,(void*)&s.rows,(void*)&s.args,(void*)&s.targets,
        (void*)&s.mem,(void*)&s.call,(void*)&s.order,(void*)&s.live,
        (void*)&s.producer,(void*)&list,(void*)&off,(void*)&n,(void*)&x,(void*)&valid};
    return ncc_native_launch("ncc_native_packed_features",grid,block,args);
}
// All extracted call sites return int on launch failure.
#define NCC_NATIVE_LAUNCH(name, grid, block, ...) do { \
    int ncc_launch_status_ = ncc_launch_##name((unsigned)(grid), (unsigned)(block), __VA_ARGS__); \
    if (ncc_launch_status_) return ncc_launch_status_; \
} while (0)
#endif
#endif
