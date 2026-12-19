// Device-only source for the native PTX target. The host launch ABI is in
// compact_driver.c. No CUDA runtime headers or C++ host code belong here.
__global__ void ncc_g3c_keep_kernel(long long rows, const long long *count,
                                   const long long *headers, long long *keep) {
    long long j = (long long)blockIdx.x * (long long)blockDim.x + (long long)threadIdx.x;
    if (j < rows) keep[j] = (j < count[0] && headers[16 * j] != 2) ? 1 : 0;
}
__global__ void ncc_g3c_snapshot_kernel(long long rows, const long long *count,
                                      const long long *headers, long long *old) {
    long long j = (long long)blockIdx.x * (long long)blockDim.x + (long long)threadIdx.x;
    if (j < rows) old[j] = (j < count[0] && headers[16 * j] == 2) ? 1 : 0;
}
__global__ void ncc_g3c_preserve_kernel(long long rows, const long long *count,
                                      const long long *old, const long long *headers,
                                      long long *keep) {
    long long j = (long long)blockIdx.x * (long long)blockDim.x + (long long)threadIdx.x;
    if (j < rows) keep[j] = (j < count[0] && (old[j] || headers[16 * j] != 2)) ? 1 : 0;
}
__global__ void ncc_r20_ep_pack_kernel(long long n, long long k, const long long *ret,
                                      const long long *prefix, long long *ids) {
    long long j = (long long)blockIdx.x * (long long)blockDim.x + (long long)threadIdx.x;
    if (j >= 0 && j < n && ret[j] == 1 && prefix[n - 1] <= k &&
        prefix[j] > 0 && prefix[j] <= k)
        ids[prefix[j] - 1] = j;
}
