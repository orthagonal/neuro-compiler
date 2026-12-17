#ifndef NCC_G4B16C_CORE_H
#define NCC_G4B16C_CORE_H
int ncc_g4b16c_select_cuda(long long rows, const void *queries,
                           const void *weights, void *choice, void *drop);
int ncc_g4b16c_keep_cuda(long long rows, const void *count,
                         const void *drop, void *keep);
#endif
