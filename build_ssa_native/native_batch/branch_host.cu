#include "runtime/gpu/native_ptx/launch.cuh"
#include <cuda_runtime.h>
#include <cub/device/device_scan.cuh>
#include <cstdio>
#include <cstring>
#include <vector>
#include "branch_core.h"
#include "shared_core.cuh"
extern "C" {
#include "compiler/middleend/sha256/sha256.h"
}
/* Actual model features, all inference and certification on device. The host
 * handles only immutable model IO, launch geometry and memory allocation. */
__device__ void g15_inc(unsigned*p,GI v,GI n){if(v>=0&&v<n)atomicAdd(p+v,1u);}










struct G15Alloc {std::vector<void*> own;~G15Alloc(){for(void*p:own)cudaFree(p);}template<class T> cudaError_t alloc(T**p,size_t n){cudaError_t e=cudaMalloc((void**)p,n*sizeof(T));if(e==cudaSuccess)own.push_back(*p);return e;}};
#define G15_OK(x) do{cudaError_t e=(x);if(e!=cudaSuccess){fprintf(stderr,"G4B15 CUDA %s: %s\n",#x,cudaGetErrorString(e));return (int)e;}}while(0)
#define G15_LAUNCH() G15_OK(cudaPeekAtLastError())
static unsigned grid(GI n){return (unsigned)((n+127)/128);}
extern "C" int rewrite_mir_branch_edits(const E2Runtime*rt,const E2SSA*s,E2Result*r,const GI*guard){
 if(!rt||!rt->sync||!s||!r||s->B!=1||s->C<1||s->C>1000000||s->P<0||s->P>1000000||s->K<1||s->K>4096||r->O<1||r->O>65535||!s->counts||!s->rows||!s->args||!s->mem||!s->call||!s->targets||!s->live||!s->producer||(s->P&&!s->phi)||!r->count||!r->headers||!r->operands||!r->mir_status||!r->row_offsets||!r->block_offsets)return 1;
 GI O=r->O,C=s->C,K=s->K,V=3*C;if(O<7)return 0;int rc=rt->sync(rt->user);if(rc)return rc;
 const char*path="assets/weights/g4b15b_shared/weights.f32";char digest[65];if(ak_sha256_file(path,digest)||strcmp(digest,B15B_WEIGHT_SHA)){fprintf(stderr,"Shared MIR edit predictor weights missing or invalid\n");return 1;}FILE*f=fopen(path,"rb");if(!f)return 1;std::vector<float>host(B15B_WEIGHT_COUNT);bool ok=fread(host.data(),4,host.size(),f)==host.size()&&fgetc(f)==EOF;fclose(f);if(!ok)return 1;
 G15Alloc a;float*w=nullptr,*model_debug=nullptr;unsigned *su=nullptr,*mu=nullptr,*prot=nullptr,*defs=nullptr,*stats=nullptr;int*take=nullptr,*decoded=nullptr,*keep=nullptr,*prefix=nullptr;GI *dh=nullptr,*do_=nullptr;void*scan=nullptr;
 G15_OK(a.alloc(&w,host.size()));G15_OK(cudaMemcpy(w,host.data(),host.size()*4,cudaMemcpyHostToDevice));G15_OK(a.alloc(&su,C));G15_OK(a.alloc(&mu,V));G15_OK(a.alloc(&prot,V));G15_OK(a.alloc(&defs,V));G15_OK(a.alloc(&stats,4));G15_OK(a.alloc(&take,O));G15_OK(a.alloc(&keep,O));G15_OK(a.alloc(&prefix,O));G15_OK(a.alloc(&dh,16*O));G15_OK(a.alloc(&do_,14*O));
 G15_OK(cudaMemset(su,0,C*4));G15_OK(cudaMemset(mu,0,V*4));G15_OK(cudaMemset(prot,0,V*4));G15_OK(cudaMemset(defs,0,V*4));G15_OK(cudaMemset(stats,0,16));
 bool debug=getenv("NCC_G4B15B_DIAGNOSTICS")!=nullptr;if(debug){G15_OK(a.alloc(&decoded,(size_t)O*35));G15_OK(cudaMemset(decoded,0,(size_t)O*35*sizeof(int)));G15_OK(a.alloc(&model_debug,1526));G15_OK(cudaMemset(model_debug,0,1526*sizeof(float)));}
 GI N=C>O?C:O;if(s->P>N)N=s->P;NCC_NATIVE_LAUNCH(g15_refs, (grid(N)), (128), *s,O,r->count,r->mir_status,r->headers,r->operands,guard,su,mu,prot,defs);G15_LAUNCH();
 NCC_NATIVE_LAUNCH(g15b_infer, ((unsigned)O), (128), *s,O,r->count,r->mir_status,r->headers,r->operands,w,su,mu,prot,defs,take,decoded,model_debug,stats);G15_LAUNCH();
 NCC_NATIVE_LAUNCH(g15_keep, (grid(O)), (128), O,r->count,take,keep);G15_LAUNCH();size_t bytes=0;G15_OK(cub::DeviceScan::ExclusiveSum(nullptr,bytes,keep,prefix,(int)O));unsigned char*mem=nullptr;G15_OK(a.alloc(&mem,bytes?bytes:1));scan=mem;G15_OK(cub::DeviceScan::ExclusiveSum(scan,bytes,keep,prefix,(int)O));
 NCC_NATIVE_LAUNCH(g15_pack, (grid(O)), (128), O,take,keep,prefix,stats,r->headers,r->operands,dh,do_);G15_LAUNCH();N=O>C+1?O:C+1;if(K+1>N)N=K+1;NCC_NATIVE_LAUNCH(g15_commit, (grid(N)), (128), O,C,K,keep,prefix,stats,dh,do_,r->headers,r->operands,r->row_offsets,r->block_offsets,r->count);G15_LAUNCH();G15_OK(cudaDeviceSynchronize());unsigned observed[4]={};G15_OK(cudaMemcpy(observed,stats,16,cudaMemcpyDeviceToHost));printf("Shared MIR branch edits: broad=%u legal=%u proposed=%u committed=%u\n",observed[0],observed[1],observed[2],observed[3]);if(debug){std::vector<int>dp((size_t)O*35);G15_OK(cudaMemcpy(dp.data(),decoded,(size_t)O*35*sizeof(int),cudaMemcpyDeviceToHost));std::vector<float>md(1526);G15_OK(cudaMemcpy(md.data(),model_debug,1526*sizeof(float),cudaMemcpyDeviceToHost));printf("Shared MIR edit predictor debug x");for(int a=0;a<1526;a++)printf("%.9g,",md[a]);printf("\nShared MIR edit predictor predictions");for(GI j=0;j<O;j++)if(dp[(size_t)j*35+0]){printf(" %lld:",(long long)j);for(int a=0;a<35;a++)printf("%d,",dp[(size_t)j*35+a]);}printf("\n");}return 0;
}
extern "C" int rewrite_mir_immediate_edits(const E2Runtime*rt,const E2SSA*s,E2Result*r,const GI*guard){
 if(!rt||!rt->sync||!s||!r||s->B!=1||s->C<1||s->C>1000000||s->P<0||s->P>1000000||s->K<1||s->K>4096||!s->counts||!s->rows||!s->args||!s->live||!s->producer||!r->count||!r->headers||!r->operands||!r->mir_status||!r->row_offsets||!r->block_offsets)return 1;
 GI O=r->O,C=s->C,K=s->K;if(O<1)return 0;int rc=rt->sync(rt->user);if(rc)return rc;const char*path="assets/weights/g4b15b_shared/weights.f32";char digest[65];if(ak_sha256_file(path,digest)||strcmp(digest,B15B_WEIGHT_SHA)){fprintf(stderr,"Shared MIR edit predictor weights missing or invalid\n");return 1;}FILE*f=fopen(path,"rb");if(!f)return 1;std::vector<float>host(B15B_WEIGHT_COUNT);bool ok=fread(host.data(),4,host.size(),f)==host.size()&&fgetc(f)==EOF;fclose(f);if(!ok)return 1;
 G15Alloc a;float*w=nullptr;unsigned *prot=nullptr,*stats=nullptr;int*take=nullptr,*drop=nullptr,*keep=nullptr,*prefix=nullptr;GI*idef=nullptr,*ival=nullptr,*dh=nullptr,*do_=nullptr;void*scan=nullptr;G15_OK(a.alloc(&w,host.size()));G15_OK(cudaMemcpy(w,host.data(),host.size()*4,cudaMemcpyHostToDevice));G15_OK(a.alloc(&prot,3*C));G15_OK(a.alloc(&stats,4));G15_OK(a.alloc(&take,O));G15_OK(a.alloc(&drop,O));G15_OK(a.alloc(&keep,O));G15_OK(a.alloc(&prefix,O));G15_OK(a.alloc(&idef,O));G15_OK(a.alloc(&ival,O));G15_OK(a.alloc(&dh,16*O));G15_OK(a.alloc(&do_,14*O));G15_OK(cudaMemset(prot,0,3*C*4));G15_OK(cudaMemset(stats,0,16));G15_OK(cudaMemset(take,0,O*sizeof(int)));G15_OK(cudaMemset(idef,0,O*sizeof(GI)));G15_OK(cudaMemset(ival,0,O*sizeof(GI)));
 unsigned N=(unsigned)(O>C?O:C);if(s->P>(GI)N)N=(unsigned)s->P;unsigned*su=nullptr,*mu=nullptr,*defs=nullptr;G15_OK(a.alloc(&su,C));G15_OK(a.alloc(&mu,3*C));G15_OK(a.alloc(&defs,3*C));G15_OK(cudaMemset(su,0,C*4));G15_OK(cudaMemset(mu,0,3*C*4));G15_OK(cudaMemset(defs,0,3*C*4));NCC_NATIVE_LAUNCH(g15_refs, ((N+127)/128), (128), *s,O,r->count,r->mir_status,r->headers,r->operands,guard,su,mu,prot,defs);G15_LAUNCH();NCC_NATIVE_LAUNCH(g15b_imm_infer, ((unsigned)O), (128), *s,O,r->count,r->mir_status,guard,r->headers,r->operands,w,prot,take,idef,ival,stats);G15_LAUNCH();G15_OK(cudaMemset(drop,0,O*sizeof(int)));NCC_NATIVE_LAUNCH(g15b_imm_drop, ((O+127)/128), (128), O,take,idef,drop);G15_LAUNCH();NCC_NATIVE_LAUNCH(g15b_imm_keep, ((O+127)/128), (128), O,r->count,drop,keep);G15_LAUNCH();size_t bytes=0;G15_OK(cub::DeviceScan::ExclusiveSum(nullptr,bytes,keep,prefix,(int)O));unsigned char*mem=nullptr;G15_OK(a.alloc(&mem,bytes?bytes:1));scan=mem;G15_OK(cub::DeviceScan::ExclusiveSum(scan,bytes,keep,prefix,(int)O));NCC_NATIVE_LAUNCH(g15b_imm_pack, ((O+127)/128), (128), O,take,ival,keep,prefix,stats,r->headers,r->operands,dh,do_);G15_LAUNCH();unsigned M=(unsigned)(O>C+1?O:C+1);if(K+1>(GI)M)M=(unsigned)(K+1);NCC_NATIVE_LAUNCH(g15_commit, ((M+127)/128), (128), O,C,K,keep,prefix,stats,dh,do_,r->headers,r->operands,r->row_offsets,r->block_offsets,r->count);G15_LAUNCH();G15_OK(cudaDeviceSynchronize());unsigned observed[4]={};G15_OK(cudaMemcpy(observed,stats,16,cudaMemcpyDeviceToHost));if(getenv("NCC_G4B15B_DIAGNOSTICS"))printf("Shared MIR immediate edits: broad=%u proposed=%u committed=%u\n",observed[0],observed[2],observed[3]);return 0;
}
#undef G15_OK
#undef G15_LAUNCH
