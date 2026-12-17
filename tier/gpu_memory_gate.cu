/* Diagnostic only: transfer fixture data, execute device kernels, compare outputs. */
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
struct Unit {GI c[8],r[N*7],a[N*32],t[N*2],m[N],f[N],o[N],e[GB*2],b[KB*4],ph[PB*3];unsigned char live[N];unsigned status;};
#define CUDA(call) do {cudaError_t err=(call);if(err!=cudaSuccess){fprintf(stderr,"CUDA %s: %s\n",#call,cudaGetErrorString(err));return 2;}}while(0)
#define PTR(field,T) reinterpret_cast<T*>(reinterpret_cast<char*>(u)+offsetof(Unit,field))
static E2SSA view(Unit *u){E2SSA s={1,N,N,KB,3,GB,PB,128,PTR(c,GI),PTR(r,GI),PTR(a,GI),PTR(t,GI),PTR(m,GI),PTR(f,GI),PTR(o,GI),PTR(e,GI),PTR(b,GI),PTR(ph,GI),PTR(live,unsigned char),PTR(status,unsigned)};return s;}
int main(int argc,char **argv){if(argc!=2)return 1;FILE *f=fopen(argv[1],"rb");GI hdr[3];if(!f||fread(hdr,sizeof hdr,1,f)!=1||hdr[0]!=0x5232304d45LL||hdr[1]!=sizeof(Unit)||hdr[2]!=24)return 1;
 Unit *s,*d;GI *site;int *approval;R20GPlan *p,*q;GParallel *w;CUDA(cudaMalloc((void**)&s,sizeof(Unit)));CUDA(cudaMalloc((void**)&d,sizeof(Unit)));CUDA(cudaMalloc((void**)&site,sizeof(GI)));CUDA(cudaMalloc((void**)&approval,sizeof(int)));CUDA(cudaMalloc((void**)&p,sizeof(R20GPlan)));CUDA(cudaMalloc((void**)&q,sizeof(R20GPlan)));CUDA(cudaMalloc((void**)&w,sizeof(GParallel)));
 static Unit src,want,got,unchanged;int yes=0,no=0;
 for(int i=0;i<24;i++){GI meta[3];if(fread(&src,sizeof src,1,f)!=1||fread(meta,sizeof meta,1,f)!=1||fread(&want,sizeof want,1,f)!=1)return 1;int approved=(int)meta[1];
 CUDA(cudaMemcpy(s,&src,sizeof src,cudaMemcpyHostToDevice));CUDA(cudaMemset(d,0xa5,sizeof(Unit)));CUDA(cudaMemcpy(site,meta,sizeof(GI),cudaMemcpyHostToDevice));CUDA(cudaMemcpy(approval,&approved,sizeof approved,cudaMemcpyHostToDevice));CUDA(cudaMemset(p,0xa5,sizeof(R20GPlan)));CUDA(cudaMemset(q,0xa5,sizeof(R20GPlan)));CUDA(cudaMemset(w,0xa5,sizeof(GParallel)));
 CUDA(ncc_r20g_parallel_launch_research(view(s),view(d),site,approval,p,q,w,0));CUDA(cudaDeviceSynchronize());GI ok;CUDA(cudaMemcpy(&ok,q,sizeof ok,cudaMemcpyDeviceToHost));CUDA(cudaMemcpy(&got,d,sizeof got,cudaMemcpyDeviceToHost));CUDA(cudaMemcpy(&unchanged,s,sizeof unchanged,cudaMemcpyDeviceToHost));
 if(ok!=meta[2]||memcmp(&got,&want,sizeof got)||memcmp(&unchanged,&src,sizeof src)){fprintf(stderr,"FAIL memory case %d expected %lld actual %lld source unchanged %d\n",i,(long long)meta[2],(long long)ok,!memcmp(&unchanged,&src,sizeof src));return 3;}if(ok)yes++;else no++;printf("memory case %d %s exact parity\n",i,ok?"accepted":"rejected");fflush(stdout);}
 if(fgetc(f)!=EOF)return 1;fclose(f);CUDA(cudaFree(s));CUDA(cudaFree(d));CUDA(cudaFree(site));CUDA(cudaFree(approval));CUDA(cudaFree(p));CUDA(cudaFree(q));CUDA(cudaFree(w));printf("PASS: memory edge/PHI cases %d accepted and %d rejected; all source tensors unchanged\n",yes,no);return yes==8&&no==16?0:4;}
