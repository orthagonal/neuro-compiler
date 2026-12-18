#include <cuda_runtime.h>
#include "ep_pack.h"
static __global__ void pack(E2I N,E2I K,const E2I*ret,const E2I*prefix,E2I*ids){
 E2I j=(E2I)blockIdx.x*blockDim.x+threadIdx.x;r20_ep_pack_lane(j,N,K,ret,prefix,ids);
}
extern "C" int r20_ep_pack(const E2Runtime*rt,E2I N,E2I K,const E2I*ret,const E2I*prefix,E2I*ids){
 if(!rt||!rt->sync||N<1||N>2000000||K<1||K>N||!ret||!prefix||!ids)return 1;
 int rc=rt->sync(rt->user);if(rc)return rc;
 pack<<<(unsigned)((N+127)/128),128>>>(N,K,ret,prefix,ids);
 cudaError_t e=cudaGetLastError();if(e!=cudaSuccess)return (int)e;
 return (int)cudaDeviceSynchronize();
}
