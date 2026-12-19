/* Explicit E15 CUDA development preview, NOT the final production compiler.
 * No Python, LLVM, or host computation of compiler tensors at runtime.
 * Header catalog compatibility is implemented in the production CLI include. */
#include "compiler/middleend/masks_prepare_plan/plan.h"
#include "compiler/middleend/blocks_emit_masks/asset_layout.h"
#include "compiler/middleend/integrated_pipeline/runtime.h"
#include "compiler/middleend/sha256/sha256.h"
#include "backend.h"
#include "compiler/middleend/source_e15/source_e15.h"
#include "frozen.h"
#include "compiler/optimizer/module_bindings/scalar/module.h"
#include "compiler/optimizer/module_bindings/cfg/module.h"
#include "compiler/optimizer/module_bindings/backend/module.h"
#include "compiler/optimizer/module_bindings/regalloc/module.h"
#include "compiler/backend/coff_pe/placement_pe_core_inference/runtime.h"
#include "compiler/backend/coff_pe/placement_pe_core_inference/frozen.h"
#include "compiler/middleend/core_2/frozen.h"
#include "compiler/middleend/core_3/frozen.h"
#include "compiler/backend/coff_pe/pe/runtime.h"
#include "compiler/backend/coff_pe/pe/frozen.h"
#include "compiler/backend/coff_pe/elf/runtime.h"
#include "compiler/backend/coff_pe/elf/frozen.h"
#include "compiler/backend/coff_pe/preprocess_expand_expand_impl/runtime.h"
#include "compiler/backend/coff_pe/preprocess_expand_expand_impl/frozen.h"
#include "compiler/backend/coff_pe/archive_elf_pe_runtime/frozen.h"
#include "compiler/cli/extension_manifest_verify_extensions/extension_manifest.h"
#include "compiler/middleend/core_4/runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
#include <io.h>
#endif
#ifndef _WIN32
#include <unistd.h>
#include <dirent.h>
#endif
#define LEN(a) (sizeof(a)/sizeof((a)[0]))
typedef struct {char path[256];size_t bytes;void*data;} CachedAsset;
typedef struct {CudaRuntime*cuda;const E2Runtime*rt;void*owned[1024];size_t n;int persistent;size_t ncached;CachedAsset cache[256];int automatic,raw,headers,macro_source,links,imports,recover,profile,pool,k5win,k5live,graphs,large,k5regions,full_chart,cooperative,exclusive,chain_ssa,batch_lanes,optimizer_report,all_regions,diagnostic_no_cfg;E2I source_cap,token_cap,parser_window,region_tile,cst_cap,cfg_cap,ssa_local_cap;const char*header_name[64],*header_path[64],*link_path[8],*link_member[8],*import_dll[32],*import_name[32];} IO;
static void*readfile(const char*path,size_t max,size_t*n){FILE*f=fopen(path,"rb");void*p=0;*n=0;if(!f)return 0;if(fseek(f,0,SEEK_END))goto done;long sz=ftell(f);if(sz<1||(unsigned long)sz>max||fseek(f,0,SEEK_SET))goto done;p=malloc((size_t)sz);if(!p||fread(p,1,(size_t)sz,f)!=(size_t)sz){free(p);p=0;goto done;}*n=(size_t)sz;done:fclose(f);return p;}
/* NCC_XR4_BEGIN */
static int xr4_verify_module(void){char got[65];if(ak_sha256_file(XR4_MODULE,got)||strcmp(got,XR4_SHA)){fprintf(stderr,"missing or changed XR4 module: %s\n",XR4_MODULE);return 1;}return 0;}
/* NCC_XR5_BEGIN */
static int xr5_verify_module(void){char got[65];if(ak_sha256_file(XR5_MODULE,got)||strcmp(got,XR5_SHA)){fprintf(stderr,"missing or changed XR5 module: %s\n",XR5_MODULE);return 1;}return 0;}
static int r16_verify_module(void){char got[65];if(ak_sha256_file(R16_MODULE,got)||strcmp(got,R16_SHA)){fprintf(stderr,"missing or changed R16 module: %s\n",R16_MODULE);return 1;}return 0;}
static int r17_verify_module(void){char got[65];if(ak_sha256_file(R17_MODULE,got)||strcmp(got,R17_SHA)){fprintf(stderr,"missing or changed R17 module: %s\n",R17_MODULE);return 1;}return 0;}
static int verify(void){if(xr4_verify_module()||xr5_verify_module()||r16_verify_module()||r17_verify_module())return 1;for(size_t i=0;i<LEN(ak_files);i++){char got[65];if(ak_sha256_file(ak_files[i].path,got)||strcmp(got,ak_files[i].sha)){fprintf(stderr,"missing or changed frozen file: %s expected=%s got=%s\n",ak_files[i].path,ak_files[i].sha,got);return 1;}}printf("verified %zu frozen modules/assets/n",LEN(ak_files));return 0;}
static int open_cuda(IO*x,const char*override,int win,int sched,int defuse,int pe){const char*modules[LEN(ak_modules)+LEN(ba_modules)+LEN(bb_modules)+LEN(bd_modules)+LEN(bg_modules)+LEN(bh_modules)+LEN(bi_modules)+LEN(bk_modules)+1+1+1+1+1];memcpy(modules,ak_modules,sizeof ak_modules);size_t nm=LEN(ak_modules);if(win){for(size_t k=0;k<LEN(ba_modules);k++){char sha[65];if(ak_sha256_file(ba_modules[k],sha)||strcmp(sha,ba_sha[k]))return 1;modules[nm++]=ba_modules[k];}}if(sched){for(size_t k=0;k<LEN(bb_modules);k++){char sha[65];if(ak_sha256_file(bb_modules[k],sha)||strcmp(sha,bb_sha[k]))return 1;modules[nm++]=bb_modules[k];}}if(defuse){for(size_t k=0;k<LEN(bd_modules);k++){char sha[65];if(ak_sha256_file(bd_modules[k],sha)||strcmp(sha,bd_sha[k]))return 1;modules[nm++]=bd_modules[k];}}if(pe==1){for(size_t k=0;k<LEN(bg_modules);k++){char sha[65];if(ak_sha256_file(bg_modules[k],sha)||strcmp(sha,bg_sha[k]))return 1;modules[nm++]=bg_modules[k];}}if(pe==2){for(size_t k=0;k<LEN(bh_modules);k++){char sha[65];if(ak_sha256_file(bh_modules[k],sha)||strcmp(sha,bh_sha[k]))return 1;modules[nm++]=bh_modules[k];}}if(x->raw){for(size_t k=0;k<LEN(bi_modules);k++){char sha[65];if(ak_sha256_file(bi_modules[k],sha)||strcmp(sha,bi_sha[k]))return 1;modules[nm++]=bi_modules[k];}}if(pe&&x->links){for(size_t k=0;k<LEN(bk_modules);k++){char sha[65];if(ak_sha256_file(bk_modules[k],sha)||strcmp(sha,bk_sha[k]))return 1;modules[nm++]=bk_modules[k];}}
 if(x->cooperative){
  char hash[65];
  const char *path="assets/cubin/sm75/agenda_sm75_agenda/agenda.sm75.cubin";
  if(ak_sha256_file(path,hash)||strcmp(hash,"9fb92174603a305009b3471aacc2b01afe8f54b92e344ecf57bd5709d2fde290")){
   fprintf(stderr,"missing or changed cooperative CUDA module\n");
   return 1;
  }
  modules[nm++]=path;
 }
 if(xr4_verify_module())return 1;modules[nm++]=XR4_MODULE;if(xr5_verify_module())return 1;modules[nm++]=XR5_MODULE;if(r16_verify_module())return 1;modules[nm++]=R16_MODULE;if(r17_verify_module())return 1;modules[nm++]=R17_MODULE;
 int rc=open_cuda_runtime(&x->cuda,modules,nm,override,0);if(rc){fprintf(stderr,"CUDA module load failed: %d (no fallback)\n",rc);return rc;}x->rt=cuda_device_runtime(x->cuda);
 if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr4_init")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr4_context")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr4_propose")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr4_commit")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr4_report")))return rc;
 if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_init")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_header")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_rank")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_index")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_edges")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_propose")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_reach")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_validate")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_flags")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_scan")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_clear_output")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_pack")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_commit_rows")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_commit_meta")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_xr5_report")))return rc;
 if((rc=resolve_cuda_kernel(x->cuda,"ncc_r15_isel")))return rc;
 if((rc=resolve_cuda_kernel(x->cuda,"ncc_r15_isel_report")))return rc;
 if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_rotate_plan")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_rotate_commit")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_rotate_report")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_lower_mask")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_lower_restore")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_encode_mask")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_encode_restore")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_rotate_changed")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_encoded_report")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_mir_select")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_mir_commits")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_mir_report")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_ra_probe")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_ra_report")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r16_ra_teacher_capture")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r17_ra_propose")))return rc;if((rc=resolve_cuda_kernel(x->cuda,"ncc_r17_ra_report")))return rc;
 /* NCC_XR5_END */
 /* NCC_XR4_END */
 if(x->chain_ssa&&(rc=enable_cuda_ssa_chaining(x->cuda)))return rc;
 if(x->graphs&&(rc=enable_cuda_graphs(x->cuda))){fprintf(stderr,"CUDA graph setup failed: %d (no fallback)\n",rc);return rc;}
 if(x->pool&&(rc=enable_cuda_memory_pool(x->cuda,128u*1024u*1024u)))return rc;
 if(x->cooperative){
  rc=enable_cuda_agendas(x->cuda);
  if(rc){fprintf(stderr,"cooperative frontend setup failed: %d\n",rc);return rc;}
  printf("cooperative CUDA chart and forest enabled\n");
 }
 if(x->batch_lanes){rc=enable_cuda_batch_lanes(x->cuda,(unsigned)x->batch_lanes);if(rc){fprintf(stderr,"D512 batch lane setup failed: %d\n",rc);return rc;}printf("D512 independent lanes=%d\n",x->batch_lanes);}
 for(size_t i=0;i<LEN(ak_entries);i++){rc=resolve_cuda_kernel(x->cuda,ak_entries[i]);if(rc){fprintf(stderr,"CUDA entry unresolved: %s (%d)\n",ak_entries[i],rc);return rc;}}if(win)for(size_t k=0;k<LEN(ba_entries);k++)if((rc=resolve_cuda_kernel(x->cuda,ba_entries[k])))return rc;if(sched)for(size_t k=0;k<LEN(bb_entries);k++)if((rc=resolve_cuda_kernel(x->cuda,bb_entries[k])))return rc;if(defuse)for(size_t k=0;k<LEN(bd_entries);k++)if((rc=resolve_cuda_kernel(x->cuda,bd_entries[k])))return rc;if(pe==1)for(size_t k=0;k<LEN(bg_entries);k++)if((rc=resolve_cuda_kernel(x->cuda,bg_entries[k])))return rc;if(pe==2)for(size_t k=0;k<LEN(bh_entries);k++)if((rc=resolve_cuda_kernel(x->cuda,bh_entries[k])))return rc;if(x->raw)for(size_t k=0;k<LEN(bi_entries);k++)if((rc=resolve_cuda_kernel(x->cuda,bi_entries[k])))return rc;if(pe&&x->links)for(size_t k=0;k<LEN(bk_entries);k++)if((rc=resolve_cuda_kernel(x->cuda,bk_entries[k])))return rc;printf("resolved %zu required entries in %zu modules\n",LEN(ak_entries)+(win?LEN(ba_entries):0)+(sched?LEN(bb_entries):0)+(defuse?LEN(bd_entries):0)+(pe==1?LEN(bg_entries):pe==2?LEN(bh_entries):0)+(x->raw?LEN(bi_entries):0)+(pe&&x->links?LEN(bk_entries):0),nm);return 0;}
static void* reserve(IO*x,size_t n){void*d=0;if(x->n==LEN(x->owned)||!n||x->rt->alloc(x->rt->user,&d,n))return 0;x->owned[x->n++]=d;return d;}
static void* upload(IO*x,const void*buf,size_t n){void*d=reserve(x,n);if(!d||cuda_upload(x->cuda,d,buf,n))return 0;return d;}
static void*asset_uncached(IO*x,const char*path,size_t n){
 size_t sz;void*p=readfile(path,n,&sz),*d=0;
 if(p&&sz==n){
  /* Hash the bytes that will actually be uploaded once. The previous path
   * performed a second file read and a second SHA-256 pass for extension
   * assets, even though the first pass already covered the exact bytes. */
  AkSHA256 s;unsigned char h[32];char hex[65];
  static const char digits[]="0123456789abcdef";
  ak_sha256_init(&s);ak_sha256_update(&s,p,n);ak_sha256_final(&s,h);
  for(size_t i=0;i<32;i++){hex[2*i]=digits[h[i]>>4];hex[2*i+1]=digits[h[i]&15];}
  hex[64]=0;
  for(size_t i=0;i<LEN(ak_files);i++)
   if(!strcmp(path,ak_files[i].path)&&!strcmp(hex,ak_files[i].sha)){d=upload(x,p,n);break;}
  if(!d)for(size_t i=0;i<LEN(ext_files);i++)
   if(!strcmp(path,ext_files[i].path)&&!strcmp(hex,ext_files[i].sha)){d=upload(x,p,n);break;}
 }
 free(p);return d;
}

/* Assets are immutable verified numerical tables. The persistent owner is
 * disjoint from per-job scratch, source and output allocations. */
static void*asset(IO*x,const char*path,size_t n){
 if(!x->persistent)return asset_uncached(x,path,n);
 for(size_t i=0;i<x->ncached;i++)if(!strcmp(path,x->cache[i].path))return n==x->cache[i].bytes?x->cache[i].data:NULL;
 if(x->ncached>=LEN(x->cache)||strlen(path)>=sizeof x->cache[0].path)return NULL;
 void*d=asset_uncached(x,path,n);if(!d)return NULL;
 if(!x->n||x->owned[x->n-1]!=d)return NULL;
 x->n--;CachedAsset*a=x->cache+x->ncached++;strcpy(a->path,path);a->bytes=n;a->data=d;return d;
}

static int load_r13(IO*x,FunctionDecisionAssets*a){
 a->bank.K=750;a->bank.L=511;a->bank.M=460;a->bank.R=12;
 a->bank.pattern=asset(x,"assets/transformation_banks/bank_first_kinds/assets/pattern.i64",3066000);if(!a->bank.pattern)return 1;
 a->bank.roles=asset(x,"assets/transformation_banks/bank_first_kinds/assets/roles.i64",3066000);if(!a->bank.roles)return 1;
 a->bank.types=asset(x,"assets/transformation_banks/bank_first_kinds/assets/kinds.i64",3066000);if(!a->bank.types)return 1;
 a->bank.first=asset(x,"assets/transformation_banks/bank_first_kinds/assets/first.i64",72000);if(!a->bank.first)return 1;
 a->bank.length=asset(x,"assets/transformation_banks/bank_first_kinds/assets/length.i64",6000);if(!a->bank.length)return 1;
 a->bank.target=asset(x,"assets/transformation_banks/bank_first_kinds/assets/target.i64",2760000);if(!a->bank.target)return 1;
 a->bank.target_roles=asset(x,"assets/transformation_banks/bank_first_kinds/assets/target_roles.i64",2760000);if(!a->bank.target_roles)return 1;
 a->bank.outlength=asset(x,"assets/transformation_banks/bank_first_kinds/assets/outlen.i64",6000);if(!a->bank.outlength)return 1;
 a->bank.locator_w0=asset(x,"assets/weights/bank_first_kinds/assets/locator_0.weight.f32",196608);if(!a->bank.locator_w0)return 1;
 a->bank.locator_b0=asset(x,"assets/weights/bank_first_kinds/assets/locator_0.bias.f32",768);if(!a->bank.locator_b0)return 1;
 a->bank.locator_w1=asset(x,"assets/weights/bank_first_kinds/assets/locator_2.weight.f32",768);if(!a->bank.locator_w1)return 1;
 a->bank.locator_b1=asset(x,"assets/weights/bank_first_kinds/assets/locator_2.bias.f32",4);if(!a->bank.locator_b1)return 1;
 a->bank.selector_w0=asset(x,"assets/weights/bank_first_kinds/assets/selector_0.weight.f32",393216);if(!a->bank.selector_w0)return 1;
 a->bank.selector_b0=asset(x,"assets/weights/bank_first_kinds/assets/selector_0.bias.f32",1536);if(!a->bank.selector_b0)return 1;
 a->bank.selector_w1=asset(x,"assets/weights/bank_first_kinds/assets/selector_2.weight.f32",1152000);if(!a->bank.selector_w1)return 1;
 a->bank.selector_b1=asset(x,"assets/weights/bank_first_kinds/assets/selector_2.bias.f32",3000);if(!a->bank.selector_b1)return 1;
 a->features=asset(x,"assets/weights/memory_cfg_placement_alternative/assets/features.f4",4096);if(!a->features)return 1;
 a->queries=asset(x,"assets/transformation_banks/memory_cfg_placement_alternative/assets/query.i8",16352);if(!a->queries)return 1;
 a->kinds=asset(x,"assets/transformation_banks/memory_cfg_placement_alternative/assets/kind.i8",16352);if(!a->kinds)return 1;
 a->lengths=asset(x,"assets/transformation_banks/memory_cfg_placement_alternative/assets/length.i8",32);if(!a->lengths)return 1;
 a->expected=asset(x,"assets/transformation_banks/memory_cfg_placement_alternative/assets/expected.i8",14720);if(!a->expected)return 1;
 a->expected_lengths=asset(x,"assets/transformation_banks/memory_cfg_placement_alternative/assets/expected_len.i8",32);if(!a->expected_lengths)return 1;
 a->alternative=asset(x,"assets/transformation_banks/memory_cfg_placement_alternative/assets/alternative.i8",14720);if(!a->alternative)return 1;
 a->alternative_lengths=asset(x,"assets/transformation_banks/memory_cfg_placement_alternative/assets/alternative_len.i8",32);if(!a->alternative_lengths)return 1;
 return 0;
}

static int load_k5(IO*x,GraphRewriteAssets*a){
 a->root.C=657;a->root.K=150;a->dest.C=657;
 a->root.kind=asset(x,"assets/transformation_banks/native_e8/assets/root_kind.i64",162936);if(!a->root.kind)return 1;
 a->root.literal=asset(x,"assets/transformation_banks/native_e8/assets/root_literal.i64",162936);if(!a->root.literal)return 1;
 a->root.same=asset(x,"assets/transformation_banks/native_e8/assets/root_same.i64",162936);if(!a->root.same)return 1;
 a->root.widths=asset(x,"assets/transformation_banks/native_e8/assets/root_widths.i64",21024);if(!a->root.widths)return 1;
 a->root.bucket=asset(x,"assets/transformation_banks/native_e8/assets/root_bucket.i64",14400);if(!a->root.bucket)return 1;
 a->dest.kind=a->root.kind;
 a->dest.literal=a->root.literal;
 a->dest.same=a->root.same;
 a->dest.widths=a->root.widths;
 a->dest.length=asset(x,"assets/transformation_banks/native_e9/assets/root_length.i64",5256);if(!a->dest.length)return 1;
 a->dest.dst=asset(x,"assets/transformation_banks/native_e9/assets/root_dst.i64",504576);if(!a->dest.dst)return 1;
 a->full.C=780;
 a->full.op=asset(x,"assets/transformation_banks/native_e8/assets/full_op.i64",199680);if(!a->full.op)return 1;
 a->full.ref=asset(x,"assets/transformation_banks/native_e8/assets/full_ref.i64",399360);if(!a->full.ref)return 1;
 a->full.fixed=asset(x,"assets/transformation_banks/native_e8/assets/full_fixed.i64",199680);if(!a->full.fixed)return 1;
 a->full.val=asset(x,"assets/transformation_banks/native_e8/assets/full_val.i64",199680);if(!a->full.val)return 1;
 a->full.out=asset(x,"assets/transformation_banks/native_e8/assets/full_out.i64",199680);if(!a->full.out)return 1;
 a->full.widths=asset(x,"assets/transformation_banks/native_e8/assets/full_widths.i64",24960);if(!a->full.widths)return 1;
 a->full.act=asset(x,"assets/transformation_banks/native_e8/assets/full_act.i64",199680);if(!a->full.act)return 1;
 a->full.alias=asset(x,"assets/transformation_banks/native_e8/assets/full_alias.i64",199680);if(!a->full.alias)return 1;
 a->full.newop=asset(x,"assets/transformation_banks/native_e8/assets/full_newop.i64",199680);if(!a->full.newop)return 1;
 a->full.newref=asset(x,"assets/transformation_banks/native_e8/assets/full_newref.i64",399360);if(!a->full.newref)return 1;
 a->full.nu=asset(x,"assets/transformation_banks/native_e8/assets/full_nu.i64",199680);if(!a->full.nu)return 1;
 a->full.nr=asset(x,"assets/transformation_banks/native_e8/assets/full_nr.i64",399360);if(!a->full.nr)return 1;
 a->full.lv=asset(x,"assets/transformation_banks/native_e8/assets/full_lv.i64",199680);if(!a->full.lv)return 1;
 a->slice.C=2707;
 a->slice.op=asset(x,"assets/transformation_banks/native_e8/assets/slice_op.i64",692992);if(!a->slice.op)return 1;
 a->slice.ref=asset(x,"assets/transformation_banks/native_e8/assets/slice_ref.i64",1385984);if(!a->slice.ref)return 1;
 a->slice.fixed=asset(x,"assets/transformation_banks/native_e8/assets/slice_fixed.i64",692992);if(!a->slice.fixed)return 1;
 a->slice.val=asset(x,"assets/transformation_banks/native_e8/assets/slice_val.i64",692992);if(!a->slice.val)return 1;
 a->slice.out=asset(x,"assets/transformation_banks/native_e8/assets/slice_out.i64",692992);if(!a->slice.out)return 1;
 a->slice.widths=asset(x,"assets/transformation_banks/native_e8/assets/slice_widths.i64",86624);if(!a->slice.widths)return 1;
 a->slice.act=asset(x,"assets/transformation_banks/native_e8/assets/slice_act.i64",692992);if(!a->slice.act)return 1;
 a->slice.alias=asset(x,"assets/transformation_banks/native_e8/assets/slice_alias.i64",692992);if(!a->slice.alias)return 1;
 a->slice.newop=asset(x,"assets/transformation_banks/native_e8/assets/slice_newop.i64",692992);if(!a->slice.newop)return 1;
 a->slice.newref=asset(x,"assets/transformation_banks/native_e8/assets/slice_newref.i64",1385984);if(!a->slice.newref)return 1;
 a->slice.nu=asset(x,"assets/transformation_banks/native_e8/assets/slice_nu.i64",692992);if(!a->slice.nu)return 1;
 a->slice.nr=asset(x,"assets/transformation_banks/native_e8/assets/slice_nr.i64",1385984);if(!a->slice.nr)return 1;
 a->slice.lv=asset(x,"assets/transformation_banks/native_e8/assets/slice_lv.i64",692992);if(!a->slice.lv)return 1;
 a->root_net.input=3350;a->root_net.hidden=128;a->root_net.hidden2=128;a->root_net.classes=643;
 a->root_net.w0=asset(x,"assets/weights/native_e8/assets/root_net.0.weight.f32",1715200);if(!a->root_net.w0)return 1;
 a->root_net.b0=asset(x,"assets/weights/native_e8/assets/root_net.0.bias.f32",512);if(!a->root_net.b0)return 1;
 a->root_net.nw=asset(x,"assets/weights/native_e8/assets/root_net.1.weight.f32",512);if(!a->root_net.nw)return 1;
 a->root_net.nb=asset(x,"assets/weights/native_e8/assets/root_net.1.bias.f32",512);if(!a->root_net.nb)return 1;
 a->root_net.w1=asset(x,"assets/weights/native_e8/assets/root_net.3.weight.f32",65536);if(!a->root_net.w1)return 1;
 a->root_net.b1=asset(x,"assets/weights/native_e8/assets/root_net.3.bias.f32",512);if(!a->root_net.b1)return 1;
 a->root_net.w2=asset(x,"assets/weights/native_e8/assets/root_net.5.weight.f32",329216);if(!a->root_net.w2)return 1;
 a->root_net.b2=asset(x,"assets/weights/native_e8/assets/root_net.5.bias.f32",2572);if(!a->root_net.b2)return 1;
 a->full_net.input=4513;a->full_net.hidden=192;a->full_net.hidden2=128;a->full_net.classes=762;
 a->full_net.w0=asset(x,"assets/weights/native_e8/assets/full_net.0.weight.f32",3465984);if(!a->full_net.w0)return 1;
 a->full_net.b0=asset(x,"assets/weights/native_e8/assets/full_net.0.bias.f32",768);if(!a->full_net.b0)return 1;
 a->full_net.nw=asset(x,"assets/weights/native_e8/assets/full_net.1.weight.f32",768);if(!a->full_net.nw)return 1;
 a->full_net.nb=asset(x,"assets/weights/native_e8/assets/full_net.1.bias.f32",768);if(!a->full_net.nb)return 1;
 a->full_net.w1=asset(x,"assets/weights/native_e8/assets/full_net.3.weight.f32",98304);if(!a->full_net.w1)return 1;
 a->full_net.b1=asset(x,"assets/weights/native_e8/assets/full_net.3.bias.f32",512);if(!a->full_net.b1)return 1;
 a->full_net.w2=asset(x,"assets/weights/native_e8/assets/full_net.5.weight.f32",390144);if(!a->full_net.w2)return 1;
 a->full_net.b2=asset(x,"assets/weights/native_e8/assets/full_net.5.bias.f32",3048);if(!a->full_net.b2)return 1;
 a->slice_net.input=4513;a->slice_net.hidden=192;a->slice_net.hidden2=128;a->slice_net.classes=2673;
 a->slice_net.w0=asset(x,"assets/weights/native_e8/assets/slice_net.0.weight.f32",3465984);if(!a->slice_net.w0)return 1;
 a->slice_net.b0=asset(x,"assets/weights/native_e8/assets/slice_net.0.bias.f32",768);if(!a->slice_net.b0)return 1;
 a->slice_net.nw=asset(x,"assets/weights/native_e8/assets/slice_net.1.weight.f32",768);if(!a->slice_net.nw)return 1;
 a->slice_net.nb=asset(x,"assets/weights/native_e8/assets/slice_net.1.bias.f32",768);if(!a->slice_net.nb)return 1;
 a->slice_net.w1=asset(x,"assets/weights/native_e8/assets/slice_net.3.weight.f32",98304);if(!a->slice_net.w1)return 1;
 a->slice_net.b1=asset(x,"assets/weights/native_e8/assets/slice_net.3.bias.f32",512);if(!a->slice_net.b1)return 1;
 a->slice_net.w2=asset(x,"assets/weights/native_e8/assets/slice_net.5.weight.f32",1368576);if(!a->slice_net.w2)return 1;
 a->slice_net.b2=asset(x,"assets/weights/native_e8/assets/slice_net.5.bias.f32",10692);if(!a->slice_net.b2)return 1;
 return 0;}
static int catalog(IO*x,const unsigned char*src,size_t n,int win,E17BIPreprocess*out){
 enum{MAX=1048576,NAME=256};E2I files=1+x->headers,len[65]={0};unsigned char names[65*NAME]={0};void*data[65]={0};size_t stride=n,total=n;int rc=1;unsigned char*raw=NULL;
 if(!n||n>MAX)return 1;data[0]=(void*)src;len[0]=(E2I)n;
 for(int j=0;j<x->headers;j++){const char*name=x->header_name[j];size_t z=strlen(name),sz=0;if(!z||z>=NAME)goto done;for(int k=0;k<j;k++)if(!strcmp(name,x->header_name[k]))goto done;memcpy(names+(j+1)*NAME,name,z);data[j+1]=readfile(x->header_path[j],MAX,&sz);if(!data[j+1])goto done;len[j+1]=(E2I)sz;if(sz>stride)stride=sz;if(total>MAX-sz)goto done;total+=sz;}
 /* Allow repeated includes within a bounded flat workspace. Expansion is
  * device-side and fails closed if this conservative bound is exhausted. */
 /* Reserve macro expansion bytes in PP_BYTES (currently 1 MiB). */
 E2I flat=(E2I)total*4+4096;if(flat<2048)flat=2048;if(flat>MAX-65536)flat=MAX-65536;
 raw=calloc((size_t)files,stride);if(!raw)goto done;for(E2I j=0;j<files;j++)memcpy(raw+(size_t)j*stride,data[j],(size_t)len[j]);
 void*d=upload(x,raw,(size_t)files*stride),*l=upload(x,len,(size_t)files*sizeof(E2I)),*nm=upload(x,names,(size_t)files*NAME);if(d&&l&&nm)rc=e17bk_preprocess(x->rt,d,l,nm,files,(E2I)stride,flat,x->source_cap?x->source_cap:512,win,out);
 done:for(int j=1;j<files;j++)free(data[j]);free(raw);return rc;}
/* Explicit prebuilt objects are input data. No parsing/relocation on host.
 * Metadata below are allocation bounds, not decoded symbol/section counts. */
static int load_link_object(IO*x,const char*path,const char*member,int win,E2Compilation*c){size_t n;void*p=readfile(path,member?4194304:262144,&n);if(!p)return 1;E2I size=(E2I)n,cap=member&&size>262144?262144:size;unsigned st=0;unsigned char valid=1;memset(c,0,sizeof *c);c->object.B=1;c->object.capacity=cap;void*d=upload(x,p,n);free(p);if(!d)return 1;
 if(member){E2I en=(E2I)strlen(member);if(en<1||en>255)return 1;void*nm=upload(x,member,(size_t)en);E2I*off=reserve(x,8);c->object.bytes=reserve(x,(size_t)cap);c->object.count=reserve(x,8);c->object.valid=reserve(x,1);c->object.status=reserve(x,4);if(!nm||!off||!c->object.bytes||!c->object.count||!c->object.valid||!c->object.status)return 1;
 void*find[]={&size,&cap,&en,&d,&nm,&off,&c->object.count,&c->object.valid,&c->object.status};if(x->rt->launch(x->rt->user,"ncc_bk_archive_find",1,1,find))return 1;void*copy[]={&cap,&d,&off,&c->object.count,&c->object.status,&c->object.bytes};if(x->rt->launch(x->rt->user,"ncc_bk_archive_copy",(unsigned)cap,1,copy))return 1;
 }else{c->object.bytes=d;c->object.count=upload(x,&size,8);c->object.valid=upload(x,&valid,1);c->object.status=upload(x,&st,4);if(!c->object.count||!c->object.valid||!c->object.status)return 1;}
 c->completed=5;if(win){c->symbols.S=cap/18;c->symbols.NR=cap/10;c->machine.M=cap/10;c->machine.F=cap/12;}return 0;}
static void*import_catalog(IO*x){unsigned char rows[32*256]={0};for(int j=0;j<x->imports;j++){size_t dn=strlen(x->import_dll[j]),fn=strlen(x->import_name[j]);if(!dn||dn>=128||!fn||fn>=128)return NULL;memcpy(rows+j*256,x->import_dll[j],dn);memcpy(rows+j*256+128,x->import_name[j],fn);}return upload(x,rows,(size_t)x->imports*256);}
static int clear_job(IO*x){int rc=x->rt?x->rt->sync(x->rt->user):0;while(x->n){int r=x->rt->release(x->rt->user,x->owned[--x->n]);if(!rc)rc=r;}return rc;}
static int close_cuda(IO*x){int rc=clear_job(x);while(x->ncached){int r=x->rt->release(x->rt->user,x->cache[--x->ncached].data);if(!rc)rc=r;}if(x->cuda){int r=close_cuda_runtime(x->cuda);if(!rc)rc=r;}return rc;}
static double wall_seconds(void);
/* Diagnostic only: inspect rejected declarations, after final rejection.
 * No readback or host decisions on successful production compilation. */
static void explain_declarations(IO *io,const PlannedSourceCompilation *source){
 const FrontendResult *f=&source->front; E2I ac=0,tc=0;
 unsigned sigst=0,staticst=0;
 if(cuda_download(io->cuda,&ac,f->ast.count,8)||cuda_download(io->cuda,&tc,f->lex.count,8)||
    cuda_download(io->cuda,&sigst,source->analysis.sig.status,4)||
    cuda_download(io->cuda,&staticst,source->static_data.status,4)||
    ac<1||ac>f->ast.N||ac>250000||tc<1||tc>f->lex.T||tc>125000||(!sigst&&!staticst))return;
 E2I *nodes=malloc((size_t)ac*9*8),*lex=malloc((size_t)tc*4*8),*sig=malloc((size_t)ac*10*8),*st=malloc((size_t)ac*7*8),*types=malloc((size_t)ac*9*8);
 if(!nodes||!lex||!sig||!st||!types)goto finish;
 if(cuda_download(io->cuda,nodes,f->ast.nodes,(size_t)ac*9*8)||cuda_download(io->cuda,lex,f->lex.rows,(size_t)tc*4*8)||cuda_download(io->cuda,sig,source->analysis.sig.rows,(size_t)ac*10*8)||cuda_download(io->cuda,st,source->static_data.rows,(size_t)ac*7*8)||cuda_download(io->cuda,types,source->analysis.fp.types,(size_t)ac*9*8))goto finish;
 for(E2I i=0;i<ac;i++){
  E2I *n=nodes+9*i,*s=sig+10*i,*d=st+7*i,*t=types+9*i;
  if(!(sigst&&s[0]&&!s[2])&&!(staticst&&d[0]&&!d[1]))continue;
  E2I tok=n[1],lo=n[2],hi=n[3];
  fprintf(stderr,"rejected %s%s AST=%lld token=%lld name_bytes=%lld:%lld span_bytes=%lld:%lld type_valid=%lld type=%lld qualifiers=%lld params=%lld variadic=%lld static=%lld external=%lld\n",
   sigst&&s[0]&&!s[2]?"signature":"",staticst&&d[0]&&!d[1]?"static-data":"",(long long)i,(long long)tok,
   (long long)(tok>=0&&tok<tc?lex[4*tok]:-1),(long long)(tok>=0&&tok<tc?lex[4*tok+1]:-1),
   (long long)(lo>=0&&lo<tc?lex[4*lo]:-1),(long long)(hi>0&&hi<=tc?lex[4*(hi-1)+1]:-1),
   (long long)t[0],(long long)t[1],(long long)t[3],(long long)s[8],(long long)s[5],(long long)s[3],(long long)s[4]);
 }
 finish:free(nodes);free(lex);free(sig);free(st);free(types);
}
/* Only inspect status words after the device has rejected the final object. */
static void explain_rejection(IO *io,const E17AUSource *unit,unsigned status){
 const PlannedSourceCompilation *source=e17au_source_compilation(unit);
 const E2FinalSSA *final=e17au_source_final(unit);
 if(status&(1u<<20))fprintf(stderr,"Win64 source gate rejected a token or span\n");
 if(status&4u)fprintf(stderr,"SSA acceptance check failed\n");
 if(status&8u)fprintf(stderr,"SSA counts exceed the packet bounds\n");
 if(source&&(status&1u)){
  fprintf(stderr,"Plan producer rejected (bit 1)\n");
  E2I partition=0;
  if(!cuda_download(io->cuda,&partition,source->front.partition.status,sizeof partition))
   fprintf(stderr,"parser partition status %lld (expected 1)\n",(long long)partition);
  if(partition!=1){
   const SyntaxPartition *p=&source->front.partition;
   if(p->B==1&&p->windows>0&&p->windows<=125000&&p->reports){
    E2I *rep=malloc((size_t)p->windows*6*8);
    if(rep&&!cuda_download(io->cuda,rep,p->reports,(size_t)p->windows*6*8))
     for(E2I k=0;k<p->windows;k++){E2I *v=rep+6*k;if(v[2]||v[1]>v[0])fprintf(stderr,"partition window %lld tokens %lld:%lld active=%lld local_status=%lld local_cst=%lld top_level=%lld\n",(long long)k,(long long)v[0],(long long)v[1],(long long)v[2],(long long)v[3],(long long)v[4],(long long)v[5]);}
    free(rep);
   }
  }
  const E2I *counts[]={source->front.lex.count,source->front.partition.count,source->front.ast.count};
  const char *countnames[]={"tokens","CST","AST"};
  for(size_t k=0;k<LEN(counts);k++){
   E2I n=-1;
   if(counts[k]&&!cuda_download(io->cuda,&n,counts[k],sizeof n))
    fprintf(stderr,"%s count %lld\n",countnames[k],(long long)n);
  }
  const unsigned *words[]={source->front.meta.status,source->front.token.status,
   source->front.ast.status,source->front.structure.status,source->analysis.layout.status,
   source->analysis.sig.status,source->expressions.status,source->static_data.status,source->plan.status};
  const char *names[]={"metadata","tokens","AST","structure","layout","signatures",
                       "expressions","static data","semantic plan"};
  for(size_t k=0;k<LEN(words);k++){
   unsigned word=0;
   if(words[k]&&!cuda_download(io->cuda,&word,words[k],sizeof word))
    fprintf(stderr,"%s status 0x%x\n",names[k],word);
  }
 }
 if(source&&(status&1u))explain_declarations(io,source);
 if(source&&(status&2u)){
  const E2Plan *bounded=e17au_source_plan(unit);
  E2I actual[6]={0},gated[6]={0};
  if(bounded&&source->plan.plan.counts&&!cuda_download(io->cuda,actual,source->plan.plan.counts,sizeof actual)&&!cuda_download(io->cuda,gated,bounded->counts,sizeof gated)){
   fprintf(stderr,"Plan counts actual: blocks=%lld functions=%lld variables=%lld events=%lld edges=%lld units=%lld\n",(long long)actual[0],(long long)actual[1],(long long)actual[2],(long long)actual[3],(long long)actual[4],(long long)actual[5]);
   fprintf(stderr,"Plan capacity: blocks=%lld functions=%lld variables=%lld events=%lld edges=%lld units=%lld\n",(long long)bounded->K,(long long)bounded->F,(long long)bounded->V,(long long)bounded->E,(long long)bounded->G,(long long)bounded->A);
   if(actual[0]>0&&gated[0]==0)fprintf(stderr,"Plan capacity gate rejected counts before SSA validation\n");
  }
 }
 if(final&&(status&2u)){
  unsigned word=0;
  fprintf(stderr,"SSA producer rejected (bit 2)\n");
  if(!cuda_download(io->cuda,&word,final->ssa.producer,sizeof word))
   fprintf(stderr,"SSA status 0x%x\n",word);
 }
}
#include "ssa_trace.h"
/* Optional post-compilation research capture. Never supplies compilation input. */
static int xxtrace_blob(IO*x,const char*dir,int unit,const char*name,const void*src,size_t n){
 char path[4096];int k=snprintf(path,sizeof path,"%s/unit%d_%s",dir,unit,name);if(k<0||(size_t)k>=sizeof path||n>128u*1024u*1024u||(!src&&n)){fprintf(stderr,"xxhash blob rejected %s bytes=%llu src=%p\n",name,(unsigned long long)n,src);return 1;}
 unsigned char *buf=malloc(n?n:1);if(!buf)return 1;int rc=n?cuda_download(x->cuda,buf,src,n):0;
 if(!rc){FILE*f=fopen(path,"wb");if(!f)rc=1;else{if(fwrite(buf,1,n,f)!=n)rc=1;if(fclose(f))rc=1;if(rc)remove(path);}}if(rc)fprintf(stderr,"xxhash blob failed %s bytes=%llu rc=%d\n",name,(unsigned long long)n,rc);free(buf);return rc;
}
static int xxtrace_ssa(IO*x,const char*dir,int unit,const char*prefix,const E2SSA*s){
 if(!s||s->B!=1||s->C<1||s->C>1000000||s->E<0||s->E>s->C||s->K<1||s->K>4096||s->P<0||s->P>1000000)return 1;
 E2I ct[8];if(cuda_download(x->cuda,ct,s->counts,sizeof ct)||ct[0]<0||ct[0]>s->C)return 1;size_t n=(size_t)ct[0];char key[100];int rc=0;
 #define XXS(name,ptr,bytes) do{snprintf(key,sizeof key,"%s_%s",prefix,name);rc|=xxtrace_blob(x,dir,unit,key,ptr,bytes);}while(0)
 XXS("counts.i64",s->counts,64);XXS("rows.i64",s->rows,n*7*8);XXS("args.i64",s->args,n*32*8);XXS("live.u8",s->live,n);XXS("mem.i64",s->mem,n*8);XXS("call.i64",s->call,n*8);XXS("targets.i64",s->targets,n*2*8);XXS("blocks.i64",s->blocks,(size_t)s->K*4*8);XXS("edges.i64",s->edges,(size_t)s->G*2*8);XXS("order.i64",s->order,(size_t)s->E*8);XXS("phi.i64",s->phi,(size_t)s->P*3*8);
 #undef XXS
 return rc;
}
static void xxtrace_compilation(IO*x,int unit,const E2FinalSSA*before,const E2Compilation*c){
 const char*dir=getenv("NCC_XXHASH_TRACE_DIR");if(!dir||!*dir)return;int rc=0;const E2Result*r=&c->allocated;E2I m=0,p=0;
 if(r->B!=1||r->V<1||r->V>3000000||cuda_download(x->cuda,&m,r->count,8)||cuda_download(x->cuda,&p,r->phys_count,8)||m<0||m>r->O||p<0||p>r->H){fprintf(stderr,"xxhash diagnostic: invalid counts\n");return;}
 E2I bc[8]={0},ac[8]={0};
 if(before&&before->ssa.counts)cuda_download(x->cuda,bc,before->ssa.counts,sizeof bc);
 if(c->final.ssa.counts)cuda_download(x->cuda,ac,c->final.ssa.counts,sizeof ac);
 fprintf(stderr,"xxhash diagnostic counts: before C=%lld P=%lld V=%lld; after C=%lld P=%lld V=%lld; MIR=%lld physical=%lld\n",(long long)bc[0],(long long)bc[4],(long long)bc[2],(long long)ac[0],(long long)ac[4],(long long)ac[2],(long long)m,(long long)p);
 rc|=xxtrace_ssa(x,dir,unit,"before",before?&before->ssa:NULL);rc|=xxtrace_ssa(x,dir,unit,"after",&c->final.ssa);
 if(before&&before->active)rc|=xxtrace_blob(x,dir,unit,"before_active.u8",before->active,(size_t)bc[0]);
 if(c->final.active)rc|=xxtrace_blob(x,dir,unit,"after_active.u8",c->final.active,(size_t)ac[0]);
 if(before&&before->lp)rc|=xxtrace_blob(x,dir,unit,"before_lp.i64",before->lp,(size_t)(before->ssa.K+1)*8);
 if(before&&before->rep)rc|=xxtrace_blob(x,dir,unit,"before_rep.i64",before->rep,(size_t)bc[0]*8);
 #define XXM(name,ptr,bytes) rc|=xxtrace_blob(x,dir,unit,name,ptr,bytes)
 XXM("mir_headers.i64",r->headers,(size_t)m*16*8);XXM("mir_operands.i64",r->operands,(size_t)m*14*8);XXM("homes.i64",r->home,(size_t)r->V*8);XXM("owners.i64",r->owner,(size_t)r->V*8);XXM("width.i64",r->width,(size_t)r->V*8);XXM("bank.i64",r->bank,(size_t)r->V*8);XXM("begin.i64",r->begin,(size_t)r->V*8);XXM("end.i64",r->end,(size_t)r->V*8);XXM("frame.i64",r->frame,(size_t)r->F*8);XXM("saved.i64",r->saved,(size_t)r->F*8);XXM("physical_headers.i64",r->phys_headers,(size_t)p*16*8);XXM("physical_operands.i64",r->phys_operands,(size_t)p*14*8);XXM("machine_fn_size.i64",c->machine.fn_size,(size_t)r->F*8);XXM("machine_fn_offsets.i64",c->machine.fn_offsets,(size_t)(r->F+1)*8);
 XXM("machine_count.i64",c->machine.count,8);XXM("machine_headers.i64",c->machine.headers,(size_t)c->machine.M*8*8);XXM("machine_operands.i64",c->machine.operands,(size_t)c->machine.M*21*8);XXM("machine_text.u8",c->machine.text,(size_t)c->machine.TEXT);
 #undef XXM
 fprintf(stderr,"xxhash diagnostic: %s; MIR=%lld physical=%lld V=%lld F=%lld\n",rc?"incomplete":"complete",m,p,r->V,r->F);
}

static int profile_phase(IO*x,const char*name,double*start){if(!x->profile)return 0;int rc=x->rt->sync(x->rt->user);double now=wall_seconds();printf("profile phase=%s seconds=%.6f\n",name,now-*start);*start=now;return rc;}
static void profile_stats(IO*x){if(!x->profile||!x->cuda)return;CudaRuntimeStats s;if(!read_cuda_runtime_stats(x->cuda,&s,1))printf("profile counters launches=%llu allocations=%llu allocated_bytes=%llu releases=%llu syncs=%llu lookup_probes=%llu cache_misses=%llu h2d_calls=%llu h2d_bytes=%llu d2h_calls=%llu d2h_bytes=%llu d2d_calls=%llu d2d_bytes=%llu driver_allocations=%llu driver_releases=%llu pool_hits=%llu pool_cached_bytes=%llu graph_captures=%llu graph_replays=%llu graph_kernel_replays=%llu\n",s.launches,s.allocations,s.allocated_bytes,s.releases,s.syncs,s.lookup_probes,s.cache_misses,s.h2d_calls,s.h2d_bytes,s.d2h_calls,s.d2h_bytes,s.d2d_calls,s.d2d_bytes,s.driver_allocations,s.driver_releases,s.pool_hits,s.pool_cached_bytes,s.graph_captures,s.graph_replays,s.graph_kernel_replays);}
int e17ca_lower_source(const E2Runtime*,const E17AUSource*,const BackendOptimizationAssets*,const ControlFlowRewriteAssets*,const E17AWJob*,E2Compilation*,const LiveSchedulingAssets*);
#include "plan_trace.h"
#include "compiler/cli/production_driver/driver.inc"
static int compile(IO*x,int count,char**args,int packed,long tiles,int win,int sched,int defuse,int apply,const char*pe_entry,const char*pe_out){
 if(count<1||count>8||(x->batch_lanes&&count>x->batch_lanes)||count+x->links>8||(!pe_entry&&(x->links||x->imports))||(!win&&x->imports))return 1;int rc=1,rejected=0;LiveSchedulingAssets schedules[8]={{0}};E17AVBatch*batch=NULL;E17AWObjects*objects=NULL;E2Compilation windows[8]={{0}};E2Object image={0};E17BIPreprocess pp[8]={{0}};
 PlannedSourceCompilation *prepared=NULL;int data_only[8]={0};
 FrontendInput inputs[8];CompilationCapacity caps[8];E17AWJob jobs[8];RegionalCandidates candidates[8];InlineTileWorkspace works[8];
 unsigned char*src=NULL,*zero=NULL,*blob=NULL;FILE*out=NULL;double phase=wall_seconds();
 if(x->automatic){prepared=calloc((size_t)count,sizeof *prepared);if(!prepared)goto done;}if(x->profile){CudaRuntimeStats unused;read_cuda_runtime_stats(x->cuda,&unused,1);}
void*base=asset(x,"assets/transformation_banks/blocks_emit_masks/assets/frontend.i64",ASSET_BYTES);void*w=asset(x,"assets/weights/native_e6/assets/n18_weights.f32",5380),*sa=asset(x,"assets/transformation_banks/native_e6/assets/ssa_program.i64",64),*mi=asset(x,"assets/transformation_banks/native_e6/assets/mir_program.i64",1152),*md=asset(x,"assets/transformation_banks/native_e6/assets/mir_drop.i64",32);const E2I*pow=asset(x,"assets/transformation_banks/decimal_power_table/power_table.bin",45504);if(!base||!w||!sa||!mi||!md||!pow){fprintf(stderr,"input or asset upload failed\n");goto done;}
#define T(k) ((const E2I*)((uintptr_t)base+ASSET_##k))
 ChartGrammar g={T(g0),T(g1),T(g2),T(g3),T(g4),T(g5),T(g6),T(g7),!x->full_chart,x->cooperative};TypeForestGrammar f={T(f0),T(f1),T(f2),T(f3),T(f4),T(f5),T(f6)};PartitionOptions opts={32,64,128,513,16640,4096,96,ASSET_ROOT,96};
#undef T
 BackendOptimizationAssets a={w,sa,mi,md,0}; RecoveredOptimizationAssets recovery={0};GraphRewriteAssets k5={0};InstructionSelectionAssets g3c={0};AllocationRefinementModel r6={0};FunctionDecisionAssets r13={0};E2I *rs[8]={0},*ps[8]={0},*ks[8]={0};unsigned *whole_used[8]={0};E2I *r13_used[8]={0};
 if(x->recover){if(!win&&!sched)goto done;for(int k=0;k<count;k++){rs[k]=reserve(x,16);ps[k]=reserve(x,112);if(x->k5live){ks[k]=reserve(x,24);if(!ks[k])goto done;}if(!rs[k]||!ps[k])goto done;}recovery.epilogue=asset(x,"assets/transformation_banks/native_e7/assets/native.i64",224);recovery.forward=asset(x,"assets/transformation_banks/native_e7/assets/forward.i64",32);recovery.delete_program=asset(x,"assets/transformation_banks/native_e7/assets/delete.i64",32);if(!recovery.epilogue||!recovery.forward||!recovery.delete_program)goto done;
  {
   const char*names[]={"r6_locator.enc.0.weight.f32","r6_locator.enc.0.bias.f32","r6_locator.enc.2.weight.f32","r6_locator.enc.2.bias.f32","r6_locator.att.in_proj_weight.f32","r6_locator.att.in_proj_bias.f32","r6_locator.att.out_proj.weight.f32","r6_locator.att.out_proj.bias.f32","r6_locator.out.weight.f32","r6_locator.out.bias.f32","r6_selector.net.0.weight.f32","r6_selector.net.0.bias.f32","r6_selector.net.2.weight.f32","r6_selector.net.2.bias.f32","r6_selector.net.4.weight.f32","r6_selector.net.4.bias.f32"};
   size_t sizes[]={27264,192,6144,128,12288,384,4096,128,256,4,36608,256,12288,192,2880,60};
   const float**dst[]={&r6.e0w,&r6.e0b,&r6.e1w,&r6.e1b,&r6.qkvw,&r6.qkvb,&r6.aw,&r6.ab,&r6.ow,&r6.ob,&r6.s0w,&r6.s0b,&r6.s1w,&r6.s1b,&r6.s2w,&r6.s2b};
   for(int i=0;i<16;i++){char path[128];snprintf(path,sizeof path,"assets/weights/native_e8/assets/%s",names[i]);*dst[i]=asset(x,path,sizes[i]);if(!*dst[i])goto done;}
   r6.bank=asset(x,"assets/transformation_banks/native_e8/assets/r6_bank.i64",120);r6.C=15;if(!r6.bank)goto done;recovery.r6=&r6;if(!win||x->k5win){if(load_k5(x,&k5))goto done;recovery.k5=&k5;}if(load_r13(x,&r13))goto done;recovery.r13=&r13;
  }g3c.templates=asset(x,"assets/transformation_banks/isel_ids_templates/assets/templates.i64",2880);g3c.cost=asset(x,"assets/weights/isel_ids_templates/assets/cost.f32",53764);if(!g3c.templates||!g3c.cost)goto done;recovery.g3c=&g3c;recovery.address=asset(x,"assets/weights/address_weights/assets/weights.f32",317828);if(!recovery.address)goto done;recovery.g2_ranker=asset(x,"assets/weights/copies_global_phi/assets/g2_ranker.f32",580);recovery.g4b12_cost=asset(x,"assets/weights/copies_global_phi/assets/g4b12_cost.f32",3588);if(!recovery.g2_ranker||!recovery.g4b12_cost)goto done;if(win){recovery.fixed=asset(x,"assets/transformation_banks/loop_fixed_fuse_runtime/assets/fixed.bin",BU_BYTES);recovery.whole_region=asset(x,"assets/transformation_banks/regions_layout_dispatch/assets/regions.bin",BV_BYTES);if(!recovery.fixed||!recovery.whole_region)goto done;}a.recovery=&recovery;
 }
 ControlFlowRewriteAssets cfg={0};cfg.bank=asset(x,"assets/transformation_banks/native_e14/assets/cfg_bank.i64",128);cfg.neural=1;cfg.rounds=4;if(!cfg.bank)goto done;
 const char*netnames[]={"locator","selector"};DenseDecisionNetwork*nets[]={&cfg.locator,&cfg.selector};
 for(int k=0;k<2;k++){size_t w[]={128*96*4,96*96*4,96*(k?4:1)*4},b[]={96*4,96*4,(k?4:1)*4};for(int j=0;j<3;j++){char path[100];snprintf(path,sizeof path,"assets/weights/native_e14/assets/%s_weight%d.f32",netnames[k],j);nets[k]->w[j]=asset(x,path,w[j]);snprintf(path,sizeof path,"assets/weights/native_e14/assets/%s_bias%d.f32",netnames[k],j);nets[k]->b[j]=asset(x,path,b[j]);if(!nets[k]->w[j]||!nets[k]->b[j])goto done;}}

 if(sched){LiveSchedulingAssets q={0};q.defuse_apply=apply;q.bank.count=asset(x,"assets/transformation_banks/features_counts_length/assets/counts.i64",18*8);q.bank.length=asset(x,"assets/transformation_banks/features_counts_length/assets/length.i64",18*4*8);q.bank.shape=asset(x,"assets/transformation_banks/features_counts_length/assets/shape.u8",18*4*64);q.perm=asset(x,"assets/transformation_banks/features_counts_length/assets/perm.i64",18*4*8);if(!q.bank.count||!q.bank.length||!q.bank.shape||!q.perm)goto done;
  PackedDecisionNetwork*nn[]={&q.bank.locator,&q.bank.selector};for(int k=0;k<2;k++){size_t h=k?96:64,c=k?18:1;const char*name=k?"selector":"locator";char path[100];const char*keys[]={"w0","b0","w1","b1"};size_t sizes[]={h*192*4,h*4,c*h*4,c*4};const float**dst[]={&nn[k]->w0,&nn[k]->b0,&nn[k]->w1,&nn[k]->b1};for(int i=0;i<4;i++){snprintf(path,sizeof path,"assets/weights/native_e13/assets/schedule_%s_%s.f32",name,keys[i]);*dst[i]=asset(x,path,sizes[i]);if(!*dst[i])goto done;}}
 if(defuse){q.defuse.bank=asset(x,"assets/transformation_banks/defuse_bank_bank_transactions/defuse_bank.i64",5*5*8);if(!q.defuse.bank)goto done;PackedDecisionNetwork*dn[]={&q.defuse.locator,&q.defuse.selector};for(int k=0;k<2;k++){size_t h=k?96:64,c=k?6:1;const char*name=k?"selector":"locator";char path[100];const char*keys[]={"w0","b0","w1","b1"};size_t sizes[]={h*192*4,h*4,c*h*4,c*4};const float**dst[]={&dn[k]->w0,&dn[k]->b0,&dn[k]->w1,&dn[k]->b1};for(int i=0;i<4;i++){snprintf(path,sizeof path,"assets/weights/native_e13/assets/defuse_%s_%s.f32",name,keys[i]);*dst[i]=asset(x,path,sizes[i]);if(!*dst[i])goto done;}}}
 for(int j=0;j<count;j++){schedules[j]=q;schedules[j].stats=reserve(x,4*8);if(!schedules[j].stats)goto done;if(defuse){schedules[j].defuse_stats=reserve(x,32);if(!schedules[j].defuse_stats)goto done;}}}
 for(int j=0;j<count;j++){
  long functions=0;
  if(x->automatic){if(prod_prepare(x,args[3*j],win,base,g,f,opts,pow,inputs+j,caps+j,prepared+j,pp+j)){rc=3;goto done;}functions=(long)caps[j].F;data_only[j]=caps[j].F==0;}else{
  size_t n;E2I cap=x->source_cap?x->source_cap:(x->large&&!x->raw?4000000:512);E2I file_cap=x->raw&&(x->headers||x->macro_source)?524288:cap;src=readfile(args[3*j],(size_t)file_cap,&n);if(!src){fprintf(stderr,"input missing, empty, or exceeds %lld bytes: %s\n",(long long)file_cap,args[3*j]);rc=3;goto done;}E2I N=x->raw?cap:(E2I)n,T=x->token_cap?x->token_cap:N;if(T>N)T=N;zero=calloc((size_t)T,1);if(!zero)goto done;
  void*dsrc=x->raw&&(x->headers||x->macro_source)?NULL:upload(x,src,n),*di=upload(x,zero,(size_t)T),*dl=NULL;free(zero);zero=NULL;if((!dsrc&&!(x->raw&&(x->headers||x->macro_source)))||!di)goto done;
  if(x->raw){int err=(x->headers||x->macro_source)?catalog(x,src,n,win,pp+j):e17bi_preprocess(x->rt,dsrc,(E2I)n,N,win,pp+j);if(err){fprintf(stderr,"device preprocessing launch failed: %d\n",err);goto done;}dsrc=pp[j].source;dl=pp[j].length;}else dl=upload(x,&N,sizeof N);free(src);src=NULL;if(!dl)goto done;
  char*end;functions=strtol(args[3*j+2],&end,10);if(*end||functions<1||functions>(x->large?4096:8))goto done;
  inputs[j]=(FrontendInput){1,N,T,ASSET_K,ASSET_Q,ASSET_L,dl,(const E2I*)((uintptr_t)base+ASSET_lex),(const E2I*)((uintptr_t)base+ASSET_meta),(const E2I*)((uintptr_t)base+ASSET_prec),dsrc,di,0,g,f,opts};inputs[j].target_long_bytes=win?4:8;
  if(x->large){PartitionOptions*o=&inputs[j].options;o->rows=x->cst_cap?x->cst_cap:512*((T+511)/512);if(x->parser_window){E2I W=x->parser_window;o->window=W;o->target=W/2;o->local_rows=8*W+1;o->chart=256*(W+1);o->edges=64*W;o->epochs=(int)(2*W+128);}}
  E2I scale=x->large?(inputs[j].options.rows+511)/512:1;E2I K=x->cfg_cap?x->cfg_cap:63*scale;if(K<functions)K=functions;if(K>4096){fprintf(stderr,"CFG capacity exceeds inherited SSA limit of 4096; specify --cfg-capacity\n");goto done;}
  caps[j]=x->large?(CompilationCapacity){K,functions,128*scale,512*scale,256*scale,512*scale,1024*scale,4096*scale,2048*scale,8192*scale,122880*scale,524288*scale,64}:(CompilationCapacity){32,functions,32,256,64,256,512,2048,512,2048,30720,262144,64};
 if(x->ssa_local_cap){caps[j].LC=x->ssa_local_cap;E2I min_order=4*(caps[j].LC+caps[j].E);if(caps[j].O<min_order)caps[j].O=min_order;}
 }
  if(data_only[j])continue;
 E2I Q=3*(caps[j].LC+caps[j].E);int C=12,tile=x->k5regions&&x->region_tile?(int)x->region_tile:24;RegionalCandidates cand={.C=C};InlineTileWorkspace inline_work={0};E2I*history=reserve(x,(size_t)caps[j].F*cfg.rounds*sizeof(E2I));
 #define R(field,n) do{(field)=reserve(x,(size_t)(n)*sizeof(*(field)));if(!(field))goto done;}while(0)
 if(!history)goto done;if(!(x->automatic&&win&&!x->optimizer_report)){R(cand.op,Q*C);R(cand.width,Q*C);R(cand.value,Q*C);R(cand.ref,Q*C*2);R(cand.count,Q);R(cand.ids,Q*C);R(cand.leaf,Q*2);R(cand.reason,Q);R(cand.meta,Q*7);R(cand.keep,Q*C);R(cand.prefix,Q);R(inline_work.length,Q);R(inline_work.code,Q*C*64);R(inline_work.proposal,Q*5);R(inline_work.chosen,Q);}
 #undef R
 jobs[j]=(E17AWJob){history,&candidates[j],&works[j],tile,tiles?tiles:(Q+tile-1)/tile};candidates[j]=cand;works[j]=inline_work;

  if(tiles<0||tiles>(Q+tile-1)/tile)goto done;
  if(x->optimizer_report){E2I z=0;void*aa[]={&Q,&z,&works[j].chosen};if(x->rt->launch(x->rt->user,"ncc_e2_fill",(unsigned)Q,1,aa))goto done;
   if(x->recover){whole_used[j]=reserve(x,(size_t)functions*4);r13_used[j]=reserve(x,(size_t)functions*8);if(!whole_used[j]||!r13_used[j])goto done;unsigned u=0;E2I nf=functions;void*bb[]={&nf,&u,&whole_used[j]},*cc[]={&nf,&z,&r13_used[j]};if(x->rt->launch(x->rt->user,"ncc_e2_fill_u",(unsigned)functions,1,bb)||x->rt->launch(x->rt->user,"ncc_e2_fill",(unsigned)functions,1,cc))goto done;}}

 }
 if(profile_phase(x,"prepare",&phase))goto done;
 int err=0;int all_data=1;for(int j=0;j<count;j++)if(!data_only[j])all_data=0;
 if(all_data&&win){fprintf(stderr,"data-only path entering\n");for(int j=0;j<count;j++){E2Plan dp;E2SymbolInput ds;fprintf(stderr,"data-only finish unit %d F=%lld\n",j,(long long)caps[j].F);err=finish_source_plan(x->rt,inputs+j,caps+j,prepared+j,&dp,&ds);fprintf(stderr,"data-only finish rc=%d\n",err);if(err)fprintf(stderr,"data-only symbol preparation failed %d\n",err);if(!err)err=e17aw_lower_data_only(x->rt,&ds,caps[j].N,caps[j].M,caps[j].OBJ,windows+j);if(err)break;}if(err){fprintf(stderr,"data-only backend failed %d\n",err);goto done;}goto object_output;}
 if(x->profile){printf("stage: begin frontend and SSA\n");fflush(stdout);}
 /* A finite monotone liveness graph can add at most C rows. */
 int live_rounds=128;
 if(x->cooperative&&packed)for(int j=0;j<count;j++){
  E2I rows=caps[j].LC+caps[j].E;
  if(rows>live_rounds)live_rounds=(int)rows;
 }
 if(x->chain_ssa)printf("E37 functional-chain SSA closure enabled\n");
 err=e17av_compile_prepared_batch(x->rt,0,0,inputs,caps,count,pow,256,128,live_rounds,packed,prepared,&batch);if(err){fprintf(stderr,"batch source failed %d\n",err);goto done;}
 if(profile_phase(x,"frontend_ssa",&phase))goto done;
 /* Failure-only SSA snapshot for the migration audit. This is deliberately
  * after the producer commit and before backend work; it never feeds a
  * compiler decision and is enabled only by NCC_SSA_TRACE_DIR. */
 if(getenv("NCC_SSA_TRACE_DIR"))for(int j=0;j<count;j++){
  const E17AUSource*u=e17av_batch_source(batch,j);const E2FinalSSA*f=e17au_source_final(u);unsigned ss=0;E2I c[8]={0};
  if(f&&!cuda_download(x->cuda,&ss,f->ssa.producer,sizeof ss)&&ss&1024u&&!cuda_download(x->cuda,c,f->ssa.counts,sizeof c))ssa_trace_failure(x,u,c);
 }
 if(x->diagnostic_no_cfg){
  for(int j=0;j<count;j++){
   const E17AUSource *u=e17av_batch_source(batch,j);const E2FinalSSA *f=e17au_source_final(u);unsigned ss=0;E2I c[8]={0};
   if(!f||cuda_download(x->cuda,&ss,f->ssa.producer,sizeof ss)||cuda_download(x->cuda,c,f->ssa.counts,sizeof c))goto done;
   printf("diagnostic SSA unit=%d status=0x%x counts=%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld\n",j,ss,(long long)c[0],(long long)c[1],(long long)c[2],(long long)c[3],(long long)c[4],(long long)c[5],(long long)c[6],(long long)c[7]);
   if(ss){if(ss&1024u)ssa_trace_failure(x,u,c);rc=3;goto done;}
  }
  fprintf(stderr,"DIAGNOSTIC ONLY: E15 learned CFG optimizer omitted; other passes unchanged\n");
 }
 data_output:
 if(x->profile){printf("stage: begin backend\n");fflush(stdout);}
 if(win||sched){for(int j=0;j<count;j++){if(x->recover){recovery.r6_stats=rs[j];recovery.post_stats=ps[j];recovery.k5_live_stats=ks[j];recovery.whole_used=whole_used[j];recovery.r13_used=r13_used[j];}err=win?(x->k5regions?e17ca_lower_source(x->rt,e17av_batch_source(batch,j),&a,&cfg,jobs+j,windows+j,sched?schedules+j:NULL):e17bb_lower_source(x->rt,e17av_batch_source(batch,j),&a,&cfg,jobs[j].history,windows+j,sched?schedules+j:NULL)):e17bb_lower_elf(x->rt,e17av_batch_source(batch,j),&a,&cfg,jobs+j,windows+j,schedules+j);if(err)break;}}else err=e17aw_lower_batch(batch,x->rt,x->rt,&a,x->diagnostic_no_cfg?NULL:&cfg,jobs,count,&objects);if(err){fprintf(stderr,"batch backend failed %d\n",err);goto done;}
 if(err){fprintf(stderr,"backend failed %d\n",err);goto done;}
 if(profile_phase(x,"backend",&phase))goto done;
 if(x->raw){for(int j=0;j<count;j++){const E2Compilation*cc=(win||sched)?windows+j:e17aw_unit(objects,j);if(!cc||cc->completed!=5)goto done;void*ga[]={&pp[j].status,(void*)&cc->object.status,(void*)&cc->object.count,(void*)&cc->object.valid};if(x->rt->launch(x->rt->user,"ncc_bi_gate",1,1,ga))goto done;}}
 if(pe_entry){
  size_t en=strlen(pe_entry);if(!sched||!pe_out||en<1||en>255)goto done;
  unsigned char*entry=upload(x,pe_entry,en);if(!entry)goto done;
  E2Compilation link_units[8]={{0}};for(int k=0;k<count;k++)link_units[k]=windows[k];for(int k=0;k<x->links;k++)if(load_link_object(x,x->link_path[k],x->link_member[k],win,link_units+count+k)){fprintf(stderr,"external object input failed: %s\n",x->link_path[k]);goto done;}int total=count+x->links;
  if(win&&x->imports){void*cat=import_catalog(x);if(!cat)goto done;err=e17bk_pe_link(x->rt,link_units,total,entry,(E2I)en,(E2I)x->imports,cat,&image);}else if(win)err=e17bg_pe_link(x->rt,link_units,total,entry,(E2I)en,&image);else if(x->links)err=e17bk_elf_link(x->rt,link_units,total,entry,(E2I)en,&image);else err=e17bh_elf_link(x->rt,link_units,total,entry,(E2I)en,&image);if(err){fprintf(stderr,"resident executable link launch failed %d\n",err);goto done;}
  if(x->rt->sync(x->rt->user))goto done;
  unsigned status;unsigned char valid;E2I size;
  if(cuda_download(x->cuda,&status,image.status,4)||cuda_download(x->cuda,&valid,image.valid,1)||cuda_download(x->cuda,&size,image.count,8))goto done;
  if(status||!valid||size<512||size>image.capacity){fprintf(stderr,"resident executable link rejected: %u\n",status);rc=3;goto done;}
  blob=malloc((size_t)size);if(!blob||cuda_download(x->cuda,blob,image.bytes,(size_t)size)||(win?memcmp(blob,"MZ",2):memcmp(blob,"\177ELF",4)))goto done;
  out=fopen(pe_out,"wb");if(!out)goto done;size_t wrote=fwrite(blob,1,(size_t)size,out);int closed=fclose(out);out=NULL;if(wrote!=(size_t)size||closed)goto done;
  printf("resident %s image: %lld bytes; %d compilation units, %d external objects\n",win?"PE":"ELF",size,count,x->links);rc=0;goto done;
 }
 object_output:
 if(x->rt->sync(x->rt->user))goto done;
 for(int j=0;j<count;j++){
  const E2Compilation*cc=(win||sched)?windows+j:e17aw_unit(objects,j);if(!cc||cc->completed!=5)goto done;
  unsigned st=0;unsigned char valid=0;E2I size=0;
  if((!data_only[j]&&cuda_download(x->cuda,&st,cc->final.ssa.producer,4))||cuda_download(x->cuda,&valid,cc->object.valid,1)||cuda_download(x->cuda,&size,cc->object.count,8))goto done;
  if(st){
   if(valid||size!=0){fprintf(stderr,"rejected unit has valid object or count\n");goto done;}
   printf("unit %d rejected: %u\n",j,st);
   explain_rejection(x,e17av_batch_source(batch,j),st);
   rejected=1;continue;
  }
  if(win&&!valid){unsigned char sv=0,mv=0;if(cuda_download(x->cuda,&sv,cc->symbols.valid,1)||cuda_download(x->cuda,&mv,cc->machine.valid,1))goto done;printf("unit %d rejected: Win64 backend symbols_valid=%u machine_valid=%u",j,sv,mv);if(size!=0)goto done;prod_trace_ra(x,&cc->allocated);const unsigned*stages[]={cc->allocated.mir_status,cc->allocated.ra_status,cc->symbols.status,cc->machine.status,cc->object.status};const char*names[]={"MIR","RA","symbols","machine","COFF"};for(size_t k=0;k<LEN(stages);k++){if(cuda_download(x->cuda,&st,stages[k],4))goto done;printf(" %s=0x%x",names[k],st);}printf("\n");rejected=1;continue;}
  const unsigned*statuses[]={cc->allocated.mir_status,cc->allocated.ra_status,cc->symbols.status,cc->machine.status,cc->object.status};
  for(size_t k=0;k<LEN(statuses);k++){if(cuda_download(x->cuda,&st,statuses[k],4)||st){fprintf(stderr,"unit %d backend status %zu=%u\n",j,k,st);goto done;}}
  if(!valid||size<4||size>caps[j].OBJ)goto done;
  blob=malloc((size_t)size);if(!blob||cuda_download(x->cuda,blob,cc->object.bytes,(size_t)size)||(win?(blob[0]!=0x64||blob[1]!=0x86):memcmp(blob,"\177ELF",4)))goto done;
  out=fopen(args[3*j+1],x->exclusive?"wbx":"wb");
  if(!out){perror(args[3*j+1]);goto done;}
  size_t wrote=fwrite(blob,1,(size_t)size,out);
  int closed=fclose(out);out=NULL;free(blob);blob=NULL;
  if(wrote!=(size_t)size||closed){
   fprintf(stderr,"incomplete object write to %s\n",args[3*j+1]);
   if(x->exclusive)remove(args[3*j+1]);
   goto done;
  }
  /* The migration boundary is the completed native SSA packet, immediately
   * before symbol/physical emission.  The source packet is immutable and is
   * intentionally earlier than the native E15/G4B17R transactions; capturing
   * it here made the native "optimized SSA" witness incomparable with the
   * Python post-transaction packet. */
  xxtrace_compilation(x,j,&cc->final,cc);
  E2I *hist=NULL;if(!x->diagnostic_no_cfg){hist=malloc((size_t)caps[j].F*cfg.rounds*8);if(!hist)goto done;if(cuda_download(x->cuda,hist,jobs[j].history,(size_t)caps[j].F*cfg.rounds*8)){free(hist);goto done;}}
  if(x->recover){E2I v[14],r6s[2]={0};if(cuda_download(x->cuda,v,ps[j],112)||cuda_download(x->cuda,r6s,rs[j],16)){free(hist);goto done;}printf("Recovered unit %d R6 legacy eligible=%lld combined changed=%lld; E7 stats:",j,r6s[0],r6s[1]);for(int k=0;k<14;k++)printf(" %lld",v[k]);printf("\n");}
  if(x->optimizer_report){E2I Q=3*(caps[j].LC+caps[j].E),*chosen=malloc((size_t)Q*8);unsigned*used=calloc((size_t)caps[j].F,4);if(!chosen||!used){free(chosen);free(used);free(hist);goto done;}
   if(cuda_download(x->cuda,chosen,works[j].chosen,(size_t)Q*8)||(whole_used[j]&&cuda_download(x->cuda,used,whole_used[j],(size_t)caps[j].F*4))){free(chosen);free(used);free(hist);goto done;}
   E2I regions=0,whole=0;for(E2I k=0;k<Q;k++)regions+=chosen[k]==1;for(E2I k=0;k<caps[j].F;k++)whole+=used[k]==1;free(chosen);free(used);
   printf("R19 unit %d regional_commits=%lld whole_function_commits=%lld scheduled_tiles=%lld capacity_tiles=%lld\n",j,regions,whole,(E2I)jobs[j].tiles,(Q+jobs[j].tile-1)/jobs[j].tile);
   if(r13_used[j]){E2I n=caps[j].F,*v=malloc((size_t)n*8),accepted=0;if(!v){free(hist);goto done;}if(cuda_download(x->cuda,v,r13_used[j],(size_t)n*8)){free(v);free(hist);goto done;}for(E2I k=0;k<n;k++)accepted+=v[k]==1||v[k]==2;free(v);printf("R13 unit %d certified_commits=%lld\n",j,accepted);}
  }
  printf("unit %d %s bytes=%lld; CFG history:",j,win?"COFF":"ELF",size);if(hist)for(E2I k=0;k<caps[j].F*cfg.rounds;k++)printf(" %lld",hist[k]);else printf(" omitted (diagnostic only)");free(hist);printf("\n");if(sched){E2I stats[4];if(cuda_download(x->cuda,stats,schedules[j].stats,32))goto done;printf("R11 unit %d eligible=%lld compatible=%lld selected=%lld applied=%lld\n",j,stats[0],stats[1],stats[2],stats[3]);}if(defuse){E2I stats[4];if(cuda_download(x->cuda,stats,schedules[j].defuse_stats,32))goto done;printf("R11 defuse unit %d eligible=%lld certified=%lld selected=%lld applied=%lld (%s)\n",j,stats[0],stats[1],stats[2],stats[3],apply?"experimental commit":"discovery only");}
 }
 if(x->k5live){for(int j=0;j<count;j++){E2I q[3];if(cuda_download(x->cuda,q,ks[j],24))goto done;printf("K5 live unit %d windows=%lld committed=%lld rows_removed=%lld (all windows tiled)\n",j,q[0],q[1],q[2]);}}
 if(profile_phase(x,"output",&phase))goto done;
 rc=rejected?3:0;
 done:if(prepared){for(int k=0;k<count;k++)if(prepared[k].completed)e17ad_release(x->rt,prepared+k);free(prepared);}if(image.storage.allocation_count){int e=e2_object_release(x->rt,&image);if(!rc&&e)rc=1;}if(out)fclose(out);free(src);free(zero);free(blob);if(win||sched)for(int j=0;j<count;j++){int e=e2_compile_release(x->rt,windows+j);if(!rc&&e)rc=1;}{int e=e17aw_release(objects);if(!rc&&e)rc=1;e=e17av_batch_release(batch);if(!rc&&e)rc=1;}for(int k=0;k<count;k++){int e=e17bi_release(x->rt,pp+k);if(!rc&&e)rc=1;}if(profile_phase(x,"cleanup",&phase)&&!rc)rc=1;return rc;
}
/* A manifest supplies one independent object job per line:
 * input<TAB>output<TAB>function_capacity. Paths may contain spaces.
 * Fixed target and options for the session; no context/module reloading. */
static double wall_seconds(void){struct timespec t;if(timespec_get(&t,TIME_UTC)!=TIME_UTC)return 0;return (double)t.tv_sec+1e-9*(double)t.tv_nsec;}
static int persistent_compile(IO*x,const char*override,int win,long tiles,const char*path){
 FILE*f=fopen(path,"rb");if(!f){fprintf(stderr,"cannot open job manifest\n");return 2;}
 x->persistent=1;int rc=1,jobs=0;char line[8192];double start=wall_seconds();
 if(verify()||open_cuda(x,override,win,1,1,0))goto done;
 printf("persistent context initialized: %.6f seconds\n",wall_seconds()-start);rc=0;
 while(fgets(line,sizeof line,f)){
  size_t n=strlen(line);if(n==sizeof line-1&&line[n-1]!='\n'){rc=2;break;}
  while(n&&(line[n-1]=='\n'||line[n-1]=='\r'))line[--n]=0;
  if(!n)continue;
  char*a=line,*b=strchr(a,'\t'),*c=b?strchr(b+1,'\t'):NULL;
  if(!b||!c||b==a||c==b+1||!c[1]||strchr(c+1,'\t')){rc=2;break;}
  *b++=0;*c++=0;char*args[]={a,b,c};char*end;long nf=strtol(c,&end,10);if(*end||nf<1||nf>(x->large?4096:8)||!strcmp(a,b)){rc=2;break;}
  start=wall_seconds();int e=compile(x,1,args,1,tiles,win,1,1,1,NULL,NULL);int clean=clear_job(x);profile_stats(x);
  if(clean&&!e)e=clean;
  printf("persistent job %d rc=%d seconds=%.6f cached_assets=%zu\n",++jobs,e,wall_seconds()-start,x->ncached);fflush(stdout);
  if(e){if(!rc)rc=e;if(e!=3||clean)break;}
 }
 if(ferror(f)||!jobs){if(!rc)rc=2;}
 done:fclose(f);{int e=close_cuda(x);if(!rc&&e)rc=e;}return rc;
}
/* Explicit analysis-only qualification; inspect device status after the
 * entire Plan pass. Never used by production compilation. */
static int plan_only(IO*x,const char*override,const char*path){
 int rc=1;size_t n=0;unsigned char*src=NULL,*zero=NULL;PlannedSourceCompilation c={0};
 if(x->raw||x->links||x->imports||!x->large||!x->token_cap||!x->parser_window||!x->cst_cap)return 2;
 if(verify()||open_cuda(x,override,0,0,0,0))goto done;
 src=readfile(path,4000000,&n);if(!src)goto done;
 E2I N=(E2I)n,T=x->token_cap,W=x->parser_window;if(T>N)T=N;zero=calloc((size_t)T,1);
 void*base=asset(x,"assets/transformation_banks/blocks_emit_masks/assets/frontend.i64",ASSET_BYTES);const E2I*pow=asset(x,"assets/transformation_banks/decimal_power_table/power_table.bin",45504);
 if(!base||!pow||!zero)goto done;
 #define TAB(k) ((const E2I*)((uintptr_t)base+ASSET_##k))
 ChartGrammar g={TAB(g0),TAB(g1),TAB(g2),TAB(g3),TAB(g4),TAB(g5),TAB(g6),TAB(g7),!x->full_chart,x->cooperative};
 TypeForestGrammar f={TAB(f0),TAB(f1),TAB(f2),TAB(f3),TAB(f4),TAB(f5),TAB(f6)};
 PartitionOptions o={W/2,W,x->cst_cap,8*W+1,256*(W+1),64*W,96,ASSET_ROOT,(int)(2*W+128)};
 void*dl=upload(x,&N,8),*ds=upload(x,src,n),*di=upload(x,zero,(size_t)T);if(!dl||!ds||!di)goto done;
 FrontendInput i={1,N,T,ASSET_K,ASSET_Q,ASSET_L,dl,TAB(lex),TAB(meta),TAB(prec),ds,di,0,g,f,o};
 #undef TAB
 const char*trace_dir=getenv("NCC_PLAN_TRACE_DIR");PlanTrace*trace=NULL;E2Runtime proxy;const E2Runtime*pr=x->rt;
 if(trace_dir&&*trace_dir){trace=calloc(1,sizeof *trace);if(!trace){rc=1;goto done;}trace->base=x->rt;trace->io=x;trace->dir=trace_dir;proxy=*x->rt;proxy.user=trace;proxy.alloc=pt_alloc;proxy.release=pt_release;proxy.copy=pt_copy;proxy.launch=pt_launch;proxy.sync=pt_sync;proxy.read_capacity=NULL;pr=&proxy;}
 rc=build_frontend_plan(pr,&i,pow,&c);if(trace){fprintf(stderr,"Plan trace capture %s\n",trace->failed?"incomplete":"complete");free(trace);}if(rc){fprintf(stderr,"Plan diagnostic launch failed %d\n",rc);goto done;}
 E2I partition=0,counts[6]={0},ct[3]={0};unsigned words[9]={0};
 const E2I *cp[]={c.front.lex.count,c.front.partition.count,c.front.ast.count};
 const unsigned *wp[]={c.front.meta.status,c.front.token.status,c.front.ast.status,c.front.structure.status,c.analysis.layout.status,c.analysis.sig.status,c.expressions.status,c.static_data.status,c.plan.status};
 const char *names[]={"metadata","tokens","AST","structure","layout","signatures","expressions","static data","semantic plan"};
 if(cuda_download(x->cuda,&partition,c.front.partition.status,8)||cuda_download(x->cuda,counts,c.plan.plan.counts,sizeof counts)){rc=1;goto done;}
 for(int k=0;k<3;k++)if(cuda_download(x->cuda,ct+k,cp[k],8)){rc=1;goto done;}
 for(int k=0;k<9;k++)if(cuda_download(x->cuda,words+k,wp[k],4)){rc=1;goto done;}
 printf("parser partition status %lld (expected 1)\ntokens count %lld\nCST count %lld\nAST count %lld\n",(long long)partition,(long long)ct[0],(long long)ct[1],(long long)ct[2]);
 for(int k=0;k<9;k++)printf("%s status 0x%x\n",names[k],words[k]);
 printf("Plan counts actual: blocks=%lld functions=%lld variables=%lld events=%lld edges=%lld units=%lld\n",(long long)counts[0],(long long)counts[1],(long long)counts[2],(long long)counts[3],(long long)counts[4],(long long)counts[5]);
 rc=partition!=1||counts[0]<=0?3:0;for(int k=0;k<9;k++)if(words[k])rc=3;
 if(!rc){
  const E2Plan *p=&c.plan.plan;
  E2I k=counts[0],fn=counts[1],v=counts[2];
  if(k>p->K||fn<1||fn>p->F||v<1||v>p->V){rc=3;goto done;}
  E2I *blocks=malloc((size_t)k*4*8),*vp=malloc((size_t)(fn+1)*8);E2I lc=0;
  if(!blocks||!vp||cuda_download(x->cuda,blocks,p->blocks,(size_t)k*4*8)||cuda_download(x->cuda,vp,p->vp,(size_t)(fn+1)*8)){free(blocks);free(vp);rc=1;goto done;}
  for(E2I b=0;b<k;b++){E2I f=blocks[4*b];if(f<0||f>=fn||vp[f]<0||vp[f+1]<=vp[f]||vp[f+1]>v){rc=3;break;}lc+=vp[f+1]-vp[f];}
  if(!rc)printf("Plan SSA local cells required: %lld\n",(long long)lc);
  free(blocks);free(vp);
 }
 if(rc==3){
  explain_declarations(x,&c);
  if(trace_dir&&*trace_dir&&ct[0]>0&&ct[0]<=T&&ct[2]>0&&ct[2]<=c.front.ast.N){
   const char*names[]={"trace_lex.i64","trace_ast.i64"};const void*ptrs[]={c.front.lex.rows,c.front.ast.nodes};size_t sizes[]={(size_t)ct[0]*4*8,(size_t)ct[2]*9*8};
   for(int z=0;z<2;z++){char dest[4096];int k=snprintf(dest,sizeof dest,"%s/%s",trace_dir,names[z]);unsigned char*buf=malloc(sizes[z]);
    if(k>0&&(size_t)k<sizeof dest&&buf&&!cuda_download(x->cuda,buf,ptrs[z],sizes[z])){FILE*f=fopen(dest,"wb");if(f){int bad=pt_write(f,buf,sizes[z]);if(fclose(f))bad=1;if(bad)remove(dest);}}
    free(buf);
   }
  }
 }
 done:if(c.completed){int e=e17ad_release(x->rt,&c);if(!rc&&e)rc=1;}free(src);free(zero);{int e=close_cuda(x);if(!rc&&e)rc=1;}return rc;
}
/* NCC_PRODUCTION_AUTO_V2 */
#include "compiler/cli/production_driver/cli.inc"

int main(int argc,char**argv){setvbuf(stdout,NULL,_IONBF,0);IO io={0};const char*override=NULL;int j=1,rc=1;
 if(argc==3&&argv[1][0]!='-'&&argv[2][0]!='-'){char *args[]={"-c",argv[1],"-o",argv[2]};return compile_object(&io,4,args,0,NULL);}
 if(argc==1||(argc==2&&!strcmp(argv[1],"--help"))){usage(stdout);return argc==1?2:0;}
#ifdef NCC_E17AT_TEST_DRIVER
 if(argc>3&&!strcmp(argv[j],"--test-driver")){override=argv[j+1];j+=2;fprintf(stderr,"QUALIFICATION DRIVER DOUBLE, NOT GPU EXECUTION\n");}
#endif
 /* Canonical optional optimization profile, shared by ordinary and advanced
  * entry points. Keep the old default until physical GPU qualification. */
 if(j<argc&&!strcmp(argv[j],"--optimized")){io.recover=io.k5win=io.k5regions=io.optimizer_report=1;io.pool=1;j++;if(j<argc&&!strcmp(argv[j],"--all-regions")){io.all_regions=1;j++;}}
 if(j<argc&&!strcmp(argv[j],"-c"))return compile_object(&io,argc-j,argv+j,0,override);
 if(j<argc&&!strcmp(argv[j],"--wide"))return compile_object(&io,argc-j-1,argv+j+1,1,override);
 if(io.all_regions){fprintf(stderr,"--all-regions is for the ordinary -c entry point; use TILES=0 with advanced commands\n");return 2;}
 while(argc>j){if(!strcmp(argv[j],"--optimizer-report")){io.optimizer_report=1;j++;}
 else if(!strcmp(argv[j],"--recover-optimizers")){io.recover=1;j++;}
 else if(!strcmp(argv[j],"--region-tile")){if(argc<=j+1)return 2;char*end;long v=strtol(argv[j+1],&end,10);if(*end||v<1||v>24)return 2;io.region_tile=v;j+=2;}
 else if(!strcmp(argv[j],"--parser-window")){if(argc<=j+1)return 2;char*end;long v=strtol(argv[j+1],&end,10);if(*end||(v<64||v>16384||v%2))return 2;io.parser_window=v;if(v>1984)io.cooperative=1;j+=2;}
 else if(!strcmp(argv[j],"--large-unit")){io.large=1;j++;}
 else if(!strcmp(argv[j],"--cooperative-frontend")){io.cooperative=1;j++;}
 else if(!strcmp(argv[j],"--chain-ssa")){io.chain_ssa=1;j++;}
 else if(!strcmp(argv[j],"--batch-lanes")){if(argc<=j+1)return 2;char*end;long v=strtol(argv[j+1],&end,10);if(*end||v<1||v>8)return 2;io.batch_lanes=(int)v;j+=2;}
 else if(!strcmp(argv[j],"--full-chart")){io.full_chart=1;j++;}
 else if(!strcmp(argv[j],"--recover-k5-win64-regions")){io.k5regions=io.k5win=io.recover=1;j++;}
 else if(!strcmp(argv[j],"--recover-k5-live")){io.k5live=io.k5win=io.recover=1;j++;}
 else if(!strcmp(argv[j],"--recover-k5-win64")){io.k5win=1;io.recover=1;j++;}
 else if(!strcmp(argv[j],"--ssa-local-capacity")){if(argc<=j+1)return 2;char*end;long v=strtol(argv[j+1],&end,10);if(*end||v<1||v>1000000)return 2;io.ssa_local_cap=v;j+=2;}
 else if(!strcmp(argv[j],"--cst-capacity")||!strcmp(argv[j],"--cfg-capacity")){if(argc<=j+1)return 2;char*end;long v=strtol(argv[j+1],&end,10);int cst=!strcmp(argv[j],"--cst-capacity");if(*end||v<1||v>(cst?125000:4096))return 2;if(cst)io.cst_cap=v;else io.cfg_cap=v;j+=2;}
 else if(!strcmp(argv[j],"--source-capacity")||!strcmp(argv[j],"--token-capacity")){if(argc<=j+1)return 2;char*end;long v=strtol(argv[j+1],&end,10);if(*end||v<1||v>4000000)return 2;if(!strcmp(argv[j],"--source-capacity"))io.source_cap=v;else io.token_cap=v;j+=2;}
 else if(!strcmp(argv[j],"--replay-frontend-graphs")){io.graphs=1;j++;}
 else if(!strcmp(argv[j],"--reuse-device-buffers")){io.pool=1;j++;}
 else if(!strcmp(argv[j],"--diagnostic-no-cfg")){io.diagnostic_no_cfg=1;io.profile=1;j++;}
 else if(!strcmp(argv[j],"--profile")){io.profile=1;j++;}
 else if(!strcmp(argv[j],"--macro-source")){io.raw=io.macro_source=1;j++;}
 else if(!strcmp(argv[j],"--raw-source")){io.raw=1;j++;}
 else if(!strcmp(argv[j],"--header")){if(argc<=j+2||io.headers>=64)return 2;io.header_name[io.headers]=argv[j+1];io.header_path[io.headers++]=argv[j+2];io.raw=1;j+=3;}
 else if(!strcmp(argv[j],"--link-object")){if(argc<=j+1||io.links>=7)return 2;io.link_path[io.links++]=argv[j+1];j+=2;}
 else if(!strcmp(argv[j],"--link-member")){if(argc<=j+2||io.links>=7)return 2;io.link_path[io.links]=argv[j+1];io.link_member[io.links++]=argv[j+2];j+=3;}
 else if(!strcmp(argv[j],"--import")){if(argc<=j+2||io.imports>=32)return 2;io.import_dll[io.imports]=argv[j+1];io.import_name[io.imports++]=argv[j+2];j+=3;}else break;}
 if(io.diagnostic_no_cfg&&(argc!=j+5||strcmp(argv[j],"--compile-packed")||io.recover||io.raw||io.graphs||io.batch_lanes||io.links||io.imports)){fprintf(stderr,"--diagnostic-no-cfg is restricted to one preprocessed ELF --compile-packed job\n");return 2;}
 if(io.batch_lanes&&io.graphs){fprintf(stderr,"batch lanes and graph replay are separate modes pending physical qualification\n");return 2;}
 if(io.cooperative&&io.graphs){fprintf(stderr,"cooperative frontend and graph replay are separate modes pending physical qualification\n");return 2;}
 /* Explicit diagnostic export. Ordinary compilation still consumes the
  * preprocessing result on device, without reading intermediate lengths. */
 if(argc==j+3&&!strcmp(argv[j],"--preprocess-only")){
  if(!strcmp(argv[j+1],argv[j+2]))return 2;
  io.raw=io.macro_source=1;size_t n=0;unsigned char*src=readfile(argv[j+1],524288,&n);E17BIPreprocess pp={0};
  if(!src){fprintf(stderr,"preprocess input missing or too large\n");return 2;}
  if(!verify()&&!open_cuda(&io,override,0,0,0,0)){
   rc=catalog(&io,src,n,0,&pp);
   if(!rc){unsigned st=0;E2I len=-1;rc=cuda_download(io.cuda,&st,pp.status,sizeof st)||cuda_download(io.cuda,&len,pp.length,sizeof len);
    printf("preprocess status=0x%x bytes=%lld allocated=%zu\n",st,(long long)len,pp.storage.allocated);
    if(!rc&&(st||len<0||len>pp.capacity))rc=3;
    if(!rc){unsigned char*buf=malloc((size_t)len+1);if(!buf)rc=1;else {rc=len?cuda_download(io.cuda,buf,pp.source,(size_t)len):0;if(!rc){FILE*f=fopen(argv[j+2],"wb");if(!f)rc=1;else{size_t wrote=fwrite(buf,1,(size_t)len,f);int e=fclose(f);if(wrote!=(size_t)len||e)rc=1;}}free(buf);}}
   }
   int e=e17bi_release(io.rt,&pp);if(!rc&&e)rc=1;
  }
  free(src);int e=close_cuda(&io);if(!rc&&e)rc=1;return rc;
 }
 if(io.token_cap>(io.large?125000:512)){fprintf(stderr,"token capacity exceeds selected profile\n");return 2;}
 if((io.parser_window||io.cst_cap||io.cfg_cap||io.ssa_local_cap)&&!io.large){fprintf(stderr,"parser-window requires large-unit\n");return 2;}
 if(io.large&&!io.token_cap){fprintf(stderr,"large-unit requires explicit --token-capacity\n");return 2;}
 if(io.source_cap>512&&!io.token_cap){fprintf(stderr,"larger source capacity requires explicit --token-capacity\n");return 2;}
 if(argc==j+2&&!strcmp(argv[j],"--plan-only"))return plan_only(&io,override,argv[j+1]);
 if(argc==j+1&&!strcmp(argv[j],"--verify")){if(prod_assets()){fprintf(stderr,"cannot locate compiler runtime assets/n");return 1;}return verify();}
 if(argc>j&&(!strcmp(argv[j],"--persistent-win64")||!strcmp(argv[j],"--persistent-elf"))){
  if(argc!=j+3||io.links||io.imports)return 2;char*end;long tiles=strtol(argv[j+1],&end,10);if(*end||tiles<0||tiles>64)return 2;
  return persistent_compile(&io,override,!strcmp(argv[j],"--persistent-win64"),tiles,argv[j+2]);
 }
 /* Full resident compiler -> COFF -> PE. No object leaves the device.
  * --compile-integrated-pe TILES ENTRY OUTPUT INPUT FUNCTIONS [...] */
 if(argc>j&&(!strcmp(argv[j],"--compile-integrated-pe")||!strcmp(argv[j],"--compile-integrated-exe-elf"))){
  int win=!strcmp(argv[j],"--compile-integrated-pe");
  if(argc<j+6||(argc-j-4)%2||(argc-j-4)/2+io.links>8||(!win&&io.imports))return 2;
  char*end;long tiles=strtol(argv[j+1],&end,10);if(*end||tiles<0||tiles>64)return 2;
  int n=(argc-j-4)/2;char*args[24];for(int k=0;k<n;k++){args[k*3]=argv[j+4+k*2];args[k*3+1]=NULL;args[k*3+2]=argv[j+5+k*2];}
  if(!verify()&&!open_cuda(&io,override,win,1,1,win?1:2))rc=compile(&io,n,args,1,tiles,win,1,1,1,argv[j+2],argv[j+3]);
  int e=close_cuda(&io);if(!rc&&e)rc=1;return rc;
 }

 if(io.links||io.imports||argc<j+5||(argc-j-2)%3|| (strcmp(argv[j],"--compile")&&strcmp(argv[j],"--compile-packed")&&strcmp(argv[j],"--compile-win64")&&strcmp(argv[j],"--compile-win64-packed")&&strcmp(argv[j],"--compile-win64-r11")&&strcmp(argv[j],"--compile-win64-r11-packed")&&strcmp(argv[j],"--compile-r11")&&strcmp(argv[j],"--compile-r11-packed")&&strcmp(argv[j],"--compile-r11-defuse")&&strcmp(argv[j],"--compile-r11-defuse-packed")&&strcmp(argv[j],"--compile-win64-r11-defuse")&&strcmp(argv[j],"--compile-win64-r11-defuse-packed")&&strcmp(argv[j],"--compile-win64-r11-defuse-apply")&&strcmp(argv[j],"--compile-win64-r11-defuse-apply-packed")&&strcmp(argv[j],"--compile-r11-defuse-apply")&&strcmp(argv[j],"--compile-r11-defuse-apply-packed")&&strcmp(argv[j],"--compile-integrated-elf")&&strcmp(argv[j],"--compile-integrated-win64")))return 2;
 int integrated=!strncmp(argv[j],"--compile-integrated-",21);int win=!strncmp(argv[j],"--compile-win64",15)||!strcmp(argv[j],"--compile-integrated-win64"),sched=integrated||strstr(argv[j],"-r11")!=NULL,defuse=integrated||strstr(argv[j],"-defuse")!=NULL,apply=integrated||strstr(argv[j],"-apply")!=NULL,packed=integrated||strstr(argv[j],"-packed")!=NULL;j++;char*end;long tiles=strtol(argv[j++],&end,10);if(*end||tiles<0||tiles>64)return 2;
 if(!verify()&&!open_cuda(&io,override,win,sched,defuse,0))rc=compile(&io,(argc-j)/3,argv+j,packed,tiles,win,sched,defuse,apply,NULL,NULL);
 profile_stats(&io);{int e=close_cuda(&io);if(!rc&&e)rc=1;}return rc;
}
