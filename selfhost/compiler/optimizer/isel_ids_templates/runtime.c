#include "runtime.h"
#include "g3c_compact.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef E2I I;typedef unsigned U;
/* Native tensor orchestration only. No device-derived decision is read back. */
static void g3c_diag_dump(const E2Runtime*t,const char*dir,const char*name,const void*p,size_t n){if(!dir||!*dir||!t||!t->read_bytes||!p||!n||t->sync(t->user))return;void*x=malloc(n);if(!x||t->read_bytes(t->user,x,p,n)){free(x);return;}char path[1024];if(snprintf(path,sizeof path,"%s\\%s",dir,name)>0&&strlen(path)<sizeof path){FILE*f=fopen(path,"wb");if(f){fwrite(x,1,n,f);fclose(f);}}free(x);}
int rewrite_instruction_selection(const E2Runtime*t,const E2SSA*s,E2Result*r,const InstructionSelectionAssets*m,const I*guard){
 if(!t||!s||!r||!m||!m->templates||!m->cost||!t->alloc||!t->release||!t->launch||!t->sync)return 1;
 I C=s->C,O=r->O,P=s->P;if(s->B!=1||C<1||O<1||P<0||C>1000000)return 1;
 /* Match the existing Win64 scheduled backend limit. All arrays and
  * kernel lane indices are sized from O; at 65535, score+binding is <38 MiB.
  * Do not silently drop the original learned pass at 4096 rows. */
 if(O>65535)return 1;
 void*own[24];int n=0,rc=0;
 #define AL(ty,p,N) ty*p=0;do{rc=t->alloc(t->user,(void**)&p,(size_t)(N)*sizeof(*p));if(rc||!p){if(!rc)rc=1;goto done;}own[n++]=p;}while(0)
 #define RUN(name,N,...) do{void*av[]={__VA_ARGS__};rc=t->launch(t->user,#name,(unsigned)(N),1,av);if(rc)goto done;}while(0)
 #define COPY(d,s,nbytes) do{if(!rc&&nbytes)rc=t->copy(t->user,d,s,nbytes);if(rc)goto done;}while(0)
 AL(I,defs,C);AL(I,num,C);AL(I,uses,C);AL(U,observed,O);AL(U,bad,1);AL(I,q,2*O*13);AL(float,score,2*O*24);AL(I,bind,2*O*24);AL(I,best,2*O);AL(U,prior,O);AL(U,internal,O);AL(I,chosen,O);AL(U,constants,O);AL(U,old_tombstone,O);
 I zero=0,one=1;U uz=0;
 #define COUNTS() do{RUN(ncc_e2_fill,C,&C,&O,&defs);RUN(ncc_e2_fill,C,&C,&zero,&num);RUN(ncc_e2_fill,C,&C,&zero,&uses);RUN(ncc_e2_fill_u,O,&O,&uz,&observed);RUN(ncc_e2_fill_u,1,&one,&uz,&bad);RUN(ncc_bq_mir_counts,O,&C,&O,&r->count,&s->producer,&r->mir_status,&r->headers,&r->operands,&defs,&num,&uses,&observed,&bad);RUN(ncc_bq_ssa_counts,C>P?C:P,&C,&P,&s->counts,&s->rows,&s->args,&s->mem,&s->call,&s->phi,&s->live,&s->producer,&uses);}while(0)
 COUNTS();
 RUN(ncc_bq_discover,2*O,&C,&O,&r->count,&s->counts,&s->rows,&s->args,&s->live,&s->producer,&r->mir_status,&r->headers,&r->operands,&defs,&num,&uses,&observed,&bad,&guard,&q);
 if(getenv("NCC_G3C_DIAGNOSTICS")&&t->read_bytes){
  I *hq=(I*)malloc((size_t)2*O*13*sizeof(I));if(hq&&t->sync(t->user)==0&&t->read_bytes(t->user,hq,q,(size_t)2*O*13*sizeof(I))==0){I nq=0;for(I j=0;j<2*O;j++)if(hq[13*j])nq++;fprintf(stderr,"G3C discover records=%lld\\n",(long long)nq);}free(hq);
 }
 RUN(ncc_bq_score,2*O*24,&O,&C,&q,&m->templates,&m->cost,&score,&bind);RUN(ncc_bq_pick,2*O,&O,&score,&best);
 if(getenv("NCC_G3C_DUMP_DIR")){g3c_diag_dump(t,getenv("NCC_G3C_DUMP_DIR"),"q.i64",q,(size_t)2*O*13*sizeof(I));g3c_diag_dump(t,getenv("NCC_G3C_DUMP_DIR"),"score.f32",score,(size_t)2*O*24*sizeof(float));g3c_diag_dump(t,getenv("NCC_G3C_DUMP_DIR"),"bind.i64",bind,(size_t)2*O*24*sizeof(I));g3c_diag_dump(t,getenv("NCC_G3C_DUMP_DIR"),"best.i64",best,(size_t)2*O*sizeof(I));}
 if(getenv("NCC_G3C_DIAGNOSTICS")&&t->read_bytes){
  I *hb=(I*)malloc((size_t)2*O*sizeof(I));if(hb&&t->sync(t->user)==0&&t->read_bytes(t->user,hb,best,(size_t)2*O*sizeof(I))==0){I nb=0;for(I j=0;j<2*O;j++)if(hb[j]>=0)nb++;fprintf(stderr,"G3C picks=%lld\\n",(long long)nb);}free(hb);
 }
 RUN(ncc_e2_fill_u,O,&O,&uz,&prior);RUN(ncc_e2_fill_u,O,&O,&uz,&internal);RUN(ncc_e2_fill_u,O,&O,&uz,&constants);U*nil=0;
 RUN(ncc_bq_mark,O,&O,&q,&best,&nil,&prior);RUN(ncc_bq_mark,O,&O,&q,&best,&prior,&internal);RUN(ncc_bq_choose,O,&O,&q,&best,&prior,&internal,&chosen,&constants);
 if((rc=ncc_g3c_snapshot_tombstones_cuda(O,r->count,r->headers,old_tombstone)))goto done;if((rc=t->sync(t->user)))goto done;
 RUN(ncc_bq_commit,O,&O,&r->count,&q,&m->templates,&best,&bind,&chosen,&internal,&r->headers,&r->operands);
 COUNTS();RUN(ncc_bq_drop_constants,O,&C,&O,&r->count,&constants,&uses,&guard,&r->headers,&r->operands);
 /* G3C's Python implementation compacts rows made unreachable by accepted
  * affine transactions. The old native adapter left code-2 tombstones in
  * place, so later learned passes saw the wrong row extent. Keep the
  * predicate and all subsequent compaction on device memory. */
 AL(I,keep,O);AL(I,scan_a,O);AL(I,scan_b,O);AL(I,prefix,O+1);AL(I,oh,O*16);AL(I,oo,O*14);AL(I,cstats,1);
 if((rc=t->sync(t->user)))goto done;
 if(getenv("NCC_G3C_DIAGNOSTICS"))fprintf(stderr,"G3C compaction launch rows=%lld count=%p headers=%p keep=%p\\n",(long long)O,(void*)r->count,(void*)r->headers,(void*)keep);
 rc=ncc_g3c_keep_preserve_cuda(O,r->count,old_tombstone,r->headers,keep);
 if(!rc)rc=t->sync(t->user);
 if(getenv("NCC_G3C_DIAGNOSTICS"))fprintf(stderr,"G3C compaction launch rc=%d\\n",rc);
 if(rc)goto done;
 COPY(scan_a,keep,(size_t)O*8);if(getenv("NCC_G3C_DIAGNOSTICS"))fprintf(stderr,"G3C compact copied keep\\n");I mode=0;I*sa=scan_a;I*sb=scan_b;
 for(I step=1;step<O;step*=2){RUN(ncc_e2_scan,O,&O,&step,&mode,&sa,&sb);I*st=sa;sa=sb;sb=st;}
 if(getenv("NCC_G3C_DIAGNOSTICS"))fprintf(stderr,"G3C compact scanned\\n");
 if(sa!=scan_a)COPY(scan_a,sa,(size_t)O*8);
 COPY(prefix,scan_a,(size_t)O*8);
 if(getenv("NCC_G3C_DIAGNOSTICS"))fprintf(stderr,"G3C compact inclusive prefix\\n");
 if(getenv("NCC_G3C_DIAGNOSTICS")){int se=t->sync(t->user);fprintf(stderr,"G3C compact sync-before=%d\\n",se);if(se){rc=se;goto done;}}
 RUN(ncc_e6_mir_compact,O,&O,&keep,&prefix,&r->headers,&r->operands,&oh,&oo);
 if(getenv("NCC_G3C_DIAGNOSTICS"))fprintf(stderr,"G3C compact rows copied\\n");
 if(getenv("NCC_G3C_DIAGNOSTICS")){int se=t->sync(t->user);fprintf(stderr,"G3C compact sync-after=%d\\n",se);if(se){rc=se;goto done;}}
 COPY(r->headers,oh,(size_t)O*16*8);COPY(r->operands,oo,(size_t)O*14*8);
 I NB=s->K+1,NR=C+1;
 if(getenv("NCC_G3C_DIAGNOSTICS"))fprintf(stderr,"G3C compact offsets NB=%lld NR=%lld\\n",(long long)NB,(long long)NR);
 RUN(ncc_e6_mir_offsets,NB,&O,&NB,&prefix,&r->count,&r->block_offsets);
 if(getenv("NCC_G3C_DIAGNOSTICS"))fprintf(stderr,"G3C compact block offsets done\\n");
 RUN(ncc_e6_mir_offsets,NR,&O,&NR,&prefix,&r->count,&r->row_offsets);
 if(getenv("NCC_G3C_DIAGNOSTICS"))fprintf(stderr,"G3C compact row offsets done\\n");
 RUN(ncc_e6_mir_count,O,&O,&prefix,&r->count,&keep,&cstats);
 done:{int e=t->sync(t->user);if(!rc)rc=e;while(n){e=t->release(t->user,own[--n]);if(!rc)rc=e;}}return rc;
}
