#ifndef R20_CFG_H
#define R20_CFG_H
#include "legacy/e17_history/native_e2/pipeline.h"
/* Research ABI only. One proposal per unit. No executable bank IDs or
 * production launch registration. Input is an already validated E2SSA.
 * The certificate is a fixture input, NOT a production legality proof. */
#define R20G_N 1024
#define R20G_K 256
#define R20G_G 1024
#define R20G_P 2048
#define R20G_E 1024
typedef struct {
 E2I ok,site,caller,callee,split,cont,entry,n,nl,k,ne,np,ng,retphi,memphi;
 E2I old[R20G_N],clone[R20G_N],block[R20G_K],outmem[R20G_K],rank[R20G_N];
 E2I src[R20G_N],kind[R20G_N],order[R20G_E],edges[R20G_G][2],phi[R20G_P][3];
} R20GPlan;
/* kind: 0 original, 1 clone, 2 return PHI, 3 memory PHI */
#endif
