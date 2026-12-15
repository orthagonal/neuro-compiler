#ifndef NCC_K5_QUEUE_CURSOR_H
#define NCC_K5_QUEUE_CURSOR_H
/* C17 queue-control logic, shared with CPU qualification. CUDA only adds the
 * conditional handle update to this ordinary integer operation. */
#ifdef __CUDACC__
#define K5_DEVICE __host__ __device__
#else
#define K5_DEVICE
#endif
static K5_DEVICE inline unsigned k5_queue_step(long long *cursor, long long count,
    long long capacity, long long tile, int advance){
    if (capacity < 0 || tile < 1 || count < 0 || count > capacity) { *cursor=0; return 0; }
    long long pos = advance ? *cursor : 0;
    if (advance) { if (pos < 0 || pos >= count) return 0; pos += tile; }
    *cursor = pos;
    return (unsigned)(pos < count);
}
#undef K5_DEVICE
#endif
