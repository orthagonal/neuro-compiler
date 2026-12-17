#ifndef R20_CFG_H
#define R20_CFG_H
#include "legacy/e17_history/native_e2/pipeline.h"
/* Research ABI only. One proposal per unit. No executable bank IDs or
 * production launch registration. Input is an already validated E2SSA.
 * The certificate is a fixture input, NOT a production legality proof. */
/* Compile-time research tiers. All kernels and launch TU must use the same tier.
 * Reduction lanes must cover every indexed tensor and be a power of two. */
#ifndef R20G_N
#define R20G_N 1024
#endif
#ifndef R20G_K
#define R20G_K 256
#endif
#ifndef R20G_G
#define R20G_G 1024
#endif
#ifndef R20G_P
#define R20G_P 2048
#endif
#ifndef R20G_E
#define R20G_E 1024
#endif
#if R20G_P < R20G_N || R20G_P < R20G_K || R20G_P < R20G_G || R20G_P < R20G_E || R20G_P < 1 || (R20G_P & (R20G_P-1))
#error Invalid R20G capacity tier
#endif
typedef struct {
 E2I ok,site,caller,callee,split,cont,entry,n,nl,k,ne,np,ng,retphi,memphi;
 E2I old[R20G_N],clone[R20G_N],block[R20G_K],outmem[R20G_K],rank[R20G_N];
 E2I src[R20G_N],kind[R20G_N],order[R20G_E],edges[R20G_G][2],phi[R20G_P][3];
} R20GPlan;
/* kind: 0 original, 1 clone, 2 return PHI, 3 memory PHI */
#endif
