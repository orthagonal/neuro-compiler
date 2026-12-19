#ifndef NCC_E17BU_RUNTIME_H
#define NCC_E17BU_RUNTIME_H
#include "compiler/middleend/arena/arena.h"
#include "layout.h"
/* Exact original fixed-loop source packet. Mutable private device storage only.
 * Asset is immutable exported fixed.bin, verified/uploaded by caller. good[B],
 * binding[72,6] and optional pred[2560] are device addresses. A shape mismatch
 * abstains, setting good=0. On error discard the private packet. The separate
 * original post-ISEL fusion stage is not implied by this function. */
int rewrite_fixed_loop_packet(const E2Runtime*,ResidentTensorPacket*,const unsigned char*,size_t,E2I*,E2I*,E2I*);
int fuse_fixed_loop_instructions(const E2Runtime*,const E2SSA*,E2Result*,const E2I*,const E2I*,E2I*);
#endif
