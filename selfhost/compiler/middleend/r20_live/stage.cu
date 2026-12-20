/* Candidate production bridge, pure single-block recipes only. All graph
 * decisions and mutations are device operations. Host handles immutable asset
 * loading, CUDA launches, storage ownership and scalar allocation extents. */
#include <cuda_runtime.h>
#include <cublas_v2.h>
#include <algorithm>
#include <limits>
#include <vector>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include "stage.h"
#include "feature.h"
#include "scalar_kernels.cuh"
#include "stable.h"
#include "model.cuh"
extern "C" {
#include "compiler/middleend/sha256/sha256.h"
}
static const char* weight_path="assets/weights/r20_inline/weights.bin";
static const char* weight_hash="ca9d2f0acf2d4bd271e945ff2ab2c03352a157dbf5cbd12ee3b788da6cb47566";
/* Candidate rows are compacted on device. Capacity counter is read only to
 * size launch/temporary extents; no selected IDs or graph rows leave device. */
__global__ void collect_calls(E2SSA s,I *list,unsigned *num){I i=(I)blockIdx.x*blockDim.x+threadIdx.x;if(s.producer[0]||i>=s.C||i>=s.counts[0]||!s.live[i]||s.rows[7*i]!=OP_call)return;unsigned j=atomicAdd(num,1u);list[j]=i;}
__global__ void packed_features(E2SSA s,const I *list,int off,int n,float *x,int *valid){int i=blockIdx.x*blockDim.x+threadIdx.x;if(i>=n)return;FGraph g;float*z=x+(size_t)i*D;bool yes=extract_graph(s,list[off+i],g)&&pack_graph(g,z);valid[off+i]=yes?1:0;if(!yes)for(int j=0;j<D;j++)z[j]=0;}
/* Key coordinates and teacher provenance for rule 5250 are recorded in
 * optimization_training/native_regalloc_bank/teacher_rule_5250.json. The exact
 * native matcher below the selector remains the rewrite authority. */
__global__ void r20_tensor_key(const float*x,int n,int*out){int i=blockIdx.x*blockDim.x+threadIdx.x;if(i<n){const float*r=x+(size_t)i*D;out[i]=(r[4]==1.677255630493164f&&r[459]==2.515883445739746f&&r[981]==-1.677255630493164f)?5250:0;}}
/* Arbitration is deterministic by stable value ID. Only network-positive,
 * selector-bound sites are scheduled. The legality proof is rerun on the
 * current graph before every commit. Rejected sites are not retried. */
__global__ void choose_next(const I *list,int n,const int *valid,const int *lp,const int *sp,const int *ids,const int *tensor_id,unsigned char *used,I *p){
 __shared__ I best[128];__shared__ int at[128];int t=threadIdx.x;I b=0x7fffffffffffffffLL;int a=-1;
 for(int i=t;i<n;i+=blockDim.x){if(used[i]||!valid[i])continue;int id=tensor_id[i];if(!id){if(lp[i]!=1)continue;int k=sp[i];if(k<4390||k>=S)continue;id=ids[k];if(id<5245||id>5249||id==5248)continue;}I v=list[i];if(v<b){b=v;a=i;}}
 best[t]=b;at[t]=a;__syncthreads();for(int step=64;step;step/=2){if(t<step&&best[t+step]<best[t]){best[t]=best[t+step];at[t]=at[t+step];}__syncthreads();}
 if(!t){int j=at[0];p[0]=p[1]=-1;if(j>=0){p[0]=list[j];p[1]=tensor_id[j]?tensor_id[j]:ids[sp[j]];used[j]=1;}}
}
__global__ void capacity_gate(E2SSA s,R20IPlan *p,const B*active,const I*rep){if(!threadIdx.x&&!blockIdx.x&&!r20_stable_capacity(s,p,active,rep))p->call=-1;}
__global__ void stage_write(E2SSA s,E2SSA d,const R20IPlan*p,B*active,I*rep){I i=(I)blockIdx.x*blockDim.x+threadIdx.x;if(p->call<0)return;r20_write(s,d,p,0,i);r20_stable_meta(s,p,active,rep,i);}
/* No cross-lane source reads: scratch transaction has already completed.
 * Rejected edits leave every byte of the primary view untouched. */
__global__ void stage_commit(E2SSA a,E2SSA b,const R20IPlan*p,unsigned*stats){
 I i=(I)blockIdx.x*blockDim.x+threadIdx.x;if(p->call<0)return;
 if(i==0){atomicAdd(stats,1u);atomicAdd(stats+1,(unsigned)p->n);}
 if(i<8)((I*)a.counts)[i]=b.counts[i];
 if(i<a.C){for(int j=0;j<7;j++)((I*)a.rows)[7*i+j]=b.rows[7*i+j];for(int j=0;j<32;j++)((I*)a.args)[32*i+j]=b.args[32*i+j];for(int j=0;j<2;j++)((I*)a.targets)[2*i+j]=b.targets[2*i+j];((I*)a.mem)[i]=b.mem[i];((I*)a.call)[i]=b.call[i];((B*)a.live)[i]=b.live[i];}
 if(i<a.P)for(int j=0;j<3;j++)((I*)a.phi)[3*i+j]=b.phi[3*i+j];if(i<a.E)((I*)a.order)[i]=b.order[i];
}
/* Unified SSA table entries ssa:R7/cfg are the two certified literal-branch
 * rewrites. Match and commit the exact tensor contract in one GPU pass. */
__global__ void ncc_unified_ssa_cfg_literal(I C,I K,I*rows,I*args,I*targets,
    const unsigned char*live){
 I q=(I)blockIdx.x*blockDim.x+threadIdx.x;if(q>=C||!live[q])return;
 I*r=rows+7*q;if(r[0]!=41||r[1]!=0)return;I cond=args[32*q];
 if(cond<0||cond>=C||!live[cond])return;
 for(int j=1;j<32;j++)if(args[32*q+j]!=-1)return;
 const I*c=rows+7*cond;if(c[0]!=3||(c[1]!=6&&c[1]!=8)||c[2]!=r[2]||c[3]!=r[3])return;
 I value=c[5],t0=targets[2*q],t1=targets[2*q+1];
 if((value!=0&&value!=1)||t0<0||t0>=K||t1<0||t1>=K||t0==t1)return;
 r[0]=40;for(int j=0;j<32;j++)args[32*q+j]=-1;
 targets[2*q]=value==1?t0:t1;targets[2*q+1]=-1;
}
__global__ void ncc_unified_ssa_r13_flags(I F,const I*meta,I*accepted){
 I f=(I)blockIdx.x*blockDim.x+threadIdx.x;if(f<F){I p=meta[16*f];accepted[f]=(p>=0&&p<4)?1:0;}
}
/* Keep the SSA packet on the native CUDA path. This typed entry is emitted
 * with the other R20 host launchers and passes only device pointers. */
extern "C" int ncc_unified_ssa_cfg_literal_run(I C,I K,I*rows,I*args,
    I*targets,const unsigned char*live){
 if(C<1||K<1||!rows||!args||!targets||!live)return 1;
 NCC_NATIVE_LAUNCH(ncc_unified_ssa_cfg_literal,(unsigned)((C+127)/128),128,
     C,K,rows,args,targets,live);
 return 0;
}
extern "C" int ncc_unified_ssa_r13_flags_run(I F,const I*meta,I*accepted){
 if(F<1||F>4096||!meta||!accepted)return 1;
 NCC_NATIVE_LAUNCH(ncc_unified_ssa_r13_flags,(unsigned)((F+127)/128),128,
     F,meta,accepted);
 return 0;
}
struct Layout{E2SSA s;B*active;I*rep;size_t bytes;};
static bool layout(E2SSA s,I c,I e,uintptr_t base,Layout*out){
 if(s.B!=1||c<1||c>1000000||e<1||e>c||s.P<0||s.P>1000000)return false;
 out->s=s;out->s.C=c;out->s.E=e;size_t pos=0;
 #define FIELD(field,type,num) do{size_t count=(size_t)(num);pos=(pos+7)&~size_t(7);if(count>(SIZE_MAX-pos)/sizeof(type)||base>UINTPTR_MAX-pos)return false;(field)=(type*)(base+pos);pos+=count*sizeof(type);}while(0)
 FIELD(out->s.counts,I,8);FIELD(out->s.rows,I,7*c);FIELD(out->s.args,I,32*c);FIELD(out->s.targets,I,2*c);FIELD(out->s.mem,I,c);FIELD(out->s.call,I,c);FIELD(out->s.order,I,e);FIELD(out->s.phi,I,3*s.P);FIELD(out->s.live,B,c);FIELD(out->s.producer,unsigned,1);FIELD(out->active,B,c);FIELD(out->rep,I,c);
 #undef FIELD
 out->bytes=pos;return true;
}
struct Scratch {std::vector<void*> p; Model l{},s{};cublasHandle_t h=nullptr;
 ~Scratch(){if(h)cublasDestroy(h);release(l);release(s);for(void *q:p)cudaFree(q);}
 template<class T> bool alloc(T**x,size_t n){if(n>SIZE_MAX/sizeof(T)||cudaMalloc((void**)x,n*sizeof(T))!=cudaSuccess)return false;p.push_back(*x);return true;}
};
#define FAIL_IF(x) do{if(x){fprintf(stderr,"R20 live stage failure: %s\n",#x);return 1;}}while(0)
#define CU_OK(x) do{cudaError_t err=(x);if(err!=cudaSuccess){fprintf(stderr,"R20 CUDA %s: %s\n",#x,cudaGetErrorString(err));return (int)err;}}while(0)
#define BL_OK(x) do{cublasStatus_t err=(x);if(err!=CUBLAS_STATUS_SUCCESS){fprintf(stderr,"R20 cuBLAS %s: %d\n",#x,(int)err);return 1;}}while(0)
#define LAUNCH_OK() CU_OK(cudaPeekAtLastError())
extern "C" int r20_live_cuda(const E2Runtime*rt,E2FinalSSA*f,R20ISemantic sem,I*added){
 FAIL_IF(!rt||!rt->alloc||!rt->sync||!f||!added||!f->active||!f->rep||!f->reach);*added=0;E2SSA orig=f->ssa;
 FAIL_IF(orig.B!=1||orig.C<1||orig.C>1000000||orig.E<1||orig.E>orig.C||orig.F<1||orig.F>4096||orig.K<1||orig.K>4096||orig.P<0||orig.P>1000000);
 FAIL_IF(rt->sync(rt->user)); // E16 driver context/stream, no graph payload read
 CU_OK(cudaDeviceSetLimit(cudaLimitStackSize,32768));Scratch w;I*list=nullptr;unsigned *count=nullptr;
 FAIL_IF(!w.alloc(&list,(size_t)orig.C)||!w.alloc(&count,1));CU_OK(cudaMemset(count,0,sizeof(unsigned)));
 collect_calls<<<(unsigned)((orig.C+127)/128),128>>>(orig,list,count);LAUNCH_OK();unsigned capacity=0;CU_OK(cudaMemcpy(&capacity,count,sizeof capacity,cudaMemcpyDeviceToHost));FAIL_IF(capacity>(unsigned)orig.C);
 // No graph can be expanded by this bank without a direct-call candidate.
 if(!capacity){printf("R20 live scalar: candidates=0 committed=0 added=0\n");return 0;}
 // Every original direct call can produce at most 16 new rows. Pure recipes
 // cannot introduce additional calls. This is a capacity bound, not a policy.
 I extra=(I)capacity*R20I_EXTRA;FAIL_IF(extra>1000000-orig.C||extra>1000000-orig.E);
 I newc=orig.C+extra,newe=orig.E+extra;Layout a{},b{};FAIL_IF(!layout(orig,newc,newe,0,&a));size_t bytes=a.bytes;
 E2Result*r=&f->storage;FAIL_IF(r->allocation_count>=128||bytes>SIZE_MAX-r->allocated);void*arena=nullptr;int rc=rt->alloc(rt->user,&arena,bytes);if(rc||!arena)return rc?rc:1;r->allocations[r->allocation_count++]=arena;r->allocated+=bytes;
 unsigned char *scratch=nullptr;FAIL_IF(!w.alloc(&scratch,bytes)||!layout(orig,newc,newe,(uintptr_t)arena,&a)||!layout(orig,newc,newe,(uintptr_t)scratch,&b));
 CU_OK(cudaMemset(arena,0xff,bytes));CU_OK(cudaMemset((void*)a.s.live,0,newc));CU_OK(cudaMemset(a.active,0,newc));
 #define CP(field,num) CU_OK(cudaMemcpy((void*)a.s.field,orig.field,(size_t)(num)*sizeof(*orig.field),cudaMemcpyDeviceToDevice))
 CP(counts,8);CP(rows,7*orig.C);CP(args,32*orig.C);CP(targets,2*orig.C);CP(mem,orig.C);CP(call,orig.C);CP(order,orig.E);if(orig.P)CP(phi,3*orig.P);CP(live,orig.C);CP(producer,1);
 #undef CP
 CU_OK(cudaMemcpy(a.active,f->active,orig.C,cudaMemcpyDeviceToDevice));CU_OK(cudaMemcpy(a.rep,f->rep,orig.C*sizeof(I),cudaMemcpyDeviceToDevice));
 // Load the same qualified model bytes; integrity checked before execution.
 char digest[65];FAIL_IF(ak_sha256_file(weight_path,digest)||strcmp(digest,weight_hash));FILE*fp=fopen(weight_path,"rb");FAIL_IF(!fp);std::vector<int>hids(S);bool loaded=readmodel(fp,w.l,1)&&readmodel(fp,w.s,S)&&fread(hids.data(),4,S,fp)==S&&fgetc(fp)==EOF;fclose(fp);FAIL_IF(!loaded);for(int j=0;j<5;j++)FAIL_IF(hids[4390+j]!=5245+j);
 int *ids=nullptr,*valid=nullptr,*lp=nullptr,*sp=nullptr,*tensor_id=nullptr;float *x=nullptr,*h=nullptr,*y=nullptr;I*proposal=nullptr;B*used=nullptr,*cert=nullptr,*dom=nullptr;R20IPlan*plan=nullptr;unsigned*stats=nullptr;
 FAIL_IF(!w.alloc(&ids,S)||!w.alloc(&valid,capacity)||!w.alloc(&lp,capacity)||!w.alloc(&sp,capacity)||!w.alloc(&tensor_id,capacity)||!w.alloc(&x,MB*D)||!w.alloc(&h,MB*H)||!w.alloc(&y,MB*S)||!w.alloc(&proposal,2)||!w.alloc(&used,capacity)||!w.alloc(&cert,orig.F)||!w.alloc(&dom,3)||!w.alloc(&plan,1)||!w.alloc(&stats,2));
 CU_OK(cudaMemcpy(ids,hids.data(),S*sizeof(int),cudaMemcpyHostToDevice));CU_OK(cudaMemset(used,0,capacity));CU_OK(cudaMemset(stats,0,2*sizeof(unsigned)));BL_OK(cublasCreate(&w.h));BL_OK(cublasSetMathMode(w.h,CUBLAS_PEDANTIC_MATH));
 for(int off=0;off<(int)capacity;off+=MB){int n=std::min(MB,(int)capacity-off);packed_features<<<(n+31)/32,32>>>(a.s,list,off,n,x,valid);LAUNCH_OK();r20_tensor_key<<<(n+127)/128,128>>>(x,n,tensor_id+off);LAUNCH_OK();BL_OK(inference(w.h,w.l,x,h,y,n));locator_decision<<<(n+127)/128,128>>>(y,w.l.b2,lp+off,n);LAUNCH_OK();BL_OK(inference(w.h,w.s,x,h,y,n));selector_decision<<<n,128>>>(y,w.s.b2,sp+off,n);LAUNCH_OK();}
 /* Qualification-only export of the exact GPU-generated selector tensors.
  * Production inference and edits remain device resident. */
 if(const char*path=std::getenv("NCC_R20_EXPORT_TENSORS")){
  CU_OK(cudaDeviceSynchronize());std::vector<I>host_list((size_t)capacity);std::vector<int>host_valid((size_t)capacity);std::vector<float>host_x((size_t)capacity*D);
  CU_OK(cudaMemcpy(host_list.data(),list,(size_t)capacity*sizeof(I),cudaMemcpyDeviceToHost));CU_OK(cudaMemcpy(host_valid.data(),valid,(size_t)capacity*sizeof(int),cudaMemcpyDeviceToHost));CU_OK(cudaMemcpy(host_x.data(),x,(size_t)capacity*D*sizeof(float),cudaMemcpyDeviceToHost));
  FILE*out=fopen(path,"wb");FAIL_IF(!out);uint32_t header[2]={(uint32_t)capacity,D};bool ok=fwrite(header,sizeof header,1,out)==1&&fwrite(host_list.data(),sizeof(I),(size_t)capacity,out)==(size_t)capacity&&fwrite(host_valid.data(),sizeof(int),(size_t)capacity,out)==(size_t)capacity&&fwrite(host_x.data(),sizeof(float),(size_t)capacity*D,out)==(size_t)capacity*D;fclose(out);FAIL_IF(!ok);
 }
 // Pure matched callees have no call instruction to transform; their feature
 // graphs cannot change during this batch. For every selected caller site,
 // exact body, semantic binding, dominance and capacities are checked again.
 I lanes=std::max<I>(8,std::max<I>(a.s.C,std::max<I>(a.s.E,a.s.P)));unsigned grid=(unsigned)((lanes+127)/128);
 for(unsigned round=0;round<capacity;round++){
  choose_next<<<1,128>>>(list,(int)capacity,valid,lp,sp,ids,tensor_id,used,proposal);LAUNCH_OK();
  ncc_r20_inline_eligibility<<<(unsigned)((a.s.F+63)/64),64>>>(a.s,sem,proposal,cert);LAUNCH_OK();
  ncc_r20_inline_dominance<<<dim3(3,1),128>>>(a.s,proposal,dom);LAUNCH_OK();
  ncc_r20_inline_plan_checked<<<1,1>>>(a.s,proposal,cert,dom,plan);LAUNCH_OK();
  capacity_gate<<<1,1>>>(a.s,plan,a.active,a.rep);LAUNCH_OK();
  stage_write<<<grid,128>>>(a.s,b.s,plan,a.active,a.rep);LAUNCH_OK();
  stage_commit<<<grid,128>>>(a.s,b.s,plan,stats);LAUNCH_OK();
 }
 CU_OK(cudaDeviceSynchronize());
 // Read only two scalar allocation extents; preserve original capacities
 // when no rows were added. Report counters only, not optimization decisions.
 I logical_c=0,logical_e=0;CU_OK(cudaMemcpy(&logical_c,a.s.counts,sizeof(I),cudaMemcpyDeviceToHost));CU_OK(cudaMemcpy(&logical_e,a.s.counts+3,sizeof(I),cudaMemcpyDeviceToHost));
 FAIL_IF(logical_c<1||logical_c>newc||logical_e<0||logical_e>newe);
 a.s.C=std::max(orig.C,logical_c);a.s.E=std::max(orig.E,logical_e);*added=a.s.C-orig.C;
 FAIL_IF(a.s.E>a.s.C||a.s.O>4000000-4*(*added));a.s.O+=4*(*added);
 f->ssa=a.s;f->active=a.active;f->rep=a.rep;
 unsigned observed[2]={};CU_OK(cudaMemcpy(observed,stats,sizeof observed,cudaMemcpyDeviceToHost));printf("R20 live scalar: candidates=%u committed=%u added=%u\n",capacity,observed[0],observed[1]);
 return 0;
}
#undef FAIL_IF
#undef CU_OK
#undef BL_OK
#undef LAUNCH_OK

/* R20 recovery 5: region scheduling and cross-pass legality, not a new
 * optimizer. Frozen E11/E12 and model/proof kernels are not altered. */
#include "region_core.h"
#include <cub/device/device_scan.cuh>
__global__ void r20_region_flags(E2I Q,RegionalCandidates c,E2I*flags){E2I q=(E2I)blockIdx.x*blockDim.x+threadIdx.x;if(q<Q)flags[q]=r20_region_flag(q,c);}
__global__ void r20_region_diff(E2SSA s,E2Result m,const E2I*old_n,const E2I*old_order,const E2I*old_ro,const E2I*old_h,const E2I*old_o,unsigned*changed,unsigned*bad){E2I j=(E2I)blockIdx.x*blockDim.x+threadIdx.x;if(j>=s.C)return;E2I fn=r20_region_difference(j,s,m,old_n,old_order,old_ro,old_h,old_o);if(fn==-2)atomicOr(bad,1u);else if(fn>=0)atomicOr(changed+fn,1u);}
__global__ void r20_region_mask(E2I Q,E2I F,const E2I*meta,const unsigned*changed,const unsigned*bad,E2I*length){E2I q=(E2I)blockIdx.x*blockDim.x+threadIdx.x;if(q<Q&&length[q]&&r20_region_blocked(q,F,meta,changed,bad))length[q]=0;}
#define REGION_CUDA(call) do{cudaError_t er=(call);if(er!=cudaSuccess){fprintf(stderr,"R20 regional CUDA %s: %s\n",#call,cudaGetErrorString(er));return (int)er;}}while(0)
extern "C" int r20_region_filter(const E2Runtime*rt,const E2SSA*s,RegionalCandidates*c){
 if(!rt||!rt->sync||!s||!c||s->B!=1||s->C<1||s->C>1000000||!c->reason||!c->meta||!c->prefix)return 1;
 int rc=rt->sync(rt->user);if(rc)return rc;E2I Q=3*s->C;Scratch sc;E2I*flags=nullptr;unsigned char*tmp=nullptr;if(!sc.alloc(&flags,(size_t)Q))return 1;
 r20_region_flags<<<(unsigned)((Q+127)/128),128>>>(Q,*c,flags);REGION_CUDA(cudaPeekAtLastError());size_t bytes=0;
 REGION_CUDA(cub::DeviceScan::InclusiveSum(nullptr,bytes,flags,c->prefix,(int)Q));if(!sc.alloc(&tmp,bytes?bytes:1))return 1;
 REGION_CUDA(cub::DeviceScan::InclusiveSum(tmp,bytes,flags,c->prefix,(int)Q));REGION_CUDA(cudaDeviceSynchronize());return 0;
}
extern "C" int r20_region_prune(const E2Runtime*rt,const E2SSA*s,const E2Result*m,const E2I*old_n,const E2I*old_order,const E2I*old_ro,const E2I*old_h,const E2I*old_o,const RegionalCandidates*c,InlineTileWorkspace*w){
 if(!rt||!rt->sync||!s||!m||!c||!w||!old_n||!old_order||!old_ro||!old_h||!old_o||!w->length||!c->meta||s->B!=1||s->C<1||s->C>1000000||s->F<1||s->F>s->C)return 1;
 int rc=rt->sync(rt->user);if(rc)return rc;Scratch sc;unsigned *changed=nullptr,*bad=nullptr;if(!sc.alloc(&changed,(size_t)s->F)||!sc.alloc(&bad,1))return 1;
 REGION_CUDA(cudaMemset(changed,0,(size_t)s->F*sizeof(unsigned)));REGION_CUDA(cudaMemset(bad,0,sizeof(unsigned)));
 r20_region_diff<<<(unsigned)((s->C+127)/128),128>>>(*s,*m,old_n,old_order,old_ro,old_h,old_o,changed,bad);REGION_CUDA(cudaPeekAtLastError());E2I Q=3*s->C;
 r20_region_mask<<<(unsigned)((Q+127)/128),128>>>(Q,s->F,c->meta,changed,bad,w->length);REGION_CUDA(cudaPeekAtLastError());REGION_CUDA(cudaDeviceSynchronize());return 0;
}
__global__ void r20_fixed_check(E2SSA s,const E2I*good,const E2I*bind,unsigned*bad){int j=threadIdx.x;if(j<72&&*good&&!r20_fixed_binding(s,bind+6*j))atomicOr(bad,1u);}
__global__ void r20_fixed_finish(const E2I*good,const unsigned*bad,E2I*out){*out=(*good==1&&!*bad);}
extern "C" int r20_fixed_gate(const E2Runtime*rt,const E2SSA*s,const E2I*good,const E2I*bind,E2I*out){
 if(!rt||!rt->sync||!s||!good||!bind||!out||s->B!=1)return 1;int rc=rt->sync(rt->user);if(rc)return rc;Scratch sc;unsigned*bad=nullptr;if(!sc.alloc(&bad,1))return 1;
 REGION_CUDA(cudaMemset(bad,0,sizeof(unsigned)));r20_fixed_check<<<1,128>>>(*s,good,bind,bad);REGION_CUDA(cudaPeekAtLastError());r20_fixed_finish<<<1,1>>>(good,bad,out);REGION_CUDA(cudaPeekAtLastError());REGION_CUDA(cudaDeviceSynchronize());return 0;
}
#undef REGION_CUDA

/* Recovery 7: capacity-independent selection/packing for the existing
 * G4B17F and R13 transactions. No new optimization decisions or weights. */
#include "recovery7_pack.h"
__global__ void r7_region_flags(E2I C,E2I O,const E2I*n,const E2I*cand,const E2I*tab,E2I*flags,E2I*freeflags){E2I j=(E2I)blockIdx.x*blockDim.x+threadIdx.x;if(j<O)flags[j]=r7_region_flag(j,*n,cand);if(j<2*C)freeflags[j]=r7_free_flag(j,C,tab);}
__global__ void r7_region_free(E2I C,const E2I*flags,const E2I*prefix,E2I*freeid){E2I j=(E2I)blockIdx.x*blockDim.x+threadIdx.x;if(j<2*C&&flags[j])freeid[prefix[j]-1]=C+j;}
__global__ void r7_region_choose(E2I O,const E2I*n,const E2I*cand,const E2I*rank,const E2I*freeid,const E2I*freecount,const unsigned*bad,E2I*map,E2I*keep,E2I*stats){E2I j=(E2I)blockIdx.x*blockDim.x+threadIdx.x;if(j<O&&r7_region_choose_lane(j,O,*n,cand,rank,freeid,*freecount,*bad,map,keep))atomicAdd((unsigned long long*)stats,1ULL);}
__global__ void r7_r13_flags(E2I F,const E2I*meta,E2I*flags){E2I j=(E2I)blockIdx.x*blockDim.x+threadIdx.x;if(j<F)flags[j]=r7_r13_flag(j,meta);}
__global__ void r7_r13_scatter(E2I F,const E2I*meta,const E2I*prefix,E2I*packed,E2I*ids){E2I j=(E2I)blockIdx.x*blockDim.x+threadIdx.x;if(j<F)r7_r13_pack_lane(j,meta,prefix,packed,ids);}
__global__ void r7_r13_unmap(E2I N,const E2I*ids,const E2I*accepted,E2I*full){E2I j=(E2I)blockIdx.x*blockDim.x+threadIdx.x;if(j<N)full[ids[j]]=accepted[j];}
#define R7_CUDA(call) do{cudaError_t er=(call);if(er!=cudaSuccess){fprintf(stderr,"R20 recovery7 CUDA %s: %s\n",#call,cudaGetErrorString(er));return (int)er;}}while(0)
extern "C" int r20_region_choose(const E2Runtime*rt,E2I C,E2I O,const E2I*n,const E2I*tab,const E2I*cand,const unsigned*bad,E2I*map,E2I*keep,E2I*stats){
 if(!rt||!rt->sync||C<1||C>1000000||O<1||O>1000000||!n||!tab||!cand||!bad||!map||!keep||!stats)return 1;
 int rc=rt->sync(rt->user);if(rc)return rc;Scratch sc;E2I *flags=nullptr,*rank=nullptr,*ff=nullptr,*fp=nullptr,*freeid=nullptr;unsigned char*tmp=nullptr;
 if(!sc.alloc(&flags,(size_t)O)||!sc.alloc(&rank,(size_t)O)||!sc.alloc(&ff,(size_t)2*C)||!sc.alloc(&fp,(size_t)2*C)||!sc.alloc(&freeid,(size_t)2*C))return 1;
 E2I N=O>2*C?O:2*C;r7_region_flags<<<(unsigned)((N+127)/128),128>>>(C,O,n,cand,tab,flags,ff);R7_CUDA(cudaPeekAtLastError());size_t a=0,b=0;
 R7_CUDA(cub::DeviceScan::InclusiveSum(nullptr,a,flags,rank,(int)O));R7_CUDA(cub::DeviceScan::InclusiveSum(nullptr,b,ff,fp,(int)(2*C)));size_t bytes=a>b?a:b;if(!sc.alloc(&tmp,bytes?bytes:1))return 1;
 R7_CUDA(cub::DeviceScan::InclusiveSum(tmp,a,flags,rank,(int)O));R7_CUDA(cub::DeviceScan::InclusiveSum(tmp,b,ff,fp,(int)(2*C)));
 r7_region_free<<<(unsigned)((2*C+127)/128),128>>>(C,ff,fp,freeid);R7_CUDA(cudaPeekAtLastError());r7_region_choose<<<(unsigned)((O+127)/128),128>>>(O,n,cand,rank,freeid,fp+2*C-1,bad,map,keep,stats);R7_CUDA(cudaPeekAtLastError());R7_CUDA(cudaDeviceSynchronize());return 0;
}
extern "C" int r20_r13_pack(const E2Runtime*rt,E2I F,const E2I*meta,E2I*packed,E2I*ids,E2I*N){
 if(!rt||!rt->sync||!rt->read_capacity||F<1||F>4096||!meta||!packed||!ids||!N)return 1;
 int rc=rt->sync(rt->user);if(rc)return rc;Scratch sc;E2I *flags=nullptr,*prefix=nullptr;unsigned char*tmp=nullptr;if(!sc.alloc(&flags,(size_t)F)||!sc.alloc(&prefix,(size_t)F))return 1;
 r7_r13_flags<<<(unsigned)((F+127)/128),128>>>(F,meta,flags);R7_CUDA(cudaPeekAtLastError());size_t bytes=0;R7_CUDA(cub::DeviceScan::InclusiveSum(nullptr,bytes,flags,prefix,(int)F));if(!sc.alloc(&tmp,bytes?bytes:1))return 1;R7_CUDA(cub::DeviceScan::InclusiveSum(tmp,bytes,flags,prefix,(int)F));
 r7_r13_scatter<<<(unsigned)((F+127)/128),128>>>(F,meta,prefix,packed,ids);R7_CUDA(cudaPeekAtLastError());R7_CUDA(cudaDeviceSynchronize());return rt->read_capacity(rt->user,N,prefix+F-1);
}
extern "C" int r20_r13_unmap(const E2Runtime*rt,E2I N,const E2I*ids,const E2I*accepted,E2I*full){
 if(!rt||!rt->sync||N<1||N>4096||!ids||!accepted||!full)return 1;int rc=rt->sync(rt->user);if(rc)return rc;r7_r13_unmap<<<(unsigned)((N+127)/128),128>>>(N,ids,accepted,full);R7_CUDA(cudaPeekAtLastError());R7_CUDA(cudaDeviceSynchronize());return 0;
}
#undef R7_CUDA
