__global__ void ncc_copy_example(const unsigned *src, unsigned *dst) {
    unsigned i = threadIdx.x;
    dst[i] = src[i];
}
