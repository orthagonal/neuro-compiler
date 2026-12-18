#ifndef NCC_R20_EP_PACK_H
#define NCC_R20_EP_PACK_H
#include "compiler/optimizer/epilogue_moves_spills/runtime.h"
#ifdef __cplusplus
extern "C" {
#endif
int r20_ep_pack(const E2Runtime*,E2I N,E2I K,const E2I*,const E2I*,E2I*);
#ifdef __cplusplus
}
#endif
#ifdef __CUDACC__
#define EP_INLINE static __host__ __device__ inline
#else
#define EP_INLINE static inline
#endif
/* Inclusive prefix of original return flags; ordered, disjoint destinations. */
EP_INLINE void r20_ep_pack_lane(E2I j,E2I N,E2I K,const E2I*ret,const E2I*prefix,E2I*ids){
 if(j>=0&&j<N&&ret[j]==1&&prefix[N-1]<=K&&prefix[j]>0&&prefix[j]<=K)ids[prefix[j]-1]=j;
}
#undef EP_INLINE
#endif
