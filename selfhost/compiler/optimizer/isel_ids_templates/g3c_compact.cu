#include <cuda_runtime.h>
using I = long long;
__global__ static void ncc_g3c_keep_kernel(I rows, const I *count,
                                           const I *headers, I *keep) {
    I j = (I)blockIdx.x * (I)blockDim.x + (I)threadIdx.x;
    if (j < rows) keep[j] = (j < count[0] && headers[16 * j] != 2) ? 1 : 0;
}
extern "C" int ncc_g3c_keep_cuda(long long rows, const void *count,
                                  const void *headers, void *keep) {
    if (rows < 1 || rows > 4000000 || !count || !headers || !keep) return 1;
    unsigned blocks = (unsigned)((rows + 255) / 256);
    ncc_g3c_keep_kernel<<<blocks, 256>>>(rows, (const I *)count,
                                         (const I *)headers, (I *)keep);
    int e = (int)cudaGetLastError();
    if (e) return e;
    return (int)cudaDeviceSynchronize();
}
__global__ static void ncc_g3c_snapshot_kernel(I rows,const I *count,const I *headers,I *old){I j=(I)blockIdx.x*(I)blockDim.x+(I)threadIdx.x;if(j<rows)old[j]=(j<count[0]&&headers[16*j]==2)?1:0;}
extern "C" int ncc_g3c_snapshot_tombstones_cuda(long long rows,const void *count,const void *headers,void *old_tombstone){if(rows<1||rows>4000000||!count||!headers||!old_tombstone)return 1;unsigned blocks=(unsigned)((rows+255)/256);ncc_g3c_snapshot_kernel<<<blocks,256>>>((I)rows,(const I*)count,(const I*)headers,(I*)old_tombstone);int e=(int)cudaGetLastError();if(e)return e;return (int)cudaDeviceSynchronize();}
__global__ static void ncc_g3c_keep_preserve_kernel(I rows,const I *count,const I *old,const I *headers,I *keep){I j=(I)blockIdx.x*(I)blockDim.x+(I)threadIdx.x;if(j<rows)keep[j]=(j<count[0]&&(old[j]||headers[16*j]!=2))?1:0;}
extern "C" int ncc_g3c_keep_preserve_cuda(long long rows,const void *count,const void *old_tombstone,const void *headers,void *keep){if(rows<1||rows>4000000||!count||!old_tombstone||!headers||!keep)return 1;unsigned blocks=(unsigned)((rows+255)/256);ncc_g3c_keep_preserve_kernel<<<blocks,256>>>((I)rows,(const I*)count,(const I*)old_tombstone,(const I*)headers,(I*)keep);int e=(int)cudaGetLastError();if(e)return e;return (int)cudaDeviceSynchronize();}
