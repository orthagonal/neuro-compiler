#ifndef NCC_PACK_NATIVE_H
#define NCC_PACK_NATIVE_H
#include <stdint.h>
/* A19 fixed-capacity packet assembly from resident lowering lanes. Inputs and
 * output dimensions are in the order used by packing.pack_resident. M=2*N.
 * Output arrays have capacities M*9, M, B+1, T, M, M*4, 2*N*3, B+1. */
int ncc_pack(int n,int b,int t,int role,const int64_t *rows,const int64_t *order,const int64_t *unit,const unsigned char *emit,const unsigned char *ok,const int64_t *reason,const int64_t *target,const int64_t *source,int64_t *nodes,unsigned char *valid,int64_t *node_ptr,int64_t *owners,unsigned char *structural,int64_t *descriptor,int64_t *deferred,int64_t *deferred_ptr);
#endif
