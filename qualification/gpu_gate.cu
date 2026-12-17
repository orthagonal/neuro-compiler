#include <cuda_runtime.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstddef>
#include "launch.cu"
#define N 128
#define KB 32
#define GB 64
#define PB 128
struct Unit { E2I c[8],r[N*7],a[N*32],t[N*2],m[N],f[N],o[N],e[GB*2],b[KB*4],ph[PB*3]; unsigned char live[N]; unsigned status; };
static_assert(sizeof(Unit)==50376,"fixture ABI mismatch");
#define CUDA(call) do {cudaError_t err=(call);if(err!=cudaSuccess){fprintf(stderr,"CUDA %s: %s\n",#call,cudaGetErrorString(err));return 2;}}while(0)
#define PTR(field,T) reinterpret_cast<T*>(reinterpret_cast<char*>(u)+offsetof(Unit,field))
static E2SSA view(Unit *u){E2SSA s={1,N,N,KB,3,GB,PB,128,PTR(c,E2I),PTR(r,E2I),PTR(a,E2I),PTR(t,E2I),PTR(m,E2I),PTR(f,E2I),PTR(o,E2I),PTR(e,E2I),PTR(b,E2I),PTR(ph,E2I),PTR(live,unsigned char),PTR(status,unsigned)};return s;}
int main(int argc,char**argv){if(argc!=2){fprintf(stderr,"usage: gpu_gate gpu_cases.bin\n");return 1;}FILE *f=fopen(argv[1],"rb");E2I hdr[3];if(!f||fread(hdr,sizeof hdr,1,f)!=1||hdr[0]!=0x52323048||hdr[1]!=sizeof(Unit)||hdr[2]!=91)return 1;
 int dev;cudaDeviceProp prop;CUDA(cudaGetDevice(&dev));CUDA(cudaGetDeviceProperties(&prop,dev));printf("Device: %s sm_%d%d\n",prop.name,prop.major,prop.minor);
 Unit *s,*d; E2I *site; int *approval; R20GPlan *p,*q;void *w;
 CUDA(cudaMalloc((void**)&s,sizeof(Unit)));CUDA(cudaMalloc((void**)&d,sizeof(Unit)));CUDA(cudaMalloc((void**)&site,sizeof(E2I)));CUDA(cudaMalloc((void**)&approval,sizeof(int)));CUDA(cudaMalloc((void**)&p,sizeof(R20GPlan)));CUDA(cudaMalloc((void**)&q,sizeof(R20GPlan)));CUDA(cudaMalloc(&w,ncc_r20g_parallel_scratch_bytes()));
 static Unit src,initial,want,got,unchanged;int positives=0,negatives=0;
 for(int i=0;i<hdr[2];i++){E2I meta[7];if(fread(meta,sizeof meta,1,f)!=1||fread(&src,sizeof src,1,f)!=1||fread(&initial,sizeof initial,1,f)!=1||fread(&want,sizeof want,1,f)!=1)return 1;int approved=(int)meta[1];E2SSA a=view(s),b=view(d);b.C=meta[3];b.K=meta[4];b.G=meta[5];b.P=meta[6];
 CUDA(cudaMemcpy(s,&src,sizeof src,cudaMemcpyHostToDevice));CUDA(cudaMemcpy(d,&initial,sizeof initial,cudaMemcpyHostToDevice));CUDA(cudaMemcpy(site,meta,sizeof(E2I),cudaMemcpyHostToDevice));CUDA(cudaMemcpy(approval,&approved,sizeof approved,cudaMemcpyHostToDevice));CUDA(cudaMemset(p,0xa5,sizeof(R20GPlan)));CUDA(cudaMemset(q,0xa5,sizeof(R20GPlan)));CUDA(cudaMemset(w,0xa5,ncc_r20g_parallel_scratch_bytes()));
 CUDA(ncc_r20g_parallel_launch_research(a,b,site,approval,p,q,(GParallel*)w,0));CUDA(cudaDeviceSynchronize());E2I ok;CUDA(cudaMemcpy(&ok,q,sizeof ok,cudaMemcpyDeviceToHost));CUDA(cudaMemcpy(&got,d,sizeof got,cudaMemcpyDeviceToHost));CUDA(cudaMemcpy(&unchanged,s,sizeof unchanged,cudaMemcpyDeviceToHost));
 if(ok!=meta[2]||memcmp(&got,&want,sizeof got)||memcmp(&src,&unchanged,sizeof src)){size_t j=0;while(j<sizeof got&&((unsigned char*)&got)[j]==((unsigned char*)&want)[j])j++;fprintf(stderr,"FAIL case %d expected approval %lld actual %lld first output difference byte %zu; source unchanged %d\n",i,meta[2],ok,j,!memcmp(&src,&unchanged,sizeof src));return 3;}if(ok)positives++;else negatives++;printf("case %d/%lld %s exact tensor parity\n",i+1,hdr[2],ok?"accepted":"rejected");fflush(stdout);}
 if(fgetc(f)!=EOF)return 1;fclose(f);CUDA(cudaFree(s));CUDA(cudaFree(d));CUDA(cudaFree(site));CUDA(cudaFree(approval));CUDA(cudaFree(p));CUDA(cudaFree(q));CUDA(cudaFree(w));printf("PASS: %d positive and %d negative transactions; all source tensors unchanged\n",positives,negatives);return positives==15&&negatives==76?0:4;}
