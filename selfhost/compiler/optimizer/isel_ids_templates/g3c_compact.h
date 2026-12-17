#ifndef NCC_G3C_COMPACT_H
#define NCC_G3C_COMPACT_H
int ncc_g3c_keep_cuda(long long rows, const void *count,
                      const void *headers, void *keep);
int ncc_g3c_snapshot_tombstones_cuda(long long rows, const void *count,
                                     const void *headers, void *old_tombstone);
int ncc_g3c_keep_preserve_cuda(long long rows, const void *count,
                               const void *old_tombstone,
                               const void *headers, void *keep);
#endif
