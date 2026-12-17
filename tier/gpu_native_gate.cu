#include <cuda_runtime.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstddef>
#include "launch.cu"
struct Unit {E2I counts[8],rows[R20G_N*7],args[R20G_N*32],targets[R20G_N*2],mem[R20G_N],call[R20G_N],order[R20G_E],edges[R20G_G*2],blocks[R20G_K*4],phi[R20G_P*3];unsigned char live[R20G_N];unsigned producer;};
static_assert(sizeof(Unit)==3088456,"native case ABI mismatch");
#define CUDA(call) do {cudaError_t err=(call);if(err!=cudaSuccess){fprintf(stderr,"CUDA %s: %s\n",#call,cudaGetErrorString(err));return 2;}}while(0)
#define PTR(field,T) reinterpret_cast<T*>(reinterpret_cast<char*>(u)+offsetof(Unit,field))
static E2SSA view(Unit *u){E2SSA s={1,R20G_N,R20G_E,R20G_K,47,R20G_G,R20G_P,0,PTR(counts,E2I),PTR(rows,E2I),PTR(args,E2I),PTR(targets,E2I),PTR(mem,E2I),PTR(call,E2I),PTR(order,E2I),PTR(edges,E2I),PTR(blocks,E2I),PTR(phi,E2I),PTR(live,unsigned char),PTR(producer,unsigned)};return s;}
int main(int argc,char**argv){if(argc!=2)return 1;FILE*f=fopen(argv[1],"rb");E2I hdr[4];if(!f||fread(hdr,sizeof hdr,1,f)!=1||hdr[0]!=0x5232304833LL||hdr[1]!=sizeof(Unit)||hdr[2]!=2||hdr[3]!=42)return 1;
 int dev;cudaDeviceProp prop;CUDA(cudaGetDevice(&dev));CUDA(cudaGetDeviceProperties(&prop,dev));printf("Device: %s sm_%d%d; scratch bytes %zu\n",prop.name,prop.major,prop.minor,2*sizeof(R20GPlan)+sizeof(GParallel));
 Unit*s,*d;E2I*site;int*approval;R20GPlan*p,*q;GParallel*w;
 CUDA(cudaMalloc((void**)&s,sizeof(Unit)));CUDA(cudaMalloc((void**)&d,sizeof(Unit)));CUDA(cudaMalloc((void**)&site,sizeof(E2I)));CUDA(cudaMalloc((void**)&approval,sizeof(int)));CUDA(cudaMalloc((void**)&p,sizeof(R20GPlan)));CUDA(cudaMalloc((void**)&q,sizeof(R20GPlan)));CUDA(cudaMalloc((void**)&w,sizeof(GParallel)));
 static Unit src,want,got,unchanged;int positive=0,negative=0;
 for(int stage=0;stage<2;stage++){E2I count;if(fread(&count,8,1,f)!=1||count!=(stage==0?23:19)||fread(&src,sizeof src,1,f)!=1)return 1;
  for(int i=0;i<count;i++){E2I meta[3];if(fread(meta,sizeof meta,1,f)!=1||fread(&want,sizeof want,1,f)!=1)return 1;int approved=(int)meta[1];CUDA(cudaMemcpy(s,&src,sizeof src,cudaMemcpyHostToDevice));CUDA(cudaMemset(d,0xa5,sizeof(Unit)));CUDA(cudaMemcpy(site,meta,8,cudaMemcpyHostToDevice));CUDA(cudaMemcpy(approval,&approved,sizeof approved,cudaMemcpyHostToDevice));CUDA(cudaMemset(p,0xa5,sizeof(R20GPlan)));CUDA(cudaMemset(q,0xa5,sizeof(R20GPlan)));CUDA(cudaMemset(w,0xa5,sizeof(GParallel)));
   CUDA(ncc_r20g_parallel_launch_research(view(s),view(d),site,approval,p,q,w,0));CUDA(cudaDeviceSynchronize());E2I ok;CUDA(cudaMemcpy(&ok,q,8,cudaMemcpyDeviceToHost));CUDA(cudaMemcpy(&got,d,sizeof got,cudaMemcpyDeviceToHost));CUDA(cudaMemcpy(&unchanged,s,sizeof unchanged,cudaMemcpyDeviceToHost));
   if(ok!=meta[2]||memcmp(&got,&want,sizeof got)||memcmp(&unchanged,&src,sizeof src)){size_t j=0;while(j<sizeof got&&((unsigned char*)&got)[j]==((unsigned char*)&want)[j])j++;fprintf(stderr,"FAIL stage %d site %lld expected %lld actual %lld first diff %zu source unchanged %d\n",stage,meta[0],meta[2],ok,j,!memcmp(&src,&unchanged,sizeof src));return 3;}if(ok)positive++;else negative++;printf("stage %d site %lld %s exact parity\n",stage,meta[0],ok?"accepted":"rejected");fflush(stdout);
  }
 }
 if(fgetc(f)!=EOF)return 1;fclose(f);CUDA(cudaFree(s));CUDA(cudaFree(d));CUDA(cudaFree(site));CUDA(cudaFree(approval));CUDA(cudaFree(p));CUDA(cudaFree(q));CUDA(cudaFree(w));printf("PASS: %d accepted and %d rejected; all source tensors unchanged\n",positive,negative);return positive==40&&negative==2?0:4;}
