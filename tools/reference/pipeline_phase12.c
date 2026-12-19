/* E6 source SHA256 d16bb6458905263a8974ab927b3169b94024142f4219f6ea4d33e3c0c4c5d258; new entry generated, original functions retained. */
#include "compiler/middleend/ssa_mir/runtime.h"
#include "compiler/optimizer/module_bindings/scalar/launcher.h"
#include "compiler/optimizer/module_bindings/cfg/launcher.h"
#include "compiler/middleend/scheduling_splice/runtime.h"
#include "compiler/middleend/inlining_tiles/runtime.h"
#include "compiler/middleend/core_4/runtime.h"
#include "compiler/middleend/copies_global_phi/runtime.h"
#include "compiler/middleend/adapters_r9/r9_allocate.h"
#include "compiler/optimizer/fold_caller_frames/runtime.h"
#include "compiler/backend/x86_64/abi_coff_unwind/abi.h"
#include "compiler/backend/x86_64/abi_coff_unwind/coff.h"
#include "compiler/backend/coff_pe/placement_pe_core_inference/runtime.h"
#include "compiler/middleend/core_2/runtime.h"
#include "compiler/middleend/adapters_prepare/adapters.h"
#include <stdio.h>
#ifdef NCC_R20_INLINE
#include "compiler/middleend/r20_live/stage.h"
#include "compiler/middleend/r20_live/region_compose.h"
#include "compiler/optimizer/g4b15_branch/branch.h"
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
static int diagnostic_stage(const E2Runtime *rt,const char *name){const char *v=getenv("NCC_DIAGNOSTIC_STAGES");if(!v||strcmp(v,"1"))return 0;fprintf(stderr,"stage: %s begin\n",name);fflush(stderr);int rc=rt->sync(rt->user);fprintf(stderr,"stage: %s prior work synchronized rc=%d\n",name,rc);fflush(stderr);return rc;}
typedef E2I I;typedef unsigned U;typedef unsigned char B;
/* Physical rows have already been counted by device recipes and exclusive
 * scans. Read ONLY their two scalar allocation totals. The GPU still owns
 * validity, placement, register homes, edge moves and all instructions. */
static int physical_capacity(const E2Runtime*rt,I bound,const I*body_end,const I*edge_end,I*out){
 I b=0,e=0;int rc=rt->read_capacity(rt->user,&b,body_end);if(rc)return rc;
 rc=rt->read_capacity(rt->user,&e,edge_end);if(rc)return rc;
 if(bound<1||b<0||e<0||b>bound||e>bound-b)return 1;
 *out=b+e?b+e:1;return 0;
}
#define PTR(T,n) ((T*)reserve(rt,r,(size_t)(n),sizeof(T)))
static void e15_ra_capture_tag(const E2Runtime*t,const E2Result*r,const char*tag){
 const char*d=getenv("NCC_RA_CAPTURE_DIR");if(!d||!*d||!t||!t->read_bytes||!r||r->B!=1)return;
 if(t->sync(t->user))return;
 struct {const char*n;const void*p;size_t z;} a[]={
  {"home.i64",r->home,(size_t)r->V*8},{"bank.i64",r->bank,(size_t)r->V*8},
  {"owner.i64",r->owner,(size_t)r->V*8},{"width.i64",r->width,(size_t)r->V*8},{"begin.i64",r->begin,(size_t)r->V*8},
  {"end.i64",r->end,(size_t)r->V*8},{"record.i64",r->record,(size_t)r->R*8},
  {"frame.i64",r->frame,(size_t)r->F*8},{"saved.i64",r->saved,(size_t)r->F*8},
  {"phys_count.i64",r->phys_count,8},
  {"phys_blocks.i64",r->phys_blocks,(size_t)(r->K+r->Gphys+1)*8},{"phys_functions.i64",r->phys_functions,(size_t)(r->K+r->Gphys)*8},
  {"edge_active.i64",r->edge_active,(size_t)r->Gphys*8},{"active_blocks.u8",r->active_blocks,(size_t)(r->K+r->Gphys)},
  {"physical_headers.i64",r->phys_headers,(size_t)r->H*16*8},
  {"physical_operands.i64",r->phys_operands,(size_t)r->H*14*8},
  {"moves.i64",r->moves,(size_t)r->P*8*8},
  {"move_mask.u8",r->move_mask,(size_t)r->P}
 };
 for(size_t i=0;i<sizeof(a)/sizeof(a[0]);i++){
  if(!a[i].p||!a[i].z)continue;void*x=malloc(a[i].z);if(!x)continue;
  if(!t->read_bytes(t->user,x,a[i].p,a[i].z)){char p[1024];if(snprintf(p,sizeof p,"%s\\%s%s",d,tag?tag:"",a[i].n)>0&&strlen(p)<sizeof p){FILE*f=fopen(p,"wb");if(f){fwrite(x,1,a[i].z,f);fclose(f);}}}free(x);
 }
}
static void e15_ra_capture_buf(const E2Runtime*t,const char*name,const void*p,size_t z){
 const char*d=getenv("NCC_RA_CAPTURE_DIR");if(!d||!*d||!t||!t->read_bytes||!name||!p||!z)return;if(t->sync(t->user))return;void*x=malloc(z);if(!x)return;
 if(!t->read_bytes(t->user,x,p,z)){char q[1024];if(snprintf(q,sizeof q,"%s\\%s",d,name)>0&&strlen(q)<sizeof q){FILE*f=fopen(q,"wb");if(f){fwrite(x,1,z,f);fclose(f);}}}free(x);
}
static void e15_ra_capture(const E2Runtime*t,const E2Result*r){e15_ra_capture_tag(t,r,NULL);}
static void e15_machine_capture(const E2Runtime*t,const E2Machine*m,const char*tag){
 const char*d=getenv("NCC_RA_CAPTURE_DIR");if(!d||!*d||!t||!m||!t->read_bytes||m->B!=1)return;
 if(t->sync(t->user))return;I n=0;if(t->read_bytes(t->user,&n,m->count,8)||n<0||n>m->M)return;
 char name[128];snprintf(name,sizeof name,"%smachine_count.i64",tag?tag:"");e15_ra_capture_buf(t,name,m->count,8);
 snprintf(name,sizeof name,"%smachine_headers.i64",tag?tag:"");e15_ra_capture_buf(t,name,m->headers,(size_t)n*8*8);
 snprintf(name,sizeof name,"%smachine_operands.i64",tag?tag:"");e15_ra_capture_buf(t,name,m->operands,(size_t)n*21*8);
 snprintf(name,sizeof name,"%smachine_fn_size.i64",tag?tag:"");e15_ra_capture_buf(t,name,m->fn_size,(size_t)m->F*8);
 snprintf(name,sizeof name,"%smachine_fn_offsets.i64",tag?tag:"");e15_ra_capture_buf(t,name,m->fn_offsets,(size_t)(m->F+1)*8);
}
static void *reserve(const E2Runtime *rt,E2Result *r,size_t n,size_t s){void *p=0;if(r->error)return 0;if(!n)n=1;if(n>SIZE_MAX/s||r->allocation_count>=128||n*s>SIZE_MAX-r->allocated){r->error=1;return 0;}int rc=rt->alloc(rt->user,&p,n*s);if(rc||!p){fprintf(stderr,"backend allocation failed: bytes=%zu retained=%zu rc=%d\n",n*s,r->allocated,rc);r->error=rc?rc:1;return 0;}r->allocated+=n*s;r->allocations[r->allocation_count++]=p;return p;}
static void launch(const E2Runtime *rt,E2Result *r,const char *name,I n,I b,void **a){if(r->error||!n)return;if(n<0||n>INT_MAX||b<1||b>65535){r->error=1;return;}r->error=rt->launch(rt->user,name,(unsigned)n,(unsigned)b,a);r->launches++;if(r->error)fprintf(stderr,"backend kernel launch failed: %s lanes=%lld batch=%lld rc=%d\n",name,n,b,r->error);}
/* Arguments are scalar capacity metadata and opaque device addresses only. */
#define RUN(name,n,b,...) do {void *aa[]={__VA_ARGS__};launch(rt,r,#name,n,b,aa);} while(0)
static void copy(const E2Runtime *rt,E2Result *r,void *d,const void *s,size_t n){if(!r->error&&n)r->error=rt->copy(rt->user,d,s,n);}
static void fill(const E2Runtime *rt,E2Result *r,I B,I N,I value,I *out){RUN(ncc_e2_fill,N,B,&N,&value,&out);}
static void fill_u(const E2Runtime *rt,E2Result *r,I B,I N,U value,U *out){RUN(ncc_e2_fill_u,N,B,&N,&value,&out);}
static void sort(const E2Runtime *rt,E2Result *r,I B,I N,const I *keys,I *sorted,I *perm,I *scratch,I *pscratch){I *a=sorted,*b=scratch,*p=perm,*q=pscratch;copy(rt,r,a,keys,(size_t)B*N*8);RUN(ncc_e2_iota,N,B,&N,&p);for(I w=1;w<N;w*=2){RUN(ncc_e2_merge,N,B,&N,&w,&a,&p,&b,&q);I *t=a;a=b;b=t;t=p;p=q;q=t;}if(a!=sorted){copy(rt,r,sorted,a,(size_t)B*N*8);copy(rt,r,perm,p,(size_t)B*N*8);}}
static void scan(const E2Runtime *rt,E2Result *r,I B,I N,int mode,const I *input,I *out,I *scratch){I *a=out,*b=scratch;copy(rt,r,a,input,(size_t)B*N*8);for(I step=1;step<N;step*=2){RUN(ncc_e2_scan,N,B,&N,&step,&mode,&a,&b);I *t=a;a=b;b=t;}if(a!=out)copy(rt,r,out,a,(size_t)B*N*8);}
static void exclusive(const E2Runtime *rt,E2Result *r,I B,I N,const I *in,I *out,I *tmp,I *scratch){scan(rt,r,B,N,0,in,tmp,scratch);RUN(ncc_e2_exclusive,N+1,B,&N,&tmp,&out);}
int e2_release(const E2Runtime *rt,E2Result*r){int rc=rt->sync(rt->user);while(r->allocation_count){int x=rt->release(rt->user,r->allocations[--r->allocation_count]);if(!rc)rc=x;}return rc;}

/* The original E3 optimizer ran immediately after plan construction.  The
 * native E15 path retained its later SSA transactions but accidentally
 * omitted this GPU-resident pass, leaving constant arithmetic in the packet
 * presented to the Win64 backend.  Keep the recovered pass verbatim at the
 * original boundary; all decisions and mutations remain device-side. */
static int e15_ssa_optimize(const E2Runtime*rt,E2FinalSSA*f,E2Result*out){
 if(!rt||!f||!out)return 1;memset(out,0,sizeof *out);E2Result*r=out;E2SSA*s=&f->ssa;I B=s->B,C=s->C,E=s->E,P=s->P;
 I*rows=(I*)s->rows,*args=(I*)s->args,*mem=(I*)s->mem,*phi=(I*)s->phi;unsigned char*live=(unsigned char*)s->live,*active=f->active;U*status=(U*)s->producer;const I*counts=s->counts,*event=s->order;
 I *value=PTR(I,B*C),*rank=PTR(I,B*C),*keys=PTR(I,B*C),*sorted=PTR(I,B*C),*perm=PTR(I,B*C),*tmp=PTR(I,B*C),*ptmp=PTR(I,B*C),*order=PTR(I,B*C),*order2=PTR(I,B*C),*heads=PTR(I,B*C),*rep=PTR(I,B*C),*rep2=PTR(I,B*C);unsigned char*good=PTR(unsigned char,B*C),*pure=PTR(unsigned char,B*C);U*seed=PTR(U,B*C),*next=PTR(U,B*C),*bad=PTR(U,B);
 for(int k=0;k<3;k++){RUN(ncc_e2_opt_fold,C,B,&C,&counts,&rows,&args,&mem,&live,&status,&value,&good);RUN(ncc_e2_opt_fold_apply,C,B,&C,&good,&value,&rows,&args);}
 fill(rt,out,B,C,C,rank);RUN(ncc_e2_opt_rank,E,B,&C,&E,&counts,&event,&rank,&status);RUN(ncc_e2_opt_pure,C,B,&C,&counts,&rows,&args,&mem,&live,&rank,&status,&pure);sort(rt,out,B,C,rank,sorted,order,tmp,ptmp);
 for(I field=6;field>=0;field--){RUN(ncc_e2_opt_keys,C,B,&C,&field,&order,&rows,&args,&keys);sort(rt,out,B,C,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_gather,C,B,&C,&order,&perm,&order2);I*t=order;order=order2;order2=t;}
 RUN(ncc_e2_opt_heads,C,B,&C,&order,&rows,&args,&pure,&heads);scan(rt,out,B,C,1,heads,sorted,tmp);RUN(ncc_e2_opt_cse_rep,C,B,&C,&order,&sorted,&rep);
 I L=C>P?C:P,remap_mem=1;RUN(ncc_e2_opt_apply,L,B,&C,&P,&remap_mem,&counts,&rep,&args,&mem,&phi,&f->rep,&active,&live,&status);
 fill_u(rt,out,B,C,0,seed);fill_u(rt,out,B,1,0,bad);I M=C*32>P?C*32:P;RUN(ncc_e2_opt_seed,M,B,&C,&P,&counts,&args,&phi,&pure,&live,&seed,&status);
 for(I i=0;i<C&&i<128;i++){copy(rt,out,next,seed,(size_t)B*C*4);RUN(ncc_e2_opt_dep,C*2,B,&C,&counts,&args,&pure,&live,&seed,&next,&status);U*t=seed;seed=next;next=t;}
 RUN(ncc_e2_opt_residual,C*2,B,&C,&counts,&args,&pure,&live,&seed,&bad,&status);RUN(ncc_e2_opt_dead,C,B,&C,&pure,&seed,&bad,&live);
 RUN(ncc_e2_opt_identity,C,B,&C,&counts,&rows,&args,&mem,&live,&status,&rep);for(I i=1;i<=C;i*=2){RUN(ncc_e2_ssa_jump,C,B,&C,&rep,&rep2,&status);I*t=rep;rep=rep2;rep2=t;}
 RUN(ncc_e2_ssa_alias_check,C,B,&C,&rep,&status);remap_mem=0;RUN(ncc_e2_opt_apply,L,B,&C,&P,&remap_mem,&counts,&rep,&args,&mem,&phi,&f->rep,&active,&live,&status);RUN(ncc_e2_opt_verify,L,B,&C,&P,&counts,&rows,&args,&phi,&mem,&live,&status);
 int rc=out->error;int x=e2_release(rt,out);return rc?rc:x;
}
static const ResidentTensorLeaf*ba_leaf(const ResidentTensorPacket*,const char*);
static void e15_fixed_dump(const E2Runtime*t,const char*dir,int index,const ResidentTensorLeaf*l){if(!t||!t->read_bytes||!dir||!*dir||!l||!l->data||!l->storage_bytes)return;char path[1024];if(snprintf(path,sizeof path,"%s\\leaf_%02d.bin",dir,index)<0||strlen(path)>=sizeof path)return;void*b=malloc(l->storage_bytes);if(!b)return;if(!t->read_bytes(t->user,b,l->data,l->storage_bytes)){FILE*f=fopen(path,"wb");if(f){fwrite(b,1,l->storage_bytes,f);fclose(f);}}free(b);}
static void e15_mir_stage_dump(const E2Runtime*t,const char*tag,const void*h,const void*o,const I*count,I cap){const char*dir=getenv("NCC_MIR_STAGE_DUMP_DIR");if(!t||!t->read_bytes||!dir||!*dir||!h||!o||!count||cap<1)return;if(t->sync(t->user))return;I n=0;if(t->read_bytes(t->user,&n,count,8)||n<0||n>cap)return;char hp[1024],op[1024],cp[1024];if(snprintf(hp,sizeof hp,"%s\\%s_headers.i64",dir,tag)<0||snprintf(op,sizeof op,"%s\\%s_operands.i64",dir,tag)<0||snprintf(cp,sizeof cp,"%s\\%s_count.i64",dir,tag)<0||strlen(hp)>=sizeof hp||strlen(op)>=sizeof op||strlen(cp)>=sizeof cp)return;size_t hb=(size_t)n*16*8,ob=(size_t)n*14*8;void*hh=malloc(hb?hb:1),*oo=malloc(ob?ob:1);if(!hh||!oo){free(hh);free(oo);return;}int ok=!t->read_bytes(t->user,hh,h,hb)&&!t->read_bytes(t->user,oo,o,ob);if(ok){FILE*f=fopen(hp,"wb");if(f){fwrite(hh,1,hb,f);fclose(f);}else ok=0;f=fopen(op,"wb");if(f){fwrite(oo,1,ob,f);fclose(f);}else ok=0;f=fopen(cp,"wb");if(f){fwrite(&n,1,8,f);fclose(f);}else ok=0;}free(hh);free(oo);if(ok)fprintf(stderr,"MIR stage %s count=%lld\\n",tag,(long long)n);}
static int e6_run_internal(const E2Runtime *rt,const E2SSA*s,int passes,E2Result*r,const BackendOptimizationAssets*asset,int win64,const LiveSchedulingAssets*schedule,const ResidentTensorPacket*original,const RegionalCandidates*regional,InlineTileWorkspace*region_work){
 if(!rt||!s||!r||!rt->alloc||!rt->release||!rt->copy||!rt->launch||!rt->sync)return 1;
 memset(r,0,sizeof *r);I B=s->B,C=s->C,E=s->E,K=s->K,F=s->F,G=s->G,P=s->P,O=s->O;
 if(B<1||B>65535||C<1||C>1000000||E<0||E>C||K<1||K>4096||F<1||F>C||G<0||G>1000000||P<0||P>1000000||O<1||O>4000000||passes<1||passes>10||!s->rows||!s->args||!s->counts||!s->targets||!s->mem||!s->call||!s->live||!s->producer||!s->blocks||(E&&!s->order)||(G&&!s->edges)||(P&&!s->phi))return 1;
 I V=3*C,W=(V+31)/32,R=V+C+P,L=R>O?R:O;if(K>L)L=K;if(C>L)L=C;if(B*K*W>32000000||B*L>32000000)return 1;
 r->B=B;r->C=C;r->O=O;r->K=K;r->F=F;r->P=P;r->V=V;r->W=W;r->R=R;
 const I *counts=s->counts,*rows=s->rows,*args=s->args,*targets=s->targets,*mem=s->mem,*call=s->call,*order=s->order,*edges=s->edges,*blocks=s->blocks,*phi=s->phi;const unsigned char *live=s->live;const U *producer=s->producer;
 I *rank=PTR(I,B*C),*keys=PTR(I,B*L),*length=PTR(I,B*C),*param=PTR(I,B*F*32),*sorted=PTR(I,B*L),*perm=PTR(I,B*L),*tmp=PTR(I,B*L),*ptmp=PTR(I,B*L),*gather=PTR(I,B*L),*scanout=PTR(I,B*L),*scanbuf=PTR(I,B*L);
 I *headers=NULL,*operands=NULL,*abi=r->abi=PTR(I,B*C*32),*total=r->count=PTR(I,B),*blockoff=r->block_offsets=PTR(I,B*(K+1)),*roworder=r->row_order=PTR(I,B*C),*rowoff=r->row_offsets=PTR(I,B*(C+1));U *ms=r->mir_status=PTR(U,B),*errors=PTR(U,B);
 fill_u(rt,r,B,1,0,ms);fill_u(rt,r,B,1,0,errors);fill(rt,r,B,C,-1,rank);fill(rt,r,B,F*32,0,param);fill(rt,r,B,C*32,-1,abi);
 RUN(ncc_e2_mir_rank_events,E,B,&C,&E,&counts,&order,&producer,&rank,&ms);
 RUN(ncc_e2_mir_plan_rows,C,B,&C,&E,&K,&F,&counts,&rows,&args,&live,&targets,&call,&rank,&producer,&keys,&length,&param,&ms);
 sort(rt,r,B,C,keys,sorted,perm,tmp,ptmp);copy(rt,r,roworder,perm,(size_t)B*C*8);
 RUN(ncc_e2_gather,C,B,&C,&length,&perm,&gather);exclusive(rt,r,B,C,gather,rowoff,scanout,scanbuf);
 /* Exact initial MIR row count is already produced by the device scan.
  * Use only scalar capacity metadata. Keep the original allocation contract
  * for small, batched and non-Win64 paths. Never truncate a learned pass. */
 E2SSA sized=*s;
 if(win64&&B==1&&O>65535&&rt->read_capacity&&!r->error){
  I actual=0,upper=O;int rc=rt->read_capacity(rt->user,&actual,rowoff+C);
  if(rc||actual<0||actual>upper){fprintf(stderr,"initial MIR capacity rejected rc=%d actual=%lld upper=%lld\n",rc,actual,upper);r->error=rc?rc:1;}
  else{O=actual?actual:1;sized.O=O;s=&sized;r->O=O;
   if(getenv("NCC_DIAGNOSTIC_STAGES"))fprintf(stderr,"initial MIR capacity: %lld -> %lld rows\n",upper,O);
  }
 }
 if(!r->error&&schedule&&O>65535/B){fprintf(stderr,"R11 MIR candidate capacity exceeds current launch limit: O=%lld B=%lld\n",O,B);r->error=1;}
 headers=r->headers=PTR(I,B*O*16);operands=r->operands=PTR(I,B*O*14);
 RUN(ncc_e2_block_offsets,K+1,B,&C,&K,&sorted,&rowoff,&blockoff);
 RUN(ncc_e2_mir_expand_rows,C,B,&C,&E,&F,&O,&counts,&rows,&args,&live,&targets,&mem,&call,&perm,&rowoff,&param,&producer,&headers,&operands,&abi,&ms,&errors);
 RUN(ncc_e2_mir_finalize,B,1,&B,&C,&O,&rowoff,&producer,&ms,&errors,&total);
 e15_mir_stage_dump(rt,"initial",headers,operands,total,O);
 /* Restore original fixed-loop MIR fusion against the CURRENT MIR. Its
  * device certificate checks every binding, exclusive use and shape before
  * committing. G4B17F independently binds against this live MIR. */
#ifdef NCC_R20_INLINE
 E2Result before={0};LiveSchedulingAssets composed={0};
 I *old_h=NULL,*old_o=NULL,*old_ro=NULL,*old_order=NULL,*old_n=NULL;
 if(regional&&region_work&&schedule&&win64&&!r->error){
  old_h=reserve(rt,&before,O*16,8);old_o=reserve(rt,&before,O*14,8);
  old_ro=reserve(rt,&before,C+1,8);old_order=reserve(rt,&before,C,8);old_n=reserve(rt,&before,1,8);
  copy(rt,&before,old_h,headers,(size_t)O*16*8);copy(rt,&before,old_o,operands,(size_t)O*14*8);
  copy(rt,&before,old_ro,rowoff,(size_t)(C+1)*8);copy(rt,&before,old_order,roworder,(size_t)C*8);copy(rt,&before,old_n,total,8);
  if(before.error)r->error=before.error;
 }
#else
 (void)regional;(void)region_work;
#endif
 if(win64&&asset&&asset->recovery&&!r->error){const RecoveredOptimizationAssets*ar=asset->recovery;
  /* The legacy pre-bound region path still excludes these passes. The new
   * default path builds its guard after the live-MIR transactions below. */
  if(ar->fixed_good&&ar->fixed_bind&&(!schedule||!schedule->region_guard)
#ifndef NCC_R20_INLINE
     &&!ar->k5_live_stats
#endif
  ){
   I*st=PTR(I,1);const I*good=ar->fixed_good;
#ifdef NCC_R20_INLINE
   I*checked=PTR(I,1);if(!r->error)r->error=r20_fixed_gate(rt,s,good,ar->fixed_bind,checked);good=checked;
#endif
   if(!r->error)r->error=fuse_fixed_loop_instructions(rt,s,r,good,ar->fixed_bind,st);
   if(!r->error&&getenv("NCC_DIAGNOSTIC_STAGES")&&rt->read_capacity){I hs=0,hc=0;int e=rt->read_capacity(rt->user,&hs,st);if(!e&&r->count)e=rt->read_capacity(rt->user,&hc,r->count);if(e)r->error=e;else fprintf(stderr,"fixed-loop fusion: stats=%lld mir_count=%lld\n",(long long)hs,(long long)hc);}
  }
  /* g4b17r-fixed stops after the qualified fixed-loop transaction here.
   * The Python fixed mode does not apply the older R19 whole-region bank;
   * fixed_good is populated only for that route. */
  if(ar->whole_region&&!ar->fixed_good&&ar->rep&&ar->active&&!r->error&&(!schedule||!schedule->region_guard)){
   I*st=PTR(I,2);if(!r->error)r->error=dispatch_region_layouts(rt,s,ar->rep,ar->active,r,ar->whole_region,st);
  }
 }
 e15_mir_stage_dump(rt,"post_fixed",headers,operands,total,O);
 if(asset&&!r->error){MIRRewriteView m={B,O,K+1,C+1,headers,operands,total,blockoff,rowoff,ms};E2Result scratch;I*edits=0;int rc=rewrite_mir_compare_branches(rt,s,&m,asset->weights,asset->mir_program,asset->mir_drop,asset->lookup,&scratch,&edits);if(!rc)rc=release_mir_rewrite(rt,&scratch);if(rc)r->error=rc;}
 e15_mir_stage_dump(rt,"post_e6",headers,operands,total,O);
#ifdef NCC_R20_INLINE
 if(regional&&region_work&&schedule&&win64&&!r->error){
  /* Exclude entire functions touched by earlier MIR passes (including
   * same-size edits). Rebuild the original identity guard from surviving
   * R19 proposals; all filtering and guard decisions stay on the device. */
  I Q=3*C,cap=regional->C,*guard=PTR(I,C);
  if(!r->error)r->error=r20_region_prune(rt,s,r,old_n,old_order,old_ro,old_h,old_o,regional,region_work);
  fill(rt,r,1,C,0,guard);RUN(ncc_bn_protect,Q,1,&C,&Q,&cap,&regional->reason,&regional->count,&regional->ids,&region_work->length,&guard);
  composed=*schedule;composed.region_guard=guard;composed.identity_guard=1;schedule=&composed;
 }
 if(before.allocation_count){int e=e2_release(rt,&before);if(!r->error)r->error=e;}
#endif
#ifdef NCC_R20_INLINE
 /* The Python learned MIR sequence runs before ABI adaptation and scheduling. */
 if(asset&&asset->recovery&&asset->recovery->address&&!r->error&&(win64||(schedule&&schedule->region_guard&&schedule->identity_guard)))r->error=rewrite_address_modes(rt,s,r,asset->recovery->address,schedule?schedule->region_guard:NULL);
 e15_mir_stage_dump(rt,"post_g4b16c",headers,operands,total,O);
 if(asset&&asset->recovery&&asset->recovery->g3c&&!r->error&&(win64||(schedule&&schedule->region_guard&&schedule->identity_guard)))r->error=rewrite_instruction_selection(rt,s,r,asset->recovery->g3c,schedule?schedule->region_guard:NULL);
 e15_mir_stage_dump(rt,"post_g3c",headers,operands,total,O);
 if(win64&&B==1&&asset&&asset->recovery&&!r->error)r->error=g4b15_branch_run(rt,s,r,schedule?schedule->region_guard:NULL);
 e15_mir_stage_dump(rt,"post_branch",headers,operands,total,O);
 if(win64&&B==1&&asset&&asset->recovery&&!r->error)r->error=g4b15_immediate_run(rt,s,r,schedule?schedule->region_guard:NULL);
 e15_mir_stage_dump(rt,"post_immediate",headers,operands,total,O);
#endif
 if(win64&&!r->error){
  I*wn=PTR(I,B),*outgoing=PTR(I,B*C);unsigned char*wv=PTR(unsigned char,B);
  RUN(ncc_ba_ssa_count,1,B,&counts,&wn);
  if(!r->error){
   const ResidentTensorLeaf *decl=ba_leaf(original,"/metadata/symbols/signature_index/declaration"),*vari=ba_leaf(original,"/metadata/symbols/signature_index/variadic"),*fpv=ba_leaf(original,"/metadata/types/function_pointer_variadic"),*fpc=ba_leaf(original,"/metadata/types/function_pointer_count");
   if(decl&&vari&&fpv&&fpc&&decl->rank==2&&vari->rank==2&&fpv->rank==2&&fpc->rank==1&&decl->dim[0]==(size_t)B&&vari->dim[0]==(size_t)B&&fpv->dim[0]==(size_t)B&&fpc->dim[0]==(size_t)B&&decl->dim[1]==vari->dim[1]&&decl->dtype==E17AP_BOOL&&vari->dtype==E17AP_BOOL&&fpv->dtype==E17AP_I64&&fpc->dtype==E17AP_I64){E17AXCallMetadata meta={(I)decl->dim[1],(I)fpv->dim[1],decl->data,vari->data,fpv->data,fpc->data};I*flags=PTR(I,B*C);if(!r->error)r->error=e17ax_adapt_mir_extended(rt,B,C,O,wn,rows,args,live,abi,outgoing,total,headers,operands,ms,wv,&meta,flags);}
   else r->error=e17ax_adapt_mir(rt,B,C,O,wn,rows,args,live,abi,outgoing,total,headers,operands,ms,wv);
  }
 e15_mir_stage_dump(rt,"post_adapt",headers,operands,total,O);
 }
 /* Python g4b17r hands the allocator the post-adaptation MIR directly. The
  * native schedule/rotation transaction belongs to other explicitly scheduled
  * modes and would reorder this mode's MIR before RA. */
 if(schedule&&!r->error&&!(win64&&B==1))r->error=schedule_live_instructions(rt,s,r,schedule);
 /* R19 consumes original SSA identities. E17bf supplies the device-side
  * function protection mask before allowing R11 deletion in ELF mode. */
 if(schedule&&schedule->defuse_stats&&!r->error){
  if(schedule->defuse_apply&&!win64&&!schedule->region_guard)r->error=1;
  else r->error=rewrite_live_def_use_guarded_mode(rt,s,r,&schedule->defuse,schedule->defuse_stats,schedule->defuse_apply,schedule?schedule->region_guard:NULL,schedule->identity_guard);
 }
 /* The historical g4b17r Python driver has no R16 MIR rotation pass. Keep
  * this native path at the same pre-RA MIR boundary; R16 remains available
  * only to the separate native modes that explicitly select it. */
 e15_mir_stage_dump(rt,"pre_ra",headers,operands,total,O);
 /* RA counts are copied from the existing device AoS counts. */
 I *rcount=PTR(I,B*3);RUN(ncc_e2_ra_counts,B,1,&B,&counts,&rcount);
 I *begin=r->begin=PTR(I,B*V),*end=r->end=PTR(I,B*V),*owner=r->owner=PTR(I,B*V),*bank=r->bank=PTR(I,B*V),*width=r->width=PTR(I,B*V),*block=PTR(I,B*V),*defpos=PTR(I,B*V),*first=PTR(I,B*K),*last=PTR(I,B*K),*objsize=PTR(I,B*C),*objowner=PTR(I,B*C),*degrees=PTR(I,B*K),*cursor=PTR(I,B*K),*ptr=PTR(I,B*(K+1)),*succ=PTR(I,B*(G?G:1));
 U *status=r->ra_status=PTR(U,B),*use=PTR(U,B*K*W),*defs=PTR(U,B*K*W),*eu=PTR(U,B*K*W),*li=r->live_in=PTR(U,B*K*W),*lo=r->live_out=PTR(U,B*K*W),*alt=PTR(U,B*K*W);
 fill_u(rt,r,B,1,0,status);fill_u(rt,r,B,1,0,errors);fill(rt,r,B,V,LLONG_MAX,begin);fill(rt,r,B,V,0,end);fill(rt,r,B,V,-1,owner);fill(rt,r,B,V,-1,block);fill(rt,r,B,V,0,bank);fill(rt,r,B,V,0,width);
 RUN(ncc_e2_first_last,K,B,&K,&blockoff,&first,&last);fill(rt,r,B,C,0,objsize);fill(rt,r,B,C,-1,objowner);fill(rt,r,B,K,0,degrees);fill(rt,r,B,K,0,cursor);fill_u(rt,r,B,K*W,0,use);fill_u(rt,r,B,K*W,0,defs);fill_u(rt,r,B,K*W,0,eu);fill_u(rt,r,B,K*W,0,li);fill_u(rt,r,B,K*W,0,lo);fill_u(rt,r,B,K*W,0,alt);
 RUN(ncc_e2_ra_definitions,O,B,&O,&V,&K,&F,&total,&headers,&producer,&ms,&status,&begin,&end,&owner,&block,&bank,&width,&first,&last,&objsize,&objowner);if(win64&&B==1)e15_ra_capture_tag(rt,r,"defs_");copy(rt,r,defpos,begin,(size_t)B*V*8);
 RUN(ncc_e2_ra_uses,O*32,B,&C,&O,&V,&K,&W,&total,&headers,&operands,&args,&defpos,&block,&producer,&ms,&status,&begin,&end,&use,&defs,&objsize,&objowner,&errors);if(win64&&B==1)e15_ra_capture_tag(rt,r,"uses_");
 RUN(ncc_e2_ra_edge_count,G,B,&G,&K,&rcount,&edges,&blocks,&producer,&ms,&status,&degrees,&errors);RUN(ncc_e2_ra_merge,B,1,&B,&status,&errors);
 exclusive(rt,r,B,K,degrees,ptr,scanout,scanbuf);RUN(ncc_e2_ra_edge_scatter,G,B,&G,&K,&rcount,&edges,&ptr,&cursor,&succ,&producer,&ms,&status);
 RUN(ncc_e2_ra_phi_uses,P,B,&P,&C,&V,&K,&W,&rcount,&phi,&rows,&live,&defpos,&first,&last,&producer,&ms,&status,&begin,&end,&eu,&errors);RUN(ncc_e2_ra_merge,B,1,&B,&status,&errors);
 U *old=li,*next=alt;for(I i=0;i<=K;i++){RUN(ncc_e2_ra_live_round,K*W,B,&K,&G,&W,&ptr,&succ,&use,&defs,&eu,&producer,&ms,&status,&old,&next,&lo);if(i==K)RUN(ncc_e2_ra_live_check,K*W,B,&K,&W,&old,&next,&producer,&ms,&status,&errors);U*t=old;old=next;next=t;}
 if(old!=li)copy(rt,r,li,old,(size_t)B*K*W*4);RUN(ncc_e2_ra_merge,B,1,&B,&status,&errors);RUN(ncc_e2_ra_interval_hulls,V,B,&K,&V,&W,&li,&lo,&first,&last,&owner,&begin,&end);if(win64&&B==1)e15_ra_capture_tag(rt,r,"hull_");

 /* Snapshot the allocator inputs, not the SSA row mask. */
 if (win64 && B == 1 && !r->error && getenv("NCC_RA_CAPTURE_DIR")) {
     const size_t bytes = (size_t)K * W * sizeof(U);
     e15_ra_capture_buf(rt, "live_in.u32", li, bytes);
     e15_ra_capture_buf(rt, "live_out.u32", lo, bytes);
     e15_ra_capture_buf(rt, "edge_uses.u32", eu, bytes);
     e15_ra_capture_buf(rt, "uses.u32", use, bytes);
     e15_ra_capture_buf(rt, "definitions.u32", defs, bytes);
 }
 I *calls=PTR(I,B*(O+1)),*home=r->home=PTR(I,B*V),*endkeys=PTR(I,B*V),*candidate=PTR(I,B*V),*cross=PTR(I,B*V),*existing=PTR(I,B*V),*prefix=PTR(I,B*V),*suffix=PTR(I,B*V);
 RUN(ncc_e2_call_flags,O,B,&O,&total,&headers,&gather);exclusive(rt,r,B,O,gather,calls,scanout,scanbuf);fill(rt,r,B,V,-1,home);
 for(I i=0;i<2*passes;i++){I pass=i%passes;RUN(ncc_e2_ra_candidates,V,B,&pass,&O,&V,&begin,&end,&owner,&bank,&home,&calls,&producer,&ms,&status,&keys,&endkeys,&candidate,&cross,&existing);sort(rt,r,B,V,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_gather,V,B,&V,&endkeys,&perm,&gather);if(i>=passes){RUN(ncc_e2_ra_filter_prepare,V,B,&V,&sorted,&perm,&gather,&home,&suffix);scan(rt,r,B,V,2,suffix,prefix,scanbuf);RUN(ncc_e2_ra_filter_apply,V,B,&V,&sorted,&perm,&gather,&prefix,&home,&candidate);}scan(rt,r,B,V,1,gather,prefix,scanbuf);RUN(ncc_e2_gather,V,B,&V,&existing,&perm,&gather);scan(rt,r,B,V,2,gather,suffix,scanbuf);RUN(ncc_e2_ra_choose,V,B,&O,&V,&perm,&sorted,&prefix,&suffix,&endkeys,&begin,&owner,&candidate,&home);}
 /* Python g4b17r uses the qualified R9/R10 hole transaction immediately
  * after baseline homes and before affinity/global promotion. */
 if(win64&&B==1)e15_ra_capture_tag(rt,r,"baseline_");
 if(win64&&B==1&&asset&&asset->recovery&&!r->error){
  int r9rc=rt->sync(rt->user);
  if(r9rc)r->error=r9rc;
  if(!r->error)
  r9rc=e17_r9_allocate(rt,V,K,O,W,owner,block,begin,end,first,last,home,bank,(const I*)li,(const I*)lo,(const I*)use,(const I*)defs,(const I*)eu,phi,counts,headers,operands,total,F,rows,live,objowner,objsize,width,NULL,NULL);
  if(r9rc)r->error=r9rc;
  if(!r->error&&win64&&B==1)e15_ra_capture_tag(rt,r,"r9_");
 }
 if(asset&&asset->recovery&&asset->recovery->r6&&!r->error){I *stats=asset->recovery->r6_stats;if(!stats){stats=PTR(I,2);}if(!r->error){fill(rt,r,1,2,0,stats);if(!win64&&F<=8&&!r->error)r->error=e17bn_r6(rt,s,r,asset->recovery->r6,stats);if(!r->error)r->error=e17bw_r6(rt,s,r,asset->recovery->r6,stats,win64);}}
 if (win64 && B == 1 && !r->error && asset && asset->recovery)
     e15_ra_capture_buf(rt, "r6_home.i64", home, (size_t)V * sizeof(I));
 if(asset&&asset->recovery&&!r->error)r->error=e17bo_g2b(rt,s,r,win64);
 if (win64 && B == 1 && !r->error && asset && asset->recovery)
     e15_ra_capture_buf(rt, "g2_home.i64", home, (size_t)V * sizeof(I));
 if(asset&&asset->recovery&&!r->error){
  /* g4b17r-fixed maps to Python g4b13-joint -> g4b12-repack.  Preserve
   * that qualified static selector; learned G4B12 remains active elsewhere. */
  const float *g4b12=(asset->recovery->fixed?NULL:asset->recovery->g4b12_cost);
  if(g4b12||asset->recovery->fixed)r->error=e17bo_global_live_target(rt,s,r,g4b12,win64);
  if(!r->error&&win64&&B==1)e15_ra_capture_tag(rt,r,"global_");
 }
 /* R17 consolidated RegAlloc runs at the R6 transaction boundary. */
 I *sizes=PTR(I,B*R),*offset=PTR(I,B*(R+1)),*base=PTR(I,B*F),*objfirst=PTR(I,B*F),*record=r->record=PTR(I,B*R),*frame=r->frame=PTR(I,B*F),*saved=r->saved=PTR(I,B*F),*moves=r->moves=PTR(I,B*P*8);unsigned char *tied=r->tied=PTR(unsigned char,B*O),*mask=r->move_mask=PTR(unsigned char,B*P),*valid=r->valid=PTR(unsigned char,B);
 /* Round4 spill reuse and round3 phi scratch are stable GPU transactions in
  * the Python allocator.  Reuse the post-allocation RA buffers here rather
  * than introducing host-side payloads or another allocation family. */
 fill(rt,r,B,V,0,cross);if(P){RUN(ncc_e2_ra_reuse_mark,P,B,&P,&C,&phi,&rcount,&cross);if(win64&&B==1)e15_ra_capture_buf(rt,"reuse_mark.i64",cross,(size_t)V*8);}
 RUN(ncc_e2_ra_reuse_keys,V,B,&O,&V,&K,&C,&P,&owner,&block,&begin,&end,&home,&first,&last,&cross,&rows,&bank,&width,&objsize,&objowner,&phi,&live,&rcount,&keys,&candidate,&existing);sort(rt,r,B,V,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_ra_reuse_heads,V,B,&V,&sorted,&perm,&candidate,&existing,&begin,&end,&gather);scan(rt,r,B,V,1,gather,gather,ptmp);RUN(ncc_e2_ra_reuse_map,V,B,&V,&perm,&gather,&candidate,&existing);copy(rt,r,cross,candidate,(size_t)B*V*8);
 if(P){RUN(ncc_e2_ra_phi_prepare,P,B,&C,&P,&K,&V,&phi,&rows,&live,&owner,&home,&rcount,&mask,&keys);if(win64&&B==1){e15_ra_capture_buf(rt,"phi_good.u8",mask,(size_t)P);e15_ra_capture_buf(rt,"phi_keys1.i64",keys,(size_t)P*8);}sort(rt,r,B,P,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_ra_phi_heads,P,B,&P,&sorted,&perm,&gather);scan(rt,r,B,P,1,gather,gather,ptmp);RUN(ncc_e2_ra_phi_rank,P,B,&P,&perm,&gather,&candidate);RUN(ncc_e2_ra_phi_keys,P,B,&C,&P,&V,&phi,&owner,&mask,&candidate,&keys);if(win64&&B==1){e15_ra_capture_buf(rt,"phi_rank.i64",candidate,(size_t)P*8);e15_ra_capture_buf(rt,"phi_keys2.i64",keys,(size_t)P*8);}sort(rt,r,B,P,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_ra_phi_heads,P,B,&P,&sorted,&perm,&gather);scan(rt,r,B,P,1,gather,gather,ptmp);RUN(ncc_e2_ra_phi_map,P,B,&P,&perm,&gather,&mask,&candidate,&mask);}
 if(win64&&B==1){e15_ra_capture_buf(rt,"reuse_map.i64",cross,(size_t)V*8);e15_ra_capture_buf(rt,"reuse_keep.i64",existing,(size_t)V*8);e15_ra_capture_buf(rt,"phi_map.i64",candidate,(size_t)P*8);e15_ra_capture_buf(rt,"phi_keep.u8",mask,(size_t)P);}
 RUN(ncc_e2_ra_layout_records,R,B,&C,&V,&P,&F,&R,&owner,&home,&bank,&width,&objsize,&objowner,&phi,&rows,&live,&rcount,&existing,&mask,&keys,&sizes);sort(rt,r,B,R,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_gather,R,B,&R,&sizes,&perm,&gather);exclusive(rt,r,B,R,gather,offset,scanout,scanbuf);fill(rt,r,B,F,0,base);fill(rt,r,B,F,-1,objfirst);fill(rt,r,B,F,0,frame);fill(rt,r,B,F,0,saved);fill(rt,r,B,R,-1,record);
 RUN(ncc_e2_ra_group_starts,R,B,&C,&V,&R,&F,&sorted,&offset,&base,&objfirst);RUN(ncc_e2_ra_layout_finish,(R>O?R:O),B,&C,&V,&P,&F,&R,&O,&K,&perm,&sorted,&offset,&base,&objfirst,&home,&owner,&bank,&width,&objsize,&objowner,&headers,&operands,&total,&phi,&rows,&live,&rcount,&producer,&ms,&status,&record,&frame,&saved,&tied,&moves,&mask);
 {I zero=0,phi_base=V+C;RUN(ncc_e2_ra_apply_map,V,B,&V,&R,&zero,&cross,&record);if(P)RUN(ncc_e2_ra_apply_map,P,B,&P,&R,&phi_base,&candidate,&record);}
 if(P)RUN(ncc_e2_ra_direct_mask,P,B,&C,&V,&P,&K,&R,&phi,&rows,&rcount,&home,&bank,&width,&record,&mask,&producer,&ms,&status);
 if(!win64)RUN(ncc_bs_sysv_frame,F,B,&F,&saved);
 RUN(ncc_e2_ra_valid,B,1,&B,&producer,&ms,&status,&valid);
 /* Count / scan / write physical MIR. All phi snapshots and commits are
  * ordered by the original edge/task keys. No CPU access to selected homes. */
 I GG=G?G:1,T=2*P+GG,H=8*O+104*C+4*P+GG; r->Gphys=GG;
 /* Keep the existing capacity contract for other runtime adapters and batched
  * paths. Win64 production uses one translation unit and exact scalar bounds. */
 int compact_physical=win64&&B==1&&rt->read_capacity!=NULL;
 if((!compact_physical&&B*H>8947848)||B*T>32000000){r->error=1;}
 I *edge_routes=r->edge_routes=PTR(I,B*GG*2),*edgekeys=PTR(I,B*GG),*sortededges=PTR(I,B*GG),*edgeperm=PTR(I,B*GG),*edge_active=r->edge_active=PTR(I,B*GG),*edgeoff=PTR(I,B*(GG+1));
 I LL=T>GG?T:GG;if(O>LL)LL=O;I *rwtmp=PTR(I,B*LL),*rwptmp=PTR(I,B*LL),*rwscan=PTR(I,B*LL),*rwscanbuf=PTR(I,B*LL),*rwlen=PTR(I,B*T),*taskkeys=PTR(I,B*T),*sortedtasks=PTR(I,B*T),*taskperm=PTR(I,B*T),*taskoff=PTR(I,B*(T+1)),*bodylen=PTR(I,B*O),*bodyoff=PTR(I,B*(O+1));
 I *ph=PTR(I,compact_physical?16:B*H*16),*pa=PTR(I,compact_physical?14:B*H*14),*pn=r->phys_count=PTR(I,B),*pb=r->phys_blocks=PTR(I,B*(K+GG+1)),*pf=r->phys_functions=PTR(I,B*(K+GG));unsigned char *pv=r->phys_valid=PTR(unsigned char,B),*active=r->active_blocks=PTR(unsigned char,B*(K+GG));I *bscratch=PTR(I,B*O*30),*escratch=PTR(I,B*T*16),*estate=PTR(I,B*T);
 fill(rt,r,B,GG*2,-1,edge_routes);if(G)copy(rt,r,edge_routes,edges,(size_t)B*G*2*8);fill(rt,r,B,GG,0,edge_active);fill_u(rt,r,B,1,0,errors);
 RUN(ncc_e2_rw_edge_keys,GG,B,&GG,&K,&rcount,&edge_routes,&valid,&edgekeys);sort(rt,r,B,GG,edgekeys,sortededges,edgeperm,rwtmp,rwptmp);
 RUN(ncc_e2_rw_edge_plan,T,B,&C,&V,&K,&GG,&P,&T,&phi,&rows,&rcount,&mask,&home,&sortededges,&edgeperm,&valid,&taskkeys,&rwlen,&edge_active,&errors);RUN(ncc_e2_rw_edge_jumps,GG,B,&GG,&P,&T,&edge_active,&taskkeys,&rwlen);
 sort(rt,r,B,T,taskkeys,sortedtasks,taskperm,rwtmp,rwptmp);RUN(ncc_e2_gather,T,B,&T,&rwlen,&taskperm,&rwtmp);exclusive(rt,r,B,T,rwtmp,taskoff,rwscan,rwscanbuf);RUN(ncc_e2_edge_offsets,GG+1,B,&GG,&P,&T,&sortedtasks,&taskoff,&edgeoff);
 for(int emit=0;emit<2;emit++){
  if(emit&&compact_physical&&!r->error){
   I bound=H;int rc=physical_capacity(rt,bound,bodyoff+O,taskoff+T,&H);
   if(rc||H>8947848){fprintf(stderr,"physical MIR allocation bounds rejected rc=%d rows=%lld bound=%lld\n",rc,H,bound);r->error=rc?rc:1;}
   else {ph=PTR(I,H*16);pa=PTR(I,H*14);if(!r->error&&getenv("NCC_DIAGNOSTIC_STAGES"))fprintf(stderr,"physical MIR capacity: %lld -> %lld rows\n",bound,H);}
  }
  RUN(ncc_e2_rw_body_pass,O,B,&C,&O,&V,&K,&GG,&R,&H,&total,&headers,&operands,&home,&bank,&width,&record,&rows,&args,&abi,&sortededges,&edgeperm,&edgeoff,&valid,&bodyoff,&bodylen,&ph,&pa,&errors,&emit,&bscratch);
  if(!emit)exclusive(rt,r,B,O,bodylen,bodyoff,rwscan,rwscanbuf);
 }
 r->H=H;r->phys_headers=ph;r->phys_operands=pa;
 RUN(ncc_e2_rw_edge_emit,T,B,&C,&V,&K,&GG,&P,&R,&T,&O,&H,&taskperm,&taskoff,&bodyoff,&phi,&rows,&edge_routes,&blocks,&home,&bank,&width,&record,&sortedtasks,&valid,&ph,&pa,&errors,&escratch,&estate,&mask);
 RUN(ncc_e2_rw_finish,(K>GG?K:GG)+1,B,&B,&O,&H,&K,&GG,&T,&bodyoff,&taskoff,&blockoff,&edgeoff,&edge_routes,&blocks,&valid,&errors,&pn,&pv,&pb,&pf,&status);RUN(ncc_e2_active_blocks,K+GG,B,&K,&GG,&rcount,&edge_active,&active);
 if(win64&&B==1&&!r->error)e15_ra_capture_tag(rt,r,"preframe_");
 if(asset&&asset->recovery&&asset->recovery->g2_ranker&&!r->error)r->error=e17bo_g2c(rt,s,r,asset->recovery->g2_ranker);
 if(win64&&B==1&&!r->error)e15_ra_capture_tag(rt,r,"postg2_");
 if(win64&&!r->error){
  I *res=PTR(I,B*F),*downs=PTR(I,B*F),*ups=PTR(I,B*F),*ncalls=PTR(I,B*F),*net=PTR(I,B*H),*ns=PTR(I,B*H);U*bad=PTR(U,B);
  if(!r->error)r->error=e17ax_outgoing(rt,B,F,H,pn,ph,pa,frame,pv,res,downs,ups,ncalls,net,ns,bad);
  RUN(ncc_ba_frame_init_fixed,F,B,&F,&counts,&frame,&saved,&bad,&status);
  RUN(ncc_ba_frame_finish,1,B,&status,&pv,&pn);
  /* Python's Win64 pipeline exposes physical MIR after reserve_outgoing has
   * converted paired 137/138 stack adjustments to omitted 134 self-copies.
   * Keep a diagnostic-only witness at the same boundary so migration audits
   * do not compare pre-normalization native rows with post-normalization
   * Python rows.  Production compilation never reads this capture. */
  if(!r->error)e15_ra_capture_tag(rt,r,"postabi_");
  if(getenv("NCC_DIAGNOSTIC_STAGES")&&rt->read_bytes){rt->sync(rt->user);for(I q=0;q<F;q++){I fv=0,sv=0;unsigned av=0;rt->read_bytes(rt->user,&fv,frame+q,8);rt->read_bytes(rt->user,&sv,saved+q,8);rt->read_bytes(rt->user,&av,status,4);if(av){fprintf(stderr,"frame diagnostic f=%lld frame=%lld saved=0x%08x status=0x%08x\n",(long long)q,(long long)fv,(unsigned)sv,av);break;}}}
  if (!r->error && B == 1 && getenv("NCC_RA_CAPTURE_DIR")) {
      e15_ra_capture_buf(rt, "mir_count.i64", total, sizeof(I));
      e15_ra_capture_buf(rt, "physical_count.i64", pn, sizeof(I));
  }
  e15_ra_capture(rt,r);
 }
 if(r->error){int err=r->error;e2_release(rt,r);return err;}return 0;
}
int e2_run(const E2Runtime*rt,const E2SSA*s,int passes,E2Result*r){return e6_run_internal(rt,s,passes,r,0,0,NULL,NULL,NULL,NULL);}
int e2_machine_release(const E2Runtime *rt,E2Machine*m){return e2_release(rt,&m->storage);}
typedef struct {unsigned char*bytes,*valid;I stride;} BAUnwind;
static int machine_run_mode(const E2Runtime*rt,const E2SSA*s,const E2Result*src,const E2MachineSymbols*sy,I N,I M,I TEXT,int rounds,E2Machine*m,BAUnwind*uw,const BackendOptimizationAssets*asset,I*changed,const RegionalCandidates*regional,InlineTileWorkspace*work){
 if(!rt||!s||!src||!sy||!sy->references||!sy->functions||!m||N<1||N>src->H||M<1||M>2000000||TEXT<1||TEXT>32000000||rounds<1||rounds>128)return 1;
 memset(m,0,sizeof *m);E2Result*r=&m->storage;I B=src->B,H=src->H,F=src->F,K=src->K+src->Gphys,K0=src->K,T=N+F,L=T>M?T:M;if(F>L)L=F;if(B*L>8000000||B*TEXT>64000000)return 1;m->B=B;m->N=N;m->M=M;m->F=F;m->K=K;m->TEXT=TEXT;
 I *keys=PTR(I,B*T),*length=PTR(I,B*T),*sorted=PTR(I,B*T),*perm=PTR(I,B*T),*tmp=PTR(I,B*L),*ptmp=PTR(I,B*L),*gather=PTR(I,B*L),*scanout=PTR(I,B*L),*scanbuf=PTR(I,B*L),*offs=PTR(I,B*(T+1));
 I *h=m->headers=PTR(I,B*M*8),*a=m->operands=PTR(I,B*M*21),*n=m->count=PTR(I,B),*rowmap=PTR(I,B*(N+1)),*labels=PTR(I,B*N*4),*blockmap=PTR(I,B*K),*ranges=PTR(I,B*(F+1)),*entry=PTR(I,B*F),*first=PTR(I,B*F),*firstblock=PTR(I,B*F),*nf=PTR(I,B),*scratch=PTR(I,B*T*5);U*status=m->status=PTR(U,B);unsigned char *valid=m->valid=PTR(unsigned char,B);
 const I *pc=src->phys_count,*ph=src->phys_headers,*pa=src->phys_operands,*frame=src->frame,*saved=src->saved,*blocks=s->blocks,*counts=s->counts,*physblocks=src->phys_blocks,*refs=sy->references,*fnmap=sy->functions;
 fill_u(rt,r,B,1,0,status);copy(rt,r,valid,src->phys_valid,B);if(sy->valid&&sy->status){const U*ss=sy->status;const unsigned char*sv=sy->valid;RUN(ncc_e2_symbol_valid,B,1,&B,&ss,&sv,&valid,&status);}RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);RUN(ncc_e2_machine_counts,B,1,&B,&counts,&nf);fill(rt,r,B,F,K0,entry);fill(rt,r,B,F,N,first);
 RUN(ncc_e2_machine_entry,K0,B,&K0,&F,&counts,&blocks,&valid,&entry);RUN(ncc_e2_machine_first,N,B,&N,&H,&F,&pc,&ph,&valid,&first);RUN(ncc_e2_machine_first_block,F,B,&N,&H,&K0,&F,&first,&ph,&entry,&firstblock);
 I *mutable_ph=src->phys_headers;
 if(uw&&B==1)RUN(ncc_r16_lower_mask,N,B,&N,&H,&pc,&mutable_ph,&pa,&valid,&status);
 int probes=uw!=NULL;
 for(int emit=0;emit<2;emit++){
  RUN(ncc_e2_lower_pass_scalar,T,B,&N,&H,&F,&T,&M,&pc,&ph,&pa,&nf,&frame,&saved,&refs,&fnmap,&valid,&keys,&length,&perm,&offs,&h,&a,&rowmap,&labels,&status,&entry,&firstblock,&emit,&scratch,&probes);
  if(!emit){sort(rt,r,B,T,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_gather,T,B,&T,&length,&perm,&gather);exclusive(rt,r,B,T,gather,offs,scanout,scanbuf);RUN(ncc_e2_machine_ranges,F+1,B,&N,&T,&F,&sorted,&offs,&ranges,&n);RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);fill(rt,r,B,N+1,-1,rowmap);fill(rt,r,B,N*4,-1,labels);}
 }
 if(uw&&B==1)RUN(ncc_r16_lower_restore,N,B,&N,&H,&M,&pc,&mutable_ph,&pa,&rowmap,&n,&h,&a,&valid,&status);
 RUN(ncc_e2_machine_sentinel,B,1,&B,&N,&pc,&n,&rowmap,&valid);RUN(ncc_e2_machine_blockmap,K,B,&N,&K,&physblocks,&rowmap,&blockmap);RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);
 e15_machine_capture(rt,m,"pre_e7_");
 /* E7 operates on native recipes before layout/relaxation. E2's current
  * integer-frame lowering has the original RBP-relative slot formula and
  * numeric instruction IDs on both targets. Preserve all label indices.
  * E12 skips functions whose recipes were edited to avoid overlapping passes. */
 if(asset&&asset->recovery&&asset->recovery->epilogue&&!r->error){
  const RecoveredOptimizationAssets*z=asset->recovery;
  if(regional&&!changed)changed=PTR(I,F);
  I *oh=NULL,*oa=NULL;
  if(changed){oh=PTR(I,B*M*8);oa=PTR(I,B*M*21);copy(rt,r,oh,h,(size_t)B*M*8*8);copy(rt,r,oa,a,(size_t)B*M*21*8);fill(rt,r,B,F,0,changed);}
  if(!r->error){NativeMIRView nn={B,M,4*N,K,F,h,a,n,labels,blockmap,ranges,valid,status};
   PhysicalMIRView pp={N,ph,pa,pc,frame,saved,src->phys_valid,src->ra_status};PostAllocationResult post={0};
   if(B!=1||N>H||!z->forward||!z->delete_program)r->error=1;
   else {r->error=optimize_post_allocation(rt,&nn,&pp,rowmap,asset->weights,z->epilogue,z->forward,z->delete_program,18,0,1,&post);if(!r->error&&z->post_stats){const int lens[4]={2,4,7,1};int off=0;for(int k=0;k<4;k++){copy(rt,r,z->post_stats+off,post.stats[k],(size_t)lens[k]*8);off+=lens[k];}}if(!r->error)r->error=fold_caller_frames(rt,&nn,&pp);if(post.completed){int e=release_post_allocation_result(rt,&post);if(!r->error)r->error=e;}}
  }
  if(changed)RUN(ncc_bn_changed,M,1,&M,&F,&n,&oh,&oa,&h,&a,&valid,&changed);
 }
 e15_machine_capture(rt,m,"post_e7_");
 unsigned char *wide=PTR(unsigned char,B*M*15),*shorter=PTR(unsigned char,B*M*15),*iswide=PTR(unsigned char,B*M);I *ll=PTR(I,B*M),*sl=PTR(I,B*M),*target=PTR(I,B*M),*sym=PTR(I,B*M),*reloc=PTR(I,B*M),*fix=PTR(I,B*M),*flag=PTR(I,B*M),*offset=PTR(I,B*M);int *cursor=PTR(int,B*M);
 if(uw&&B==1&&regional&&work&&!r->error){if(!changed){changed=PTR(I,F);fill(rt,r,B,F,0,changed);}RUN(ncc_r16_rotate_changed,M,1,&M,&F,&n,&h,&valid,&changed);}
 if(uw&&B==1)RUN(ncc_r16_encode_mask,M,B,&M,&n,&h,&valid);
 RUN(ncc_e2_encode_rows,M,B,&M,&K,&N,&n,&h,&a,&blockmap,&labels,&valid,&wide,&shorter,&ll,&sl,&target,&sym,&reloc,&fix,&iswide,&flag,&status,&cursor);
 if(uw&&B==1){RUN(ncc_r16_encode_restore,M,B,&M,&n,&h,&a,&valid,&wide,&shorter,&ll,&sl,&status,&cursor);RUN(ncc_r16_encoded_report,1,1,&M,&n,&h,&valid,&status);}
 if(uw&&regional&&work&&!r->error){
  I S=s->C,Q=3*S;int C=regional->C;
  if(changed)RUN(ncc_bn_mask_region,Q,1,&Q,&F,&regional->meta,&changed,&work->length);
  I *rf=PTR(I,S),*rl=PTR(I,S),*targeted=PTR(I,M),*winner=PTR(I,M);unsigned char*body=PTR(unsigned char,Q*(64*C+32));
  RUN(ncc_e12_init,S>M?S:M,1,&S,&M,&rf,&rl,&targeted,&winner);
  RUN(ncc_e12_map,M,1,&S,&M,&N,&H,&n,&pc,&h,&ph,&target,&valid,&rf,&rl,&targeted);
  RUN(ncc_ca_win_propose,Q,1,&S,&M,&N,&H,&F,&C,&n,&pc,&h,&ph,&ll,&sl,&target,&sym,&targeted,&valid,&rf,&rl,&s->rows,&src->home,&src->record,&src->owner,&src->bank,&src->width,&frame,&saved,&regional->op,&regional->count,&regional->ids,&regional->leaf,&regional->reason,&regional->meta,&regional->keep,&work->length,&work->code,&work->proposal,&body);
  RUN(ncc_e12_vote,Q,1,&Q,&work->proposal,&winner);
  RUN(ncc_e12_apply,Q,1,&Q,&C,&work->proposal,&winner,&body,&ll,&sl,&wide,&shorter,&work->chosen);
 }
 RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);e15_machine_capture(rt,m,"pre_relax_");
 I *inc=scanout;for(int round=0;round<=rounds;round++){
  RUN(ncc_e2_encode_lengths,M,B,&M,&n,&ll,&sl,&iswide,&valid,&scanout);I *x=scanout,*y=scanbuf;for(I step=1;step<M;step*=2){RUN(ncc_e2_encode_scan,M,B,&M,&step,&n,&h,&x,&y);I *v=x;x=y;y=v;}inc=x;RUN(ncc_e2_encode_offsets,M,B,&M,&n,&ll,&sl,&iswide,&inc,&offset);int final=round==rounds;RUN(ncc_e2_encode_relax,M,B,&M,&n,&h,&ll,&sl,&target,&offset,&valid,&iswide,&status,&final);
 }
 RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);I *size=m->fn_size=PTR(I,B*F),*padded=PTR(I,B*F),*base=m->fn_offsets=PTR(I,B*(F+1)),*prefix=m->rel_prefix=PTR(I,B*(M+1)),*rela=m->relocations=PTR(I,B*M*4);unsigned char*text=m->text=PTR(unsigned char,B*TEXT);
 RUN(ncc_e2_encode_sizes,F,B,&M,&F,&ranges,&inc,&valid,&size,&padded);exclusive(rt,r,B,F,padded,base,scanout,scanbuf);exclusive(rt,r,B,M,flag,prefix,scanout,scanbuf);unsigned char nop=uw?0:0x90;RUN(ncc_e2_fill_bytes,TEXT,B,&TEXT,&nop,&text);
 RUN(ncc_e2_encode_text,M*15,B,&M,&F,&TEXT,&n,&h,&ll,&sl,&iswide,&wide,&shorter,&target,&offset,&base,&sym,&reloc,&fix,&prefix,&valid,&text,&rela,&status);RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);e15_machine_capture(rt,m,"final_");
 if(uw&&!r->error){
  uw->stride=asset&&asset->recovery?64:20;uw->bytes=PTR(unsigned char,B*F*uw->stride);uw->valid=PTR(unsigned char,B);U*bad=PTR(U,B);
  RUN(ncc_ba_mask_nf,1,B,&valid,&nf);
  RUN(ncc_e2_encode_lengths,M,B,&M,&n,&ll,&sl,&iswide,&valid,&flag);
  if(!r->error)r->error=uw->stride==64?e17bs_unwind(rt,B,F,M,probes,frame,saved,nf,h,a,ranges,offset,flag,n,uw->bytes,bad,uw->valid):e17ax_unwind(rt,B,F,M,probes,frame,saved,nf,h,a,ranges,offset,flag,n,uw->bytes,bad,uw->valid);
 }
 if(r->error){int err=r->error;e2_release(rt,r);return err;}return 0;
}
int e2_machine_run(const E2Runtime*rt,const E2SSA*s,const E2Result*src,const E2MachineSymbols*sy,I N,I M,I TEXT,int rounds,E2Machine*m){return machine_run_mode(rt,s,src,sy,N,M,TEXT,rounds,m,NULL,NULL,NULL,NULL,NULL);}
int e17bn_machine_run(const E2Runtime*rt,const E2SSA*s,const E2Result*src,const E2MachineSymbols*sy,I N,I M,I TEXT,int rounds,E2Machine*m,const BackendOptimizationAssets*asset,I*changed){return machine_run_mode(rt,s,src,sy,N,M,TEXT,rounds,m,NULL,asset,changed,NULL,NULL);}
int e2_symbols_release(const E2Runtime*rt,E2Symbols*s){return e2_release(rt,&s->storage);}
int e2_symbols_run(const E2Runtime*rt,const E2SSA*s,const E2Result*src,const E2SymbolInput*in,I N,E2Symbols*sy){
 if(!rt||!s||!src||!in||!sy||N<1||N>src->H||in->G<0||in->NR<0||in->AC<0||in->SC<0||in->Q<0||in->L<8||in->L>4096||in->DC<0||in->D<1||in->DC>in->D||in->D>32000000||!in->data_counts||!in->origins||(!in->has_names&&(!in->ast||!in->source||!in->AC||!in->SC))||(in->G&&!in->globals)||(in->NR&&!in->datarel)||(in->DC&&!in->raw_data)||(in->has_names&&(!in->fn_names||!in->fn_bind))||(in->Q&&(!in->origin_ids||!in->origin_names)))return 1;
 memset(sy,0,sizeof *sy);E2Result*r=&sy->storage;I B=src->B,H=src->H,F=src->F,G=in->G,NR=in->NR,AC=in->AC,SC=in->SC,Q=in->Q,L=in->L,DC=in->DC,D=in->D,S=F+G+N+NR,max=S>G?S:G;if(NR>max)max=NR;if(B*max>8000000||B*S*L>64000000||B*D>64000000)return 1;sy->S=S;sy->N=N;sy->G=G;sy->NR=NR;sy->L=L;sy->D=D;
 I *counts=sy->counts=PTR(I,B*5),*meta=sy->meta=PTR(I,B*S*8),*len=PTR(I,B*S),*hash=PTR(I,B*S),*sorted=PTR(I,B*max),*perm=PTR(I,B*max),*tmp=PTR(I,B*max),*ptmp=PTR(I,B*max),*work=PTR(I,B*max),*scanout=PTR(I,B*max),*scanbuf=PTR(I,B*max),*infos=PTR(I,B*7),*canon=PTR(I,B*S),*head=sy->head=PTR(I,B*S),*locals=sy->locals=PTR(I,B*(S+1)),*globals=sy->globals=PTR(I,B*(S+1)),*str=sy->stringprefix=PTR(I,B*(S+1)),*namesp=sy->nameprefix=PTR(I,B*(S+1)),*map=sy->map=PTR(I,B*S),*fnmap=sy->fnmap=PTR(I,B*F),*refs=sy->refs=PTR(I,B*N),*align=sy->alignment=PTR(I,B);unsigned char *names=sy->names=PTR(unsigned char,B*S*L),*data=sy->data=PTR(unsigned char,B*D),*valid=sy->valid=PTR(unsigned char,B);U*status=sy->status=PTR(U,B);
 const I *scount=s->counts,*pc=src->phys_count,*ph=src->phys_headers,*pa=src->phys_operands,*dc=in->data_counts,*g=in->globals,*origins=in->origins,*dr=in->datarel,*fb=in->fn_bind,*ids=in->origin_ids;const unsigned char *ast=in->ast,*source=in->source,*fn=in->fn_names,*on=in->origin_names,*raw=in->raw_data;I hn=in->has_names;unsigned char zero=0;
 fill_u(rt,r,B,1,0,status);copy(rt,r,valid,src->phys_valid,B);RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);RUN(ncc_e2_symbol_counts,B,1,&B,&scount,&dc,&pc,&counts);RUN(ncc_e2_ast_info,B,1,&B,&AC,&ast,&infos,&status);RUN(ncc_e2_fill_bytes,D,B,&D,&zero,&data);
 RUN(ncc_e2_symbol_candidates,S,B,&N,&H,&F,&G,&NR,&S,&L,&AC,&SC,&Q,&hn,&DC,&counts,&g,&origins,&dr,&ast,&source,&infos,&fn,&fb,&ids,&on,&ph,&pa,&valid,&names,&meta,&len,&hash,&status);RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);
 if(NR){RUN(ncc_e2_symbol_reloc_keys,NR,B,&NR,&counts,&dr,&work);sort(rt,r,B,NR,work,sorted,perm,tmp,ptmp);RUN(ncc_e2_symbol_reloc_check,NR,B,&NR,&counts,&sorted,&valid,&status);}
 if(G){RUN(ncc_e2_symbol_alignment,G,B,&G,&counts,&g,&work);scan(rt,r,B,G,1,work,scanout,scanbuf);RUN(ncc_e2_symbol_last,B,1,&B,&G,&scanout,&align);}else fill(rt,r,B,1,1,align);
 sort(rt,r,B,S,hash,sorted,perm,tmp,ptmp);RUN(ncc_e2_symbol_canonical,S,B,&S,&L,&sorted,&perm,&hash,&names,&meta,&len,&valid,&canon,&head,&status);RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);
 for(I mode=0;mode<4;mode++){I*out=mode==0?locals:mode==1?globals:mode==2?str:namesp;RUN(ncc_e2_symbol_weights,S,B,&S,&head,&meta,&len,&mode,&work);exclusive(rt,r,B,S,work,out,scanout,scanbuf);}
 RUN(ncc_e2_symbol_maps,(S>D?S:D),B,&N,&F,&G,&NR,&S,&L,&AC,&SC,&DC,&D,&counts,&canon,&head,&meta,&locals,&globals,&str,&map,&fnmap,&refs,&raw,&data,&ast,&source,&infos,&valid,&status);RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);
 if(r->error){int e=r->error;e2_release(rt,r);return e;}return 0;
}
int e2_object_release(const E2Runtime*rt,E2Object*o){return e2_release(rt,&o->storage);}
int e2_object_run(const E2Runtime*rt,const E2Machine*m,const E2Symbols*sy,const E2SymbolInput*in,I OBJ,E2Object*o){
 if(!rt||!m||!sy||!in||!o||OBJ<1||OBJ>64000000||m->N!=sy->N||m->B*OBJ>64000000)return 1;memset(o,0,sizeof *o);E2Result*r=&o->storage;I B=m->B,F=m->F,M=m->M,N=m->N,TEXT=m->TEXT,S=sy->S,G=sy->G,NR=sy->NR,L=sy->L,D=sy->D;o->B=B;o->capacity=OBJ;
 I*sections=o->sections=PTR(I,B*20),*size=o->count=PTR(I,B);U*status=o->status=PTR(U,B);unsigned char *valid=o->valid=PTR(unsigned char,B),*bytes=o->bytes=PTR(unsigned char,B*OBJ);unsigned char zero=0;
 const I *base=m->fn_offsets,*fnsize=m->fn_size,*rp=m->rel_prefix,*rela=m->relocations,*counts=sy->counts,*sp=sy->stringprefix,*np=sy->nameprefix,*locals=sy->locals,*globals=sy->globals,*align=sy->alignment,*meta=sy->meta,*head=sy->head,*map=sy->map,*dr=in->datarel;const unsigned char *text=m->text,*data=sy->data,*names=sy->names;const U*ms=m->status,*ss=sy->status;const unsigned char *mv=m->valid,*sv=sy->valid;
 fill_u(rt,r,B,1,0,status);fill(rt,r,B,20,0,sections);RUN(ncc_e2_object_control,B,1,&B,&ms,&ss,&mv,&sv,&status);RUN(ncc_e2_fill_bytes,OBJ,B,&OBJ,&zero,&bytes);RUN(ncc_e2_object_layout,B,1,&B,&F,&S,&M,&D,&TEXT,&OBJ,&base,&counts,&sp,&np,&locals,&globals,&rp,&align,&mv,&status,&sections,&size,&valid,&status);
 RUN(ncc_e2_object_headers,9,B,&OBJ,&sections,&locals,&align,&S,&valid,&bytes);I bulk=TEXT>D?TEXT:D;if(bulk<77)bulk=77;RUN(ncc_e2_object_bulk,bulk,B,&OBJ,&TEXT,&D,&sections,&text,&data,&valid,&bytes);I records=S>M?S:M;if(records<NR)records=NR;RUN(ncc_e2_object_records,records,B,&OBJ,&S,&L,&F,&M,&N,&G,&NR,&sections,&meta,&names,&np,&head,&map,&base,&fnsize,&rp,&rela,&counts,&dr,&valid,&bytes);
 if(r->error){int e=r->error;e2_release(rt,r);return e;}return 0;
}

/* Data-only translation units still need the normal device symbol and COFF
 * contracts, but have no SSA, registers, or machine functions. Keep the
 * empty graph explicit and let the existing GPU symbol/COFF stages emit the
 * object; no synthetic function is introduced. */
int e17aw_lower_data_only(const E2Runtime*rt,const E2SymbolInput*in,I n,I m,I obj,E2Compilation*out){
 fprintf(stderr,"data-only helper entered\n");
 if(!rt||!in||!out||in->L<2||in->L>4096||in->D<1||n<1||m<0||obj<184){fprintf(stderr,"data-only arguments rejected L=%lld D=%lld n=%lld m=%lld obj=%lld\n",in?(long long)in->L:-1,in?(long long)in->D:-1,(long long)n,(long long)m,(long long)obj);return 1;}
  memset(out,0,sizeof *out);E2Result empty={0};E2Result*r=&empty;E2SSA s={0};I iz[8]={0};U uz=0;B one=1;int stage=0;
 empty.B=1;empty.H=1;empty.F=0;empty.K=1;empty.O=1;empty.phys_count=(I*)reserve(rt,&empty,1,8);empty.phys_headers=(I*)reserve(rt,&empty,16,8);empty.phys_operands=(I*)reserve(rt,&empty,14,8);empty.phys_valid=(B*)reserve(rt,&empty,1,1);empty.mir_status=(U*)reserve(rt,&empty,1,4);empty.ra_status=(U*)reserve(rt,&empty,1,4);
  if(!empty.phys_count||!empty.phys_headers||!empty.phys_operands||!empty.phys_valid||!empty.mir_status||!empty.ra_status){stage=1;goto fail_empty;}
  fill(rt,&empty,1,1,0,empty.phys_count);RUN(ncc_e2_fill,16,1,&(I){16},&(I){0},&empty.phys_headers);RUN(ncc_e2_fill,14,1,&(I){14},&(I){0},&empty.phys_operands);RUN(ncc_e2_fill_bytes,1,1,&(I){1},&(B){1},&empty.phys_valid);fill_u(rt,&empty,1,1,0,empty.mir_status);fill_u(rt,&empty,1,1,0,empty.ra_status);if(empty.error){stage=2;goto fail_empty;}
  s.B=1;s.C=1;s.K=1;s.F=0;s.E=s.G=s.P=0;s.O=1;s.counts=(const I*)reserve(rt,&empty,8,8);s.producer=(const U*)reserve(rt,&empty,1,4);if(!s.counts||!s.producer){stage=3;goto fail_empty;}fill(rt,&empty,1,8,0,(I*)s.counts);fill_u(rt,&empty,1,1,0,(U*)s.producer);if(empty.error){stage=4;goto fail_empty;}
 if(e2_symbols_run(rt,&s,&empty,in,1,&out->symbols)){fprintf(stderr,"data-only symbols failed\n");goto fail_empty;}int rc=e2_release(rt,&empty);if(rc){fprintf(stderr,"data-only empty release failed %d\n",rc);return rc;}
  r=&out->allocated;E2Machine*ma=&out->machine;r->B=1;r->F=0;r->H=1;r->mir_status=(U*)reserve(rt,r,1,4);r->ra_status=(U*)reserve(rt,r,1,4);U*producer=(U*)reserve(rt,r,1,4);if(!r->mir_status||!r->ra_status||!producer){stage=10;goto fail;}
  ma->storage.B=1;ma->B=1;ma->N=1;ma->F=0;ma->M=0;ma->TEXT=0;ma->fn_offsets=(I*)reserve(rt,&ma->storage,1,8);ma->fn_size=(I*)reserve(rt,&ma->storage,1,8);ma->rel_prefix=(I*)reserve(rt,&ma->storage,1,8);ma->status=(U*)reserve(rt,&ma->storage,1,4);ma->valid=(B*)reserve(rt,&ma->storage,1,1);if(!ma->fn_offsets||!ma->fn_size||!ma->rel_prefix||!ma->status||!ma->valid){stage=11;goto fail;}
  fill_u(rt,r,1,1,0,r->mir_status);fill_u(rt,r,1,1,0,r->ra_status);fill_u(rt,r,1,1,0,producer);fill(rt,&ma->storage,1,1,0,ma->fn_offsets);fill(rt,&ma->storage,1,1,0,ma->fn_size);fill(rt,&ma->storage,1,1,0,ma->rel_prefix);fill_u(rt,&ma->storage,1,1,0,ma->status);RUN(ncc_e2_fill_bytes,1,1,&(I){1},&(B){1},&ma->valid);if(r->error||ma->storage.error){stage=12;goto fail;}
 I F=0,S=out->symbols.S,L=in->L,M=0,R=in->NR,N=1,G=in->G,D=in->D;I*ts=(I*)reserve(rt,r,1,8),*ds=(I*)reserve(rt,r,1,8),*nf=(I*)reserve(rt,r,1,8),*nt=(I*)reserve(rt,r,1,8),*nd=(I*)reserve(rt,r,1,8),*len=(I*)reserve(rt,r,(size_t)S,8),*dr=(I*)reserve(rt,r,(size_t)(R?R:1)*2,8);U*st=(U*)reserve(rt,r,1,4);B*v=(B*)reserve(rt,r,1,1);B*uv=(B*)reserve(rt,r,1,1);B*uw=(B*)reserve(rt,r,1,1);if(!ts||!ds||!nf||!nt||!nd||!len||!dr||!st||!v||!uv||!uw)goto fail;
 fill(rt,r,1,1,0,ts);fill(rt,r,1,1,0,nf);fill(rt,r,1,1,0,nt);fill(rt,r,1,1,0,nd);fill_u(rt,r,1,1,0,st);RUN(ncc_e2_fill_bytes,1,1,&(I){1},&(B){1},&uv);RUN(ncc_e2_fill_bytes,1,1,&(I){1},&(B){0},&uw);if(r->error)goto fail;
  void*view[]={&F,&S,&L,&N,&G,&R,&M,&D,&out->symbols.counts,&ma->fn_offsets,&out->symbols.stringprefix,&ma->rel_prefix,&out->symbols.head,&out->symbols.names,&out->symbols.map,&in->datarel,&producer,&r->mir_status,&r->ra_status,&ma->status,&out->symbols.status,&ma->valid,&out->symbols.valid,&uv,&ts,&ds,&nf,&nt,&nd,&len,&dr,&st,&v};launch(rt,r,"ncc_ba_coff_view",S>R?S:R,1,view);if(r->error){stage=13;fprintf(stderr,"data-only COFF view launch failed %d\n",r->error);goto fail;}
  E17AXInput x={1,F,S,L,M,R,0,D,ts,ds,out->symbols.alignment,nf,ma->fn_offsets,ma->fn_size,len,out->symbols.meta,out->symbols.head,out->symbols.map,NULL,dr,nt,nd,NULL,out->symbols.data,uw,out->symbols.names,v,st,20};fprintf(stderr,"data-only writer inputs F=%lld S=%lld L=%lld M=%lld R=%lld D=%lld\n",(long long)F,(long long)S,(long long)L,(long long)M,(long long)R,(long long)D);int wrc=e17ax_coff_run(rt,&x,obj,&out->object);fprintf(stderr,"data-only COFF writer return=%d\n",wrc);if(wrc){stage=14;fprintf(stderr,"data-only COFF writer failed\n");goto fail;}if(getenv("NCC_DATA_ONLY_DIAG")&&rt->read_bytes&&!rt->sync(rt->user)){unsigned os=0;B ov=0;I oc=0,q[6]={0};rt->read_bytes(rt->user,&os,out->object.status,4);rt->read_bytes(rt->user,&ov,out->object.valid,1);rt->read_bytes(rt->user,&oc,out->object.count,8);rt->read_bytes(rt->user,q,ts,8);rt->read_bytes(rt->user,q+1,ds,8);rt->read_bytes(rt->user,q+2,out->symbols.alignment,8);rt->read_bytes(rt->user,q+3,nf,8);rt->read_bytes(rt->user,q+4,nt,8);rt->read_bytes(rt->user,q+5,nd,8);fprintf(stderr,"data-only COFF diag status=0x%x valid=%u count=%lld ts=%lld ds=%lld align=%lld nf=%lld nt=%lld nd=%lld\n",os,ov,(long long)oc,(long long)q[0],(long long)q[1],(long long)q[2],(long long)q[3],(long long)q[4],(long long)q[5]);I*hh=(I*)malloc((size_t)S*8),*hm=(I*)malloc((size_t)S*8),*hp=(I*)malloc((size_t)S*8),*hl=(I*)malloc((size_t)S*8);if(hh&&hm&&hp&&hl&&!rt->read_bytes(rt->user,hh,out->symbols.head,(size_t)S*8)&&!rt->read_bytes(rt->user,hm,out->symbols.map,(size_t)S*8)&&!rt->read_bytes(rt->user,hp,out->symbols.meta,(size_t)S*8)&&!rt->read_bytes(rt->user,hl,len,(size_t)S*8)){I nsy=3;for(I j=0;j<S;j++)if(hh[j])nsy++;fprintf(stderr,"data-only COFF diag counted symbols=%lld\n",(long long)nsy);for(I j=0;j<S;j++)if(hh[j]){I id=hm[j],sec=hp[8*j+3],off=hp[8*j+4],sz=hp[8*j+5],bind=hp[8*j+1];fprintf(stderr,"data-only COFF diag symbol j=%lld id=%lld sec=%lld off=%lld size=%lld bind=%lld len=%lld\n",(long long)j,(long long)id,(long long)sec,(long long)off,(long long)sz,(long long)bind,(long long)hl[j]);if(id<3||id>=nsy||hl[j]<=0||hl[j]>=L||sec<0||sec>2||(bind!=0&&bind!=1)||(sec==0&&bind!=1)||(sec==2&&(sz<=0||off<0||off+sz>q[1])))fprintf(stderr,"data-only COFF diag bad symbol j=%lld\n",(long long)j);}}free(hh);free(hm);free(hp);free(hl);}out->completed=5;return 0;
  fail: fprintf(stderr,"data-only generic backend failure stage=%d allocations=%zu error=%d\n",stage,out->allocated.allocated,out->allocated.error);e2_release(rt,&out->allocated);e2_release(rt,&out->machine.storage);e2_symbols_release(rt,&out->symbols);return 1;
  fail_empty: fprintf(stderr,"data-only empty setup failure stage=%d allocations=%zu error=%d\n",stage,empty.allocated,empty.error);e2_release(rt,&empty);return 1;
}
int e2_plan_release(const E2Runtime*rt,E2FinalSSA*s){return e2_release(rt,&s->storage);}
/* Reuse the already translated E37 graph_closure.py contract. This owner
 * is sized by physical graph capacities, never by a downloaded device count. */
typedef struct {I *input,*src,*dst,*gate;DependencyClosure closure;} E15Chain;
static E15Chain e15_chain_alloc(const E2Runtime*rt,E2Result*r,I N,I Q){
 E15Chain w={0};w.input=PTR(I,N);w.src=PTR(I,Q);w.dst=PTR(I,Q);w.gate=PTR(I,Q);
 w.closure.degree=PTR(I,N);w.closure.sole=PTR(I,N);for(int j=0;j<2;j++){w.closure.parent[j]=PTR(I,N);w.closure.seed[j]=PTR(I,N);}w.closure.status=PTR(U,1);return w;
}
static void e15_chain(const E2Runtime*rt,E2Result*r,E15Chain*w,I kind,I N,I Q,I G,I P,I D,I DN,
 const I*counts,const I*edges,const I*pp,const I*phi,const I*dp,const I*ds,const I*dd,const unsigned char*active,U*flags,U*err,int rounds){
 if(r->error)return;
 RUN(ncc_e15_chain_seed,N,1,&N,&flags,&err,&w->input);
 RUN(ncc_e15_chain_edges,Q,1,&kind,&N,&Q,&G,&P,&D,&DN,&counts,&edges,&pp,&phi,&dp,&ds,&dd,&active,&err,&w->src,&w->dst,&w->gate);
 const I*out=NULL;if(!r->error)r->error=build_dependency_closure(rt,N,Q,w->input,w->src,w->dst,w->gate,rounds,&w->closure,&out);
 U bit=kind==0?4:kind==1?32:256;
 RUN(ncc_e15_chain_publish,N,1,&N,&bit,&out,&w->closure.status,&flags,&err);
}
static int e15_plan_internal(const E2Runtime*rt,const E2Plan*p,int rr,int ur,int lr,E2FinalSSA*s,int packed_deps){
 if(!rt||!p||!s||!p->counts||!p->blocks||!p->vp||!p->vt||!p->ev||!p->args||!p->targets||!p->mem||!p->order||!p->origins||rr<1||ur<1||lr<1||rr>4096||ur>4096||lr>1000000)return 1;
 I B=p->B,K=p->K,F=p->F,V=p->V,E=p->E,G=p->G,A=p->A,LC=p->LC,P=p->P,D=p->D,O=p->O;if(B<1||B>65535||K<1||K>4096||F<1||F>1000000||V<1||V>1000000||E<1||E>1000000||G<0||G>1000000||A<1||A>1000000||LC<1||LC>1000000||P<0||P>1000000||D<0||D>33000000||O<1||(G&&!p->edges))return 1;
 if(rt->chain_ssa&&B!=1)return 1;
 I C=LC+E,DN=packed_deps?E:33*E,L=DN;if(K>L)L=K;if(G>L)L=G;if(F>L)L=F;if(B*L>33000000||B*C>1000000)return 1;memset(s,0,sizeof *s);E2Result*r=&s->storage;
 const I *c=p->counts,*blocks=p->blocks,*vp=p->vp,*vt=p->vt,*ev=p->ev,*args=p->args,*targets=p->targets,*mem=p->mem,*edges=p->edges,*order=p->order,*origins=p->origins;
 I *widths=PTR(I,B*K),*seen=PTR(I,B*E),*lp=s->lp=PTR(I,B*(K+1)),*ep=PTR(I,B*(G+1)),*pp=PTR(I,B*(G+1)),*dp=PTR(I,B*(DN+1));U*err=PTR(U,B);U*reach=PTR(U,B*K),*altreach=PTR(U,B*K),*accepted=PTR(U,B*A);
 I *tmp=PTR(I,B*L),*ptmp=PTR(I,B*L),*scanout=PTR(I,B*L),*scanbuf=PTR(I,B*L);I max=K;if(F>max)max=F;if(E>max)max=E;if(G>max)max=G;
 fill_u(rt,r,B,1,0,err);fill(rt,r,B,E,0,seen);fill(rt,r,B,K,0,widths);fill_u(rt,r,B,K,0,reach);fill_u(rt,r,B,A,0,accepted);
 RUN(ncc_e2_ssa_validate,max,B,&K,&F,&V,&E,&G,&A,&c,&blocks,&vp,&vt,&ev,&args,&targets,&mem,&edges,&order,&seen,&widths,&err);exclusive(rt,r,B,K,widths,lp,scanout,scanbuf);RUN(ncc_e2_ssa_init,K>A?K:A,B,&K,&A,&LC,&E,&c,&blocks,&lp,&reach,&accepted,&err);
 E15Chain chain={0};if(rt->chain_ssa){I Q=D+P;if(G>Q)Q=G;chain=e15_chain_alloc(rt,r,C>K?C:K,Q);}
 U *old=reach,*next=altreach;
 if(rt->chain_ssa)e15_chain(rt,r,&chain,0,K,G,G,P,D,DN,c,edges,NULL,NULL,NULL,NULL,NULL,NULL,reach,err,rr<K?rr:(int)K);
 else {for(int i=0;i<rr&&i<K;i++){copy(rt,r,next,old,(size_t)B*K*4);RUN(ncc_e2_ssa_reach,G,B,&K,&G,&c,&edges,&old,&next,&err);U*t=old;old=next;next=t;}if(old!=reach)copy(rt,r,reach,old,(size_t)B*K*4);}
 I *good=PTR(I,B*G),*pred=PTR(I,B*K),*lastpred=PTR(I,B*K),*packed=PTR(I,B*G*2),*pw=PTR(I,B*G);fill(rt,r,B,G,0,good);fill(rt,r,B,G,0,pw);fill(rt,r,B,K,0,pred);fill(rt,r,B,K,-1,lastpred);RUN(ncc_e2_ssa_edges,K>G?K:G,B,&K,&G,&A,&c,&blocks,&edges,&reach,&good,&pred,&lastpred,&accepted,&err);exclusive(rt,r,B,G,good,ep,scanout,scanbuf);RUN(ncc_e2_ssa_edgepack,G,B,&K,&G,&edges,&good,&ep,&lp,&pred,&packed,&pw,&err);exclusive(rt,r,B,G,pw,pp,scanout,scanbuf);
 I *keys=PTR(I,B*E),*sorted=PTR(I,B*(E>F?E:F)),*perm=PTR(I,B*(E>F?E:F)),*wr=PTR(I,B*E),*prefix=PTR(I,B*E),*last=PTR(I,B*LC),*previous=PTR(I,B*E);fill(rt,r,B,E,LC,keys);fill(rt,r,B,LC,-1,last);RUN(ncc_e2_ssa_keys,E,B,&K,&E,&LC,&c,&lp,&ev,&keys,&last,&err);sort(rt,r,B,E,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_ssa_writer_rank,E,B,&E,&c,&ev,&perm,&wr,&err);scan(rt,r,B,E,1,wr,prefix,scanbuf);RUN(ncc_e2_ssa_last,LC>E?LC:E,B,&E,&K,&LC,&lp,&keys,&perm,&prefix,&last,&previous,&err);
 I *rows=PTR(I,B*C*7),*rep=s->rep=PTR(I,B*C),*altrep=PTR(I,B*C);RUN(ncc_e2_ssa_rows,C,B,&K,&F,&V,&E,&G,&LC,&c,&blocks,&vp,&vt,&ev,&args,&lp,&pred,&lastpred,&edges,&last,&previous,&rows,&rep,&err);I *a=rep,*b=altrep;for(I step=1;step<=C;step*=2){RUN(ncc_e2_ssa_jump,C,B,&C,&a,&b,&err);I*t=a;a=b;b=t;}if(a!=rep)copy(rt,r,rep,a,(size_t)B*C*8);RUN(ncc_e2_ssa_alias_check,C,B,&C,&rep,&err);
 I *phi=PTR(I,B*P*3),*oa=PTR(I,B*C*32),*ot=PTR(I,B*C*2),*om=PTR(I,B*C),*oo=PTR(I,B*E),*call=PTR(I,B*C);unsigned char *active=s->active=PTR(unsigned char,B*C),*outlive=PTR(unsigned char,B*C),*outreach=s->reach=PTR(unsigned char,B*K),*outaccepted=s->accepted=PTR(unsigned char,B*A);
 RUN(ncc_e2_ssa_phi,P?P:1,B,&K,&E,&G,&LC,&P,&edges,&lp,&pp,&last,&rep,&phi,&err);RUN(ncc_e2_ssa_operands,C,B,&K,&E,&LC,&c,&lp,&args,&targets,&mem,&order,&rep,&oa,&ot,&om,&oo,&err);
 U *flags=PTR(U,B*C),*alt=PTR(U,B*C);fill_u(rt,r,B,C,0,flags);RUN(ncc_e2_ssa_undef_seed,C,B,&C,&K,&E,&c,&lp,&rows,&rep,&flags,&err);int reverse=0;old=flags;next=alt;if(rt->chain_ssa)e15_chain(rt,r,&chain,1,C,P,G,P,D,DN,c,edges,pp,phi,NULL,NULL,NULL,NULL,flags,err,ur<=LC?ur:(int)(LC+1));else for(int i=0;i<ur&&i<=LC&&P;i++){copy(rt,r,next,old,(size_t)B*C*4);RUN(ncc_e2_ssa_phi_closure,P,B,&C,&P,&G,&pp,&phi,&old,&next,&active,&reverse,&err);U*t=old;old=next;next=t;}RUN(ncc_e2_ssa_undef_check,P>E?P:E,B,&C,&P,&G,&K,&E,&A,&c,&lp,&pp,&phi,&ev,&blocks,&reach,&rep,&old,&accepted,&err);
 I *origin_keys=PTR(I,B*F);RUN(ncc_e2_ssa_origin_keys,F,B,&F,&c,&origins,&origin_keys);sort(rt,r,B,F,origin_keys,sorted,perm,tmp,ptmp);fill_u(rt,r,B,C,0,flags);RUN(ncc_e2_ssa_active,C,B,&C,&K,&E,&F,&A,&c,&lp,&rows,&rep,&blocks,&reach,&accepted,&sorted,&perm,&call,&active,&flags,&err);
 I *depflags=PTR(I,B*DN),*ds=PTR(I,B*D),*dd=PTR(I,B*D);
 if(packed_deps){I *masks=PTR(I,B*E);RUN(ncc_e17as_ssa_masks,E,B,&C,&K,&E,&c,&lp,&oa,&om,&active,&masks,&depflags,&err);exclusive(rt,r,B,E,depflags,dp,scanout,scanbuf);RUN(ncc_e17as_ssa_pack,D?D:1,B,&C,&K,&E,&D,&lp,&oa,&om,&masks,&dp,&ds,&dd,&err);}
 else{fill(rt,r,B,DN,0,depflags);RUN(ncc_e2_ssa_depflags,DN,B,&C,&K,&E,&c,&lp,&oa,&om,&active,&depflags,&err);exclusive(rt,r,B,DN,depflags,dp,scanout,scanbuf);RUN(ncc_e2_ssa_deppack,DN,B,&C,&K,&E,&D,&lp,&oa,&om,&depflags,&dp,&ds,&dd,&err);}
 reverse=1;old=flags;next=alt;
 if(rt->chain_ssa)e15_chain(rt,r,&chain,2,C,D+P,G,P,D,DN,c,edges,pp,phi,dp,ds,dd,active,flags,err,lr<C?lr:(int)C);
 else for(int i=0;i<lr&&i<C;i++){copy(rt,r,next,old,(size_t)B*C*4);if(packed_deps){RUN(ncc_e17as_ssa_closure,D,B,&C,&E,&D,&dp,&ds,&dd,&old,&next,&err);}else{RUN(ncc_e2_ssa_depclosure,D,B,&C,&E,&D,&dp,&ds,&dd,&old,&next,&err);}RUN(ncc_e2_ssa_phi_closure,P,B,&C,&P,&G,&pp,&phi,&old,&next,&active,&reverse,&err);U*t=old;old=next;next=t;}
 I *counts=PTR(I,B*8);fill(rt,r,B,8,0,counts);max=C;if(P>max)max=P;if(D>max)max=D;if(K>max)max=K;if(A>max)max=A;if(packed_deps){RUN(ncc_e17as_ssa_finish,max,B,&C,&K,&E,&G,&P,&A,&D,&c,&lp,&pp,&ep,&dp,&phi,&rows,&oa,&om,&ds,&dd,&reach,&accepted,&old,&outlive,&outreach,&outaccepted,&counts,&err);}else{RUN(ncc_e2_ssa_finish,max,B,&C,&K,&E,&G,&P,&A,&D,&c,&lp,&pp,&ep,&dp,&phi,&rows,&oa,&om,&ds,&dd,&reach,&accepted,&old,&outlive,&outreach,&outaccepted,&counts,&err);}
 E2SSA *z=&s->ssa;z->B=B;z->C=C;z->E=E;z->K=K;z->F=F;z->G=G;z->P=P;z->O=O;z->counts=counts;z->rows=rows;z->args=oa;z->targets=ot;z->mem=om;z->call=call;z->order=oo;z->edges=packed;z->blocks=blocks;z->phi=phi;z->live=outlive;z->producer=err;
 if(r->error){int e=r->error;e2_plan_release(rt,s);return e;}return 0;
}
int e2_plan_run(const E2Runtime*rt,const E2Plan*p,int rr,int ur,int lr,E2FinalSSA*s){return e15_plan_internal(rt,p,rr,ur,lr,s,0);}
int e15_plan_run_packed(const E2Runtime*rt,const E2Plan*p,int rr,int ur,int lr,E2FinalSSA*s){return e15_plan_internal(rt,p,rr,ur,lr,s,1);}

int e2_compile_release(const E2Runtime*rt,E2Compilation*c){int rc=0,x;if(c->completed>=5){x=e2_object_release(rt,&c->object);if(!rc)rc=x;}if(c->completed>=4){x=e2_machine_release(rt,&c->machine);if(!rc)rc=x;}if(c->completed>=3){x=e2_symbols_release(rt,&c->symbols);if(!rc)rc=x;}if(c->completed>=2){x=e2_release(rt,&c->allocated);if(!rc)rc=x;}if(c->completed>=1){x=e2_plan_release(rt,&c->final);if(!rc)rc=x;}c->completed=0;return rc;}
int e2_compile_plan(const E2Runtime*rt,const E2Plan*p,const E2SymbolInput*in,I n,I m,I text,I obj,E2Compilation*c){if(!c)return 1;memset(c,0,sizeof *c);int rc=e2_plan_run(rt,p,256,128,128,&c->final);if(rc)return rc;c->completed=1;const E2SSA*s=&c->final.ssa;rc=e2_run(rt,s,8,&c->allocated);if(rc)goto fail;c->completed=2;rc=e2_symbols_run(rt,s,&c->allocated,in,n,&c->symbols);if(rc)goto fail;c->completed=3;E2MachineSymbols sy={c->symbols.refs,c->symbols.fnmap,c->symbols.valid,c->symbols.status};rc=e2_machine_run(rt,s,&c->allocated,&sy,n,m,text,16,&c->machine);if(rc)goto fail;c->completed=4;rc=e2_object_run(rt,&c->machine,&c->symbols,in,obj,&c->object);if(rc)goto fail;c->completed=5;return 0;fail:e2_compile_release(rt,c);return rc;}

/* Same native schedule, with the two literal learned passes at their original boundaries. */
int compile_plan_with_backend_rewrites(const E2Runtime*rt,const E2Plan*p,const E2SymbolInput*in,I n,I m,I text,I obj,const BackendOptimizationAssets*a,E2Compilation*c){
 if(!c||!a||!a->ssa_program||!a->mir_program||!a->mir_drop||(!a->lookup&&!a->weights))return 1;memset(c,0,sizeof*c);int rc=e2_plan_run(rt,p,256,128,128,&c->final);if(rc)return rc;c->completed=1;
 SSARewriteResult rewritten;rc=rewrite_ssa_branch_conditions(rt,&c->final.ssa,a->weights,a->ssa_program,a->lookup,&rewritten);if(rc)goto fail;E2SSA*s=&c->final.ssa;rc=rt->copy(rt->user,(void*)s->args,rewritten.ssa.args,(size_t)s->B*s->C*32*8);if(!rc)rc=rt->copy(rt->user,(void*)s->live,rewritten.ssa.live,(size_t)s->B*s->C);{int x=release_ssa_rewrite(rt,&rewritten);if(!rc)rc=x;}if(rc)goto fail;
 rc=e6_run_internal(rt,s,8,&c->allocated,a,0,NULL,NULL,NULL,NULL);if(rc)goto fail;c->completed=2;rc=e2_symbols_run(rt,s,&c->allocated,in,n,&c->symbols);if(rc)goto fail;c->completed=3;E2MachineSymbols sy={c->symbols.refs,c->symbols.fnmap,c->symbols.valid,c->symbols.status};rc=e2_machine_run(rt,s,&c->allocated,&sy,n,m,text,16,&c->machine);if(rc)goto fail;c->completed=4;rc=e2_object_run(rt,&c->machine,&c->symbols,in,obj,&c->object);if(rc)goto fail;c->completed=5;return 0;fail:e2_compile_release(rt,c);return rc;
}

#include "compiler/middleend/inlining_tiles/runtime.h"
#include "runtime.h"
int e12_compile_plan(const E2Runtime*rt,const E2Runtime*region,const E2Runtime*r19,const E2Plan*p,const E2SymbolInput*in,I n,I m,I text,I obj,const BackendOptimizationAssets*a,RegionalCandidates*cand,InlineTileWorkspace*inline_work,int tile,I tiles,E2Compilation*c){
 if(!c||!p||p->B!=1||!region||!r19||!cand||!inline_work||!a||!a->ssa_program||!a->mir_program||!a->mir_drop||(!a->lookup&&!a->weights))return 1;memset(c,0,sizeof*c);int rc=e2_plan_run(rt,p,256,128,128,&c->final);if(rc)return rc;c->completed=1;
 SSARewriteResult rewritten;rc=rewrite_ssa_branch_conditions(rt,&c->final.ssa,a->weights,a->ssa_program,a->lookup,&rewritten);if(rc)goto fail;E2SSA*s=&c->final.ssa;rc=rt->copy(rt->user,(void*)s->args,rewritten.ssa.args,(size_t)s->B*s->C*32*8);if(!rc)rc=rt->copy(rt->user,(void*)s->live,rewritten.ssa.live,(size_t)s->B*s->C);{int x=release_ssa_rewrite(rt,&rewritten);if(!rc)rc=x;}if(rc)goto fail;
 rc=e6_run_internal(rt,s,8,&c->allocated,a,0,NULL,NULL,NULL,NULL);if(rc)goto fail;c->completed=2;rc=e2_symbols_run(rt,s,&c->allocated,in,n,&c->symbols);if(rc)goto fail;c->completed=3;E2MachineSymbols sy={c->symbols.refs,c->symbols.fnmap,c->symbols.valid,c->symbols.status};rc=discover_regional_candidates(region,s,cand);if(rc)goto fail;rc=e12_prepare_tiles(rt,region,r19,3*s->C,cand,tile,tiles,inline_work);if(rc)goto fail;rc=e12_machine_run(rt,s,&c->allocated,&sy,n,m,text,16,cand,inline_work,&c->machine);if(rc)goto fail;c->completed=4;rc=e2_object_run(rt,&c->machine,&c->symbols,in,obj,&c->object);if(rc)goto fail;c->completed=5;return 0;fail:e2_compile_release(rt,c);return rc;
}

static int e15_lower_ready(const E2Runtime*rt,const E2Runtime*region,const E2Runtime*r19,const E2SymbolInput*in,I n,I m,I text,I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,RegionalCandidates*cand,InlineTileWorkspace*inline_work,int tile,I tiles,E2Compilation*c,const LiveSchedulingAssets*schedule){
 int rc=0;
 if(a->recovery&&a->recovery->r13){rc=report_function_decisions(rt,&c->final,a->recovery->r13,a->recovery->r13_used);if(rc)goto fail;}
 if((rc=diagnostic_stage(rt,"CFG optimization")))goto fail;
 if(cfg){rc=rewrite_control_flow(rt,&c->final,cfg,history);if(rc)goto fail;}
 if(a->recovery){rc=e17bo_g2a(rt,&c->final);if(rc)goto fail;}
 if((rc=diagnostic_stage(rt,"SSA rewrite")))goto fail;
 SSARewriteResult rewritten;rc=rewrite_ssa_branch_conditions(rt,&c->final.ssa,a->weights,a->ssa_program,a->lookup,&rewritten);if(rc)goto fail;E2SSA*s=&c->final.ssa;rc=rt->copy(rt->user,(void*)s->args,rewritten.ssa.args,(size_t)s->B*s->C*32*8);if(!rc)rc=rt->copy(rt->user,(void*)s->live,rewritten.ssa.live,(size_t)s->B*s->C);{int x=release_ssa_rewrite(rt,&rewritten);if(!rc)rc=x;}if(rc)goto fail;
 if(a->recovery&&a->recovery->k5&&a->recovery->k5_live_stats){rc=rewrite_live_graphs(rt,&c->final,a->recovery->k5,a->recovery->k5_live_stats);if(rc)goto fail;}
 /* NCC_XR4_BEGIN: root-preserving learned SSA transaction. */
 rc=xr4_run(rt,&c->final);if(rc)goto fail;
 /* NCC_XR4_END */
 /* NCC_XR5_BEGIN: proof-linked learned CFG transaction before ISEL. */
 rc=xr5_run(rt,&c->final);if(rc)goto fail;
 /* NCC_XR5_END */

 /* Generate the original R19 candidates before allocation if R11 may
  * remove MIR values. Both passes remain enabled; only SSA identities consumed by generated R19 regions are
  * protected from R11 deletion. */
 LiveSchedulingAssets guarded={0};int prepared=0;
 if(schedule&&schedule->defuse_stats&&schedule->defuse_apply){
  rc=discover_regional_candidates(region,s,cand);if(rc)goto fail;
  rc=e12_prepare_tiles_k5(rt,region,r19,3*s->C,cand,tile,tiles,inline_work,a->recovery?a->recovery->k5:NULL);if(rc)goto fail;prepared=1;
  E2Result*r=&c->final.storage;I F=s->F,Q=3*s->C,*guard=PTR(I,s->C);
  I C=s->C,cap=cand->C;fill(rt,r,1,C,0,guard);RUN(ncc_bn_protect,Q,1,&C,&Q,&cap,&cand->reason,&cand->count,&cand->ids,&inline_work->length,&guard);
  if(r->error){rc=r->error;goto fail;}guarded=*schedule;guarded.region_guard=guard;guarded.identity_guard=1;schedule=&guarded;
 }
 if((rc=diagnostic_stage(rt,"register allocation")))goto fail;
 rc=e6_run_internal(rt,s,8,&c->allocated,a,0,schedule,NULL,NULL,NULL);if(rc)goto fail;c->completed=2;if((rc=diagnostic_stage(rt,"symbols")))goto fail;rc=e2_symbols_run(rt,s,&c->allocated,in,n,&c->symbols);if(rc)goto fail;c->completed=3;E2MachineSymbols sy={c->symbols.refs,c->symbols.fnmap,c->symbols.valid,c->symbols.status};if((rc=diagnostic_stage(rt,"regional discovery and inference")))goto fail;if(!prepared){rc=discover_regional_candidates(region,s,cand);if(rc)goto fail;rc=e12_prepare_tiles_k5(rt,region,r19,3*s->C,cand,tile,tiles,inline_work,a->recovery?a->recovery->k5:NULL);if(rc)goto fail;}if((rc=diagnostic_stage(rt,"machine encoding")))goto fail;rc=e12_machine_run_post(rt,s,&c->allocated,&sy,n,m,text,16,cand,inline_work,&c->machine,a);if(rc)goto fail;c->completed=4;if((rc=diagnostic_stage(rt,"ELF emission")))goto fail;rc=(schedule&&schedule->defuse_apply)?e10_whole_object_k5_report(rt,r19,s,&c->machine,&c->symbols,in,obj,&c->object,a->recovery?a->recovery->k5:NULL,a->recovery?a->recovery->whole_used:NULL):e2_object_run(rt,&c->machine,&c->symbols,in,obj,&c->object);if(rc)goto fail;c->completed=5;if((rc=diagnostic_stage(rt,"object complete")))goto fail;return 0;fail:e2_compile_release(rt,c);return rc;
}

static int e15_compile_plan_mode(const E2Runtime*rt,const E2Runtime*region,const E2Runtime*r19,const E2Plan*p,const E2SymbolInput*in,I n,I m,I text,I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,RegionalCandidates*cand,InlineTileWorkspace*inline_work,int tile,I tiles,E2Compilation*c,int packed_deps){
 if(!c||!p||p->B!=1||!region||!r19||!cand||!inline_work||!a||!a->ssa_program||!a->mir_program||!a->mir_drop||(!a->lookup&&!a->weights))return 1;memset(c,0,sizeof*c);int rc=e15_plan_internal(rt,p,256,128,128,&c->final,packed_deps);if(rc)return rc;c->completed=1;
 return e15_lower_ready(rt,region,r19,in,n,m,text,obj,a,cfg,history,cand,inline_work,tile,tiles,c,NULL);
}

int compile_plan_with_control_flow_rewrites(const E2Runtime*rt,const E2Runtime*region,const E2Runtime*r19,const E2Plan*p,const E2SymbolInput*in,I n,I m,I text,I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,RegionalCandidates*cand,InlineTileWorkspace*inline_work,int tile,I tiles,E2Compilation*c){return e15_compile_plan_mode(rt,region,r19,p,in,n,m,text,obj,a,cfg,history,cand,inline_work,tile,tiles,c,0);}
int compile_packed_plan_with_control_flow_rewrites(const E2Runtime*rt,const E2Runtime*region,const E2Runtime*r19,const E2Plan*p,const E2SymbolInput*in,I n,I m,I text,I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,RegionalCandidates*cand,InlineTileWorkspace*inline_work,int tile,I tiles,E2Compilation*c){return e15_compile_plan_mode(rt,region,r19,p,in,n,m,text,obj,a,cfg,history,cand,inline_work,tile,tiles,c,1);}

/* Win64 scalar route retains the original E6 and E15 neural passes. The
 * Win64 regional splicing is opt-in and restricted to certified register-only regions. */
static int e15_prepare_fixed_gate(const E2Runtime*rt,E2FinalSSA*f,BackendOptimizationAssets*assets,const ResidentTensorPacket*original){
 if(!rt||!f||!assets||!assets->recovery||!assets->recovery->fixed||!original||!f->rep)return 0;
 RecoveredOptimizationAssets*ar=(RecoveredOptimizationAssets*)assets->recovery;E2SSA*z=&f->ssa;I C=z->C,K=z->K,P=z->P,G=z->G,E=z->E,F=z->F;
 if(C<11508||K<465||P<2844||G<556||E<2819||F<7)return 0;
 static const char*const paths[]={"/rows","/args","/live","/metadata/targets","/metadata/mem","/metadata/rep","/metadata/call","/metadata/active","/metadata/phi","/metadata/edges","/metadata/order","/metadata/reach","/metadata/blocks","/metadata/lp","/metadata/origins","/metadata/accepted","/counts/n","/counts/nl","/counts/nb","/counts/ne","/counts/nphi","/counts/nedge","/counts/nu","/counts/nf","/producer_status"};
 const void*ptrs[]={z->rows,z->args,z->live,z->targets,z->mem,f->rep,z->call,f->active,z->phi,z->edges,z->order,f->reach,z->blocks,NULL,NULL,NULL,z->counts,z->counts+1,z->counts+2,z->counts+3,z->counts+4,z->counts+5,z->counts+6,z->counts+7,z->producer};
 size_t sizes[]={C*56,C*256,C,C*16,C*8,C*8,C*8,C,P*24,G*16,E*8,K,K*32,0,0,0,8,8,8,8,8,8,8,8,4};
 ResidentTensorPacket packet=*original;ResidentTensorLeaf leaves[25];int ready=1;
 for(int i=0;i<25;i++){const ResidentTensorLeaf*l=NULL;for(size_t j=0;j<original->leaf_count;j++)if(!strcmp(original->leaves[j].path,paths[i])){l=original->leaves+j;break;}if(!l){ready=0;break;}leaves[i]=*l;
  if(ptrs[i]){size_t bytes=l->dtype==E17AP_I64?8:l->dtype==E17AP_U32?4:1;for(unsigned j=0;j<l->rank;j++){if(!l->dim[j]||bytes>SIZE_MAX/l->dim[j]){ready=0;break;}bytes*=l->dim[j];}if(bytes!=sizes[i]){ready=0;break;}leaves[i].data=(void*)ptrs[i];leaves[i].storage_base=ptrs[i];leaves[i].storage_bytes=bytes;}
 }
 if(!ready)return 0;packet.leaf_count=25;packet.leaves=leaves;I*good=(I*)reserve(rt,&f->storage,1,8),*bind=(I*)reserve(rt,&f->storage,72*6,8),*pred=(I*)reserve(rt,&f->storage,2560,8);if(f->storage.error)return f->storage.error;
 if(getenv("NCC_FIXED_PACKET_DUMP_DIR")){for(int i=0;i<25;i++){fprintf(stderr,"fixed packet leaf %d %s bytes=%zu\\n",i,leaves[i].path,leaves[i].storage_bytes);e15_fixed_dump(rt,getenv("NCC_FIXED_PACKET_DUMP_DIR"),i,&leaves[i]);}}
 int rc=rewrite_fixed_loop_packet(rt,&packet,ar->fixed,BU_BYTES,good,bind,pred);if(rc)return rc;ar->fixed_good=good;ar->fixed_bind=bind;
 if(getenv("NCC_DIAGNOSTIC_STAGES")&&rt->read_capacity){I hg=0;rc=rt->read_capacity(rt->user,&hg,good);if(!rc)fprintf(stderr,"fixed-loop selector: good=%lld\n",(long long)hg);}
 return rc;
}

static int ba_lower_ready(const E2Runtime*rt,const E2SymbolInput*in,I n,I m,I text,I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,E2Compilation*c,const LiveSchedulingAssets*schedule,RegionalCandidates*cand,InlineTileWorkspace*work,int tile,I tiles,const ResidentTensorPacket*original,const E17AUSource*source){
 const char*stage="R13";int rc=0;BAUnwind uw={0};MachineCodeSplice compact={0};
 E2Result region_storage={0};RegionalCandidates auto_cand={0};InlineTileWorkspace auto_work={0};int auto_region=0;
 if(a->recovery&&a->recovery->r13){rc=report_function_decisions(rt,&c->final,a->recovery->r13,a->recovery->r13_used);if(rc)goto fail;}
 /* g4b17r-fixed's Python transaction does not include the older E14 CFG
  * rewrite. Keep that learned transaction active for the standard native
  * route and leave the fixed parity route at the qualified SSA packet. */
 stage="CFG";if((rc=diagnostic_stage(rt,stage)))goto fail;if(cfg&&!(a->recovery&&a->recovery->fixed)){rc=rewrite_control_flow(rt,&c->final,cfg,history);if(rc)goto fail;}
 stage="G2";if((rc=diagnostic_stage(rt,stage)))goto fail;if(a->recovery){rc=e17bo_g2a(rt,&c->final);if(rc)goto fail;}
 stage="SSA rewrite";if((rc=diagnostic_stage(rt,stage)))goto fail;SSARewriteResult rewritten;rc=rewrite_ssa_branch_conditions(rt,&c->final.ssa,a->weights,a->ssa_program,a->lookup,&rewritten);if(rc)goto fail;E2SSA*s=&c->final.ssa;
 rc=rt->copy(rt->user,(void*)s->args,rewritten.ssa.args,(size_t)s->B*s->C*32*8);if(!rc)rc=rt->copy(rt->user,(void*)s->live,rewritten.ssa.live,(size_t)s->B*s->C);{int x=release_ssa_rewrite(rt,&rewritten);if(!rc)rc=x;}if(rc)goto fail;
 /* The qualified Python path performs its scalar-phi cleanup and integer
  * optimizer after the learned SSA transaction. Reuse the existing GPU
  * transactions at that same boundary; no host graph is inspected. */
 if(a->recovery){rc=e17bo_r3(rt,&c->final);if(rc)goto fail;}
 if(!getenv("NCC_SKIP_E15_OPT")){E2Result opt={0};rc=e15_ssa_optimize(rt,&c->final,&opt);if(rc)goto fail;}
 /* The Python fixed-loop adapter observes the completed SSA optimizer before
  * native backend-only CFG transactions. Keep that ordering exact. */
 BackendOptimizationAssets fixed_assets={0};RecoveredOptimizationAssets fixed_recovery={0};
 if(a->recovery&&a->recovery->fixed&&original){fixed_assets=*a;fixed_recovery=*a->recovery;fixed_assets.recovery=&fixed_recovery;a=&fixed_assets;rc=e15_prepare_fixed_gate(rt,&c->final,&fixed_assets,original);if(rc)goto fail;}
 stage="K5 live";if((rc=diagnostic_stage(rt,stage)))goto fail;if(a->recovery&&a->recovery->k5&&a->recovery->k5_live_stats){rc=rewrite_live_graphs(rt,&c->final,a->recovery->k5,a->recovery->k5_live_stats);if(rc)goto fail;}
 /* NCC_XR4_BEGIN: root-preserving learned SSA transaction. */
 rc=xr4_run(rt,&c->final);if(rc)goto fail;
 /* NCC_XR4_END */
 /* NCC_XR5_BEGIN: proof-linked learned CFG transaction before ISEL. */
 rc=xr5_run(rt,&c->final);if(rc)goto fail;
 /* NCC_XR5_END */

 /* R19 whole-function proof uses the original monotonic SSA view. R20
  * allocates new row/operand/order storage and retains the original arena
  * in final.storage until compilation release. R19 admits only call-free
  * pure bodies, so no admitted body contains an R20 replacement site.
  * Preserve the existing proof and use the NEW machine for splice/unwind. */
 E2SSA whole_ssa=*s;
#ifdef NCC_R20_INLINE
 /* Candidate build: ordinary Win64 source path with all original optimizers
  * enabled. Advanced legacy region jobs retain their exact allocation contract. */
 BackendOptimizationAssets r20_assets;RecoveredOptimizationAssets r20_recovery;
 if(source&&a->recovery&&a->recovery->k5_live_stats&&(!cand&&!work)){
  I delta=0;stage="R20 live scalar inlining";if((rc=diagnostic_stage(rt,stage)))goto fail;
  rc=r20_live_source(rt,source,&c->final,&delta);if(rc)goto fail;s=&c->final.ssa;
  r20_assets=*a;r20_recovery=*a->recovery;r20_recovery.rep=c->final.rep;r20_recovery.active=c->final.active;r20_assets.recovery=&r20_recovery;a=&r20_assets;
  /* Host allocation extents only; no inspection of edits or graph rows. */
  if(delta<0||delta>(2000000-m)/8||delta>(32000000-text)/120||delta>(4000000-n)/4){rc=1;goto fail;}
  n+=4*delta;m+=8*delta;text+=120*delta;
  if(delta>(32000000-obj)/240)obj=32000000;else obj+=240*delta;
 }
#else
 (void)source;
#endif
 stage="regional candidate preparation";if((rc=diagnostic_stage(rt,stage)))goto fail;LiveSchedulingAssets guarded={0};
#ifdef NCC_R20_INLINE
 /* Ordinary Win64: allocate from the post-R20 SSA capacity, not the stale
  * frontend extent. Schedule only the GPU-compacted, structurally eligible
  * graph extent; all original R19 model/proof/splice steps remain unchanged. */
 if(source&&!cand&&!work&&schedule&&a->recovery&&a->recovery->k5){
  E2Result*r=&region_storage;I Q=3*s->C;int cap=12;auto_cand.C=cap;
  auto_cand.op=PTR(int,Q*cap);auto_cand.width=PTR(int,Q*cap);auto_cand.value=PTR(I,Q*cap);auto_cand.ref=PTR(int,Q*cap*2);auto_cand.count=PTR(int,Q);
  auto_cand.ids=PTR(I,Q*cap);auto_cand.leaf=PTR(I,Q*2);auto_cand.reason=PTR(I,Q);auto_cand.meta=PTR(I,Q*7);auto_cand.keep=PTR(I,Q*cap);auto_cand.prefix=PTR(I,Q);
  auto_work.length=PTR(I,Q);auto_work.code=PTR(unsigned char,Q*cap*64);auto_work.proposal=PTR(I,Q*5);auto_work.chosen=PTR(I,Q);
  if(r->error){rc=r->error;goto fail;}
  rc=discover_regional_candidates(rt,s,&auto_cand);if(rc)goto fail;
  rc=r20_region_filter(rt,s,&auto_cand);if(rc)goto fail;
  I count=Q; /* scalar compacted allocation extent, never a graph or decision */
  if(rt->read_capacity){rc=rt->read_capacity(rt->user,&count,auto_cand.prefix+Q-1);if(rc)goto fail;if(count<0||count>Q){rc=1;goto fail;}}
  if(getenv("NCC_DIAGNOSTIC_STAGES"))fprintf(stderr,"R19 regional admitted capacity: %lld\n",count);
  if(count){tile=24;tiles=(count+tile-1)/tile;
   rc=e12_prepare_tiles_target(rt,rt,rt,Q,&auto_cand,tile,tiles,&auto_work,a->recovery->k5,1);if(rc)goto fail;
   cand=&auto_cand;work=&auto_work;auto_region=1;
  }
 }else
#endif
 /* Retain explicit legacy path and its original capacity contract. */
 if(cand&&work&&a->recovery&&a->recovery->k5&&s->C<640&&schedule){
  rc=discover_regional_candidates(rt,s,cand);if(!rc)rc=e12_prepare_tiles_target(rt,rt,rt,3*s->C,cand,tile,tiles,work,a->recovery->k5,1);if(rc)goto fail;
  E2Result*r=&c->final.storage;I C=s->C,Q=3*C,cap=cand->C,*guard=PTR(I,C);fill(rt,r,1,C,0,guard);RUN(ncc_bn_protect,Q,1,&C,&Q,&cap,&cand->reason,&cand->count,&cand->ids,&work->length,&guard);if(r->error){rc=r->error;goto fail;}guarded=*schedule;guarded.region_guard=guard;guarded.identity_guard=1;schedule=&guarded;
 }else{cand=NULL;work=NULL;}
 stage="ISEL/register allocation";if((rc=diagnostic_stage(rt,stage)))goto fail;rc=e6_run_internal(rt,s,8,&c->allocated,a,1,schedule,original,auto_region?cand:NULL,auto_region?work:NULL);if(rc)goto fail;c->completed=2;
 /* The exact physical capacity is also the bound for subsequent symbol and
  * machine scans. G2 can only remove rows; it cannot grow this allocation. */
 if(s->B==1&&rt->read_capacity)n=c->allocated.H;
 stage="symbols";if((rc=diagnostic_stage(rt,stage)))goto fail;rc=e2_symbols_run(rt,s,&c->allocated,in,n,&c->symbols);if(rc)goto fail;c->completed=3;
 E2MachineSymbols sym={c->symbols.refs,c->symbols.fnmap,c->symbols.valid,c->symbols.status};
 stage="machine emission/unwind";if((rc=diagnostic_stage(rt,stage)))goto fail;rc=machine_run_mode(rt,s,&c->allocated,&sym,n,m,text,16,&c->machine,&uw,a,NULL,cand,work);if(rc)goto fail;c->completed=4;
 rc=e2_release(rt,&region_storage);if(rc)goto fail;
 E2Machine*ma=&c->machine;E2Symbols*sy=&c->symbols;E2Result*r=&ma->storage;
 stage="whole-region rewrite";if((rc=diagnostic_stage(rt,stage)))goto fail;if(a->recovery){rc=e10_whole_win64_k5(rt,&whole_ssa,ma,uw.bytes,uw.stride,&compact,a->recovery->k5);if(rc)goto fail;if(a->recovery->whole_used){rc=rt->copy(rt->user,a->recovery->whole_used,compact.used,(size_t)s->F*4);if(rc)goto fail;}ma=&compact.machine;}I B=s->B,F=s->F,S=sy->S,L=sy->L,N=sy->N,G=sy->G,R=sy->NR,M=ma->M,D=sy->D;
 stage="COFF view";if((rc=diagnostic_stage(rt,stage)))goto fail;I *ts=PTR(I,B),*ds=PTR(I,B),*nf=PTR(I,B),*nt=PTR(I,B),*nd=PTR(I,B),*len=PTR(I,B*S),*dr=PTR(I,B*R*2);U*st=PTR(U,B);unsigned char*v=PTR(unsigned char,B);
 const I*datarel=in->datarel;const U*producer=s->producer;
 RUN(ncc_ba_coff_view,S>R?S:R,B,&F,&S,&L,&N,&G,&R,&M,&D,&sy->counts,&ma->fn_offsets,&sy->stringprefix,&ma->rel_prefix,&sy->head,&sy->names,&sy->map,&datarel,&producer,&c->allocated.mir_status,&c->allocated.ra_status,&ma->status,&sy->status,&ma->valid,&sy->valid,&uw.valid,&ts,&ds,&nf,&nt,&nd,&len,&dr,&st,&v);
 if(r->error){rc=r->error;goto fail;}
 E17AXInput x={B,F,S,L,M,R,ma->TEXT,D,ts,ds,sy->alignment,nf,ma->fn_offsets,ma->fn_size,len,sy->meta,sy->head,sy->map,ma->relocations,dr,nt,nd,ma->text,sy->data,uw.bytes,sy->names,v,st,uw.stride};
 stage="COFF writer";if((rc=diagnostic_stage(rt,stage)))goto fail;rc=e17ax_coff_run(rt,&x,obj,&c->object);if(compact.n){int e=e10_splice_release(rt,&compact);if(!rc)rc=e;}if(rc)goto fail;c->completed=5;return 0;
 fail:fprintf(stderr,"Win64 backend failed at %s (rc=%d)\n",stage,rc);e2_release(rt,&region_storage);if(compact.n)e10_splice_release(rt,&compact);e2_compile_release(rt,c);return rc;
}

/* Borrowed finalized SSA -> independent backend result. All tensors read by
 * the backend are copied under the complete ResidentSSA status gate. The
 * packet is immutable, including when CFG/SSA edits are selected. */
static void *e17aw_clone(const E2Runtime*rt,E2Result*r,const unsigned*status,const void*src,size_t n){
 if(r->error)return NULL;
 if(n>(size_t)INT_MAX*8u||(n&&!src)){r->error=1;return NULL;}
 unsigned char *dst=reserve(rt,r,n,1);if(r->error||!n)return dst;
 I bytes=(I)n;void*args[]={&bytes,&status,&src,&dst};
 launch(rt,r,"ncc_e17aw_gate_copy",(bytes+7)/8,1,args);return dst;
}
static int lower_final_mode(const E2Runtime*rt,const E2Runtime*region,const E2Runtime*r19,const E2FinalSSA*in,const unsigned*status,const E2SymbolInput*sy,I n,I m,I text,I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,RegionalCandidates*cand,InlineTileWorkspace*work,int tile,I tiles,E2Compilation*c,int win64,const LiveSchedulingAssets*schedule,const ResidentTensorPacket*original,const E17AUSource*source){
 if(!c)return 1;memset(c,0,sizeof(*c));
 if(!rt||!rt->alloc||!rt->release||!rt->copy||!rt->launch||!rt->sync||!region||!r19||!in||!status||!sy||(!win64&&(!cand||!work))||!a||!a->ssa_program||!a->mir_program||!a->mir_drop||(!a->lookup&&!a->weights))return 1;
 const E2SSA*s=&in->ssa;I C=s->C,K=s->K,E=s->E,G=s->G,P=s->P,F=s->F;
 if(s->B!=1||C<1||C>1000000||K<1||K>4096||E<0||E>C||G<0||G>1000000||P<0||P>1000000||F<1||F>C)return 1;
 E2FinalSSA*f=&c->final;E2Result*r=&f->storage;f->ssa=*s;E2SSA*z=&f->ssa;
 #define CL(field,src,count,width) (field)=e17aw_clone(rt,r,status,(src),(size_t)(count)*(width))
 CL(z->counts,s->counts,8,8);CL(z->rows,s->rows,C,56);CL(z->args,s->args,C,256);CL(z->targets,s->targets,C,16);CL(z->mem,s->mem,C,8);CL(z->call,s->call,C,8);CL(z->order,s->order,E,8);CL(z->edges,s->edges,G,16);CL(z->blocks,s->blocks,K,32);CL(z->phi,s->phi,P,24);CL(z->live,s->live,C,1);CL(f->active,in->active,C,1);CL(f->reach,in->reach,K,1);
 BackendOptimizationAssets aa;RecoveredOptimizationAssets ar;
 if(win64&&a->recovery){aa=*a;ar=*a->recovery;aa.recovery=&ar;a=&aa;ar.active=f->active;
  if(in->rep){CL(f->rep,in->rep,C,8);ar.rep=f->rep;}
 }
 /* The fixed-loop adapter must match the original packet exactly. Clone only
  * the mutable fields; immutable metadata descriptors are borrowed. */
 E2SymbolInput symbols=*sy;CL(symbols.data_counts,sy->data_counts,3,8);
 #undef CL
 unsigned*prod=PTR(unsigned,1);copy(rt,r,prod,status,sizeof(unsigned));z->producer=prod;
 if(r->error){int rc=r->error;e2_plan_release(rt,f);return rc;}
 c->completed=1;
 return win64?ba_lower_ready(rt,&symbols,n,m,text,obj,a,cfg,history,c,schedule,cand,work,tile,tiles,original,source):e15_lower_ready(rt,region,r19,&symbols,n,m,text,obj,a,cfg,history,cand,work,tile,tiles,c,schedule);
}

int e17aw_lower_final(const E2Runtime*rt,const E2Runtime*region,const E2Runtime*r19,const E2FinalSSA*in,const unsigned*status,const E2SymbolInput*sy,I n,I m,I text,I obj,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,RegionalCandidates*cand,InlineTileWorkspace*work,int tile,I tiles,E2Compilation*c){return lower_final_mode(rt,region,r19,in,status,sy,n,m,text,obj,a,cfg,history,cand,work,tile,tiles,c,0,NULL,NULL,NULL);}
static const ResidentTensorLeaf*ba_leaf(const ResidentTensorPacket*p,const char*key){if(p)for(size_t j=0;j<p->leaf_count;j++)if(!strcmp(p->leaves[j].path,key))return p->leaves+j;return NULL;}
static int ca_lower_source(const E2Runtime*rt,const E17AUSource*x,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,E2Compilation*c,const LiveSchedulingAssets*schedule,const E17AWJob*w){
 if(!rt||!rt->alloc||!rt->release||!rt->launch||!rt->copy||!rt->sync||!x||!c||!a||(cfg&&!history))return 1;
 memset(c,0,sizeof(*c));const ResidentTensorPacket*p=e17au_source_packet(x);const CompilationCapacity*cap=e17au_source_capacity(x);
 const ResidentTensorLeaf *t=ba_leaf(p,"/metadata/symbols/terms"),*n=ba_leaf(p,"/metadata/symbols/token_count"),*sp=ba_leaf(p,"/metadata/symbols/spans"),*src=ba_leaf(p,"/metadata/symbols/source"),*st=ba_leaf(p,"/producer_status");
 if(!cap||!t||!n||!sp||!src||!st||t->rank!=2||src->rank!=2||t->dim[1]<1||src->dim[1]<1||t->dim[1]>INT_MAX||src->dim[1]>INT_MAX)return 1;
 I T=t->dim[1],N=src->dim[1];void*status=NULL;int rc=rt->alloc(rt->user,&status,sizeof(unsigned));if(rc||!status)return rc?rc:1;
 rc=rt->copy(rt->user,status,st->data,sizeof(unsigned));
 if(!rc){const void *np=n->data,*tp=t->data,*spp=sp->data,*srcp=src->data,*stp=st->data;const PlannedSourceCompilation*src_comp=e17au_source_compilation(x);int long_bytes=src_comp?src_comp->front.types.target_long_bytes:8;void*aa[]={&T,&N,&long_bytes,&np,&tp,&spp,&srcp,&stp,&status};rc=rt->launch(rt->user,"ncc_ba_source_gate",(unsigned)T,1,aa);}
 if(!rc)rc=lower_final_mode(rt,rt,rt,e17au_source_final(x),status,e17au_source_symbols(x),cap->N,cap->M,cap->TEXT,cap->OBJ,a,cfg,history,w?w->candidates:NULL,w?w->inline_work:NULL,w?w->tile:1,w?w->tiles:1,c,1,schedule,p,x);
 int z=rt->sync(rt->user),q=rt->release(rt->user,status);if(!rc&&(z||q)){e2_compile_release(rt,c);rc=z?z:q;}return rc;
}

int e17bb_lower_source(const E2Runtime*rt,const E17AUSource*x,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,E2Compilation*c,const LiveSchedulingAssets*schedule){return ca_lower_source(rt,x,a,cfg,history,c,schedule,NULL);}
int e17ca_lower_source(const E2Runtime*rt,const E17AUSource*x,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,const E17AWJob*w,E2Compilation*c,const LiveSchedulingAssets*schedule){if(!w)return 1;return ca_lower_source(rt,x,a,cfg,w->history,c,schedule,w);}
int e17ba_lower_source(const E2Runtime*rt,const E17AUSource*x,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,I*history,E2Compilation*c){return e17bb_lower_source(rt,x,a,cfg,history,c,NULL);}

int e17bb_lower_elf(const E2Runtime*rt,const E17AUSource*x,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,const E17AWJob*w,E2Compilation*c,const LiveSchedulingAssets*schedule){
 if(!x||!w||!schedule)return 1;const CompilationCapacity*cap=e17au_source_capacity(x);const ResidentTensorLeaf*st=ba_leaf(e17au_source_packet(x),"/producer_status");if(!cap||!st)return 1;
 return lower_final_mode(rt,rt,rt,e17au_source_final(x),st->data,e17au_source_symbols(x),cap->N,cap->M,cap->TEXT,cap->OBJ,a,cfg,w->history,w->candidates,w->inline_work,w->tile,w->tiles,c,0,schedule,NULL,NULL);
}
