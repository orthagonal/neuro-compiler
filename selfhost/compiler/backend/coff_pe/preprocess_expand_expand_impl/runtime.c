#include "runtime.h"
#include "expand.h"
#include <stdint.h>
#include <string.h>
typedef E2I I;typedef unsigned char B;typedef unsigned U;
static void *take(const E2Runtime*t,E2Result*r,size_t n,size_t w){void*p=0;if(r->error)return 0;if(!n||n>SIZE_MAX/w||n*w>SIZE_MAX-r->allocated||r->allocation_count>=128){r->error=1;return 0;}int rc=t->alloc(t->user,&p,n*w);if(rc||!p){r->error=rc?rc:1;return 0;}r->allocations[r->allocation_count++]=p;r->allocated+=n*w;return p;}
#define A(T,n) ((T*)take(t,r,(size_t)(n),sizeof(T)))
#define RUN(name,n,...) do{void*a[]={__VA_ARGS__};if(!r->error){r->error=t->launch(t->user,#name,(unsigned)(n),1,a);r->launches++;}}while(0)
static void prefix(const E2Runtime*t,E2Result*r,I N,const I*input,I*in,I*tmp,I*out){if(!r->error)r->error=t->copy(t->user,in,input,(size_t)N*sizeof(I));int mode=0;for(I step=1;step<N;step*=2){RUN(ncc_e2_scan,N,&N,&step,&mode,&in,&tmp);I*q=in;in=tmp;tmp=q;}RUN(ncc_e2_exclusive,N+1,&N,&in,&out);}
static int plain(const E2Runtime*t,const B*raw,I N,I cap,int win,E17BIPreprocess*out){
 memset(out,0,sizeof*out);out->capacity=cap;E2Result*r=&out->storage;
 B*dst=out->source=A(B,cap),*spliced=A(B,N),*normal=A(B,N);
 I*length=out->length=A(I,1),*ns=A(I,1),*marks=A(I,N),*work=A(I,N),*tmp=A(I,N),*scan=A(I,N+1);U*status=out->status=A(U,1);
 RUN(ncc_bi_clear,cap,&cap,&dst,&status,&length);
 RUN(ncc_bi_marks,N,&N,&raw,&marks,&status);
 prefix(t,r,N,marks,work,tmp,scan);
 RUN(ncc_bi_splice,N,&N,&raw,&marks,&scan,&spliced,&ns);
 RUN(ncc_bi_normalize,1,&N,&spliced,&ns,&normal,&status);
 RUN(ncc_cb_plain_validate,N,&N,&cap,&win,&normal,&ns,&status);
 RUN(ncc_cb_plain_copy,cap,&cap,&normal,&ns,&status,&dst,&length);
 if(r->error){int rc=r->error;e17bi_release(t,out);return rc;}return 0;}
/* Device-resident count -> scan -> emit, scratch scales with active lanes
 * rather than source bytes. All allocations use explicit host size bounds. */
static void expand_pack(const E2Runtime*t,E2Result*r,I N,I cap,int win,const B*s,const I*rows,B*dst,I*length,U*status,B*scratch,I lanes){
 I*counts=A(I,N),*work=A(I,N),*tmp=A(I,N),*scan=A(I,N+1);int emit=0;
 RUN(ncc_bi_expand_pass,lanes,&N,&cap,&lanes,&win,&emit,&s,&rows,&counts,&scan,&dst,&status,&scratch);
 prefix(t,r,N,counts,work,tmp,scan);emit=1;
 RUN(ncc_bi_expand_pass,lanes,&N,&cap,&lanes,&win,&emit,&s,&rows,&counts,&scan,&dst,&status,&scratch);
 RUN(ncc_bi_finish,1,&N,&scan,&status,&length);
 /* Macro expansion can introduce API declarations whose direct declarator
  * was not visible during the first lexical normalization pass.  Reuse the
  * same device normalizer over the packed output before it enters the lexer;
  * this is an in-place GPU pass and does not alter production residency. */
 RUN(ncc_bi_normalize,1,&cap,&dst,&length,&dst,&status);
}
int e17bi_preprocess(const E2Runtime*t,const B*raw,I N,I cap,int win,E17BIPreprocess*out){
 if(!t||!t->alloc||!t->release||!t->copy||!t->launch||!t->sync||!raw||!out||N<1||N>4000000||cap<1||cap>4000000||(win!=0&&win!=1))return 1;
 /* Keep the established large macro-free input contract. Explicit catalog
  * mode, including a source-only catalog, supports large macro inputs. */
 if(N>2048||cap>2048)return plain(t,raw,N,cap,win,out);
 memset(out,0,sizeof*out);out->capacity=cap;E2Result*r=&out->storage;
 I lanes=N<PP_LANES?N:PP_LANES;B*dst=out->source=A(B,cap),*spliced=A(B,N),*normal=A(B,N),*scratch=A(B,lanes*PP_WORK_BYTES);
 I*length=out->length=A(I,1),*ns=A(I,1),*rows=A(I,N*8),*marks=A(I,N),*work=A(I,N),*tmp=A(I,N),*scan=A(I,N+1);U*status=out->status=A(U,1);
 RUN(ncc_bi_clear,cap,&cap,&dst,&status,&length);
 RUN(ncc_bi_marks,N,&N,&raw,&marks,&status);
 prefix(t,r,N,marks,work,tmp,scan);
 RUN(ncc_bi_splice,N,&N,&raw,&marks,&scan,&spliced,&ns);
 RUN(ncc_bi_normalize,1,&N,&spliced,&ns,&normal,&status);
 RUN(ncc_bi_directives,N,&N,&normal,&ns,&rows,&status);
 RUN(ncc_bi_activate,1,&N,&win,&normal,&rows,&status,&scratch);
 expand_pack(t,r,N,cap,win,normal,rows,dst,length,status,scratch,lanes);
 if(r->error){int rc=r->error;e17bi_release(t,out);return rc;}return 0;
}
int e17bi_release(const E2Runtime*t,E17BIPreprocess*out){return out&&out->storage.allocation_count?e2_release(t,&out->storage):0;}
/* Raw catalog slots and flat capacity are explicit resource bounds, not
 * host-parsed input. The device validates every include and length. */
int e17bk_preprocess(const E2Runtime*t,const B*raw,const I*lens,const B*names,I files,I stride,I N,I cap,int win,E17BIPreprocess*out){
 if(!t||!t->alloc||!t->release||!t->copy||!t->launch||!t->sync||!raw||!lens||!names||!out||files<1||files>65||stride<1||stride>PP_FLAT_MAX||N<1||N>PP_FLAT_MAX||cap<1||cap>4000000||(win!=0&&win!=1))return 1;
 memset(out,0,sizeof*out);out->capacity=cap;E2Result*r=&out->storage;I lanes=N<8?N:8;
 B*dst=out->source=A(B,cap),*spliced=A(B,files*stride),*normal=A(B,files*stride),*flat=A(B,N),*scratch=A(B,lanes*PP_WORK_BYTES);
 I*length=out->length=A(I,1),*nl=A(I,files),*rows=A(I,N*8);U*status=out->status=A(U,1);
 RUN(ncc_bi_clear,cap,&cap,&dst,&status,&length);
 RUN(ncc_bk_normalize,files,&files,&stride,&raw,&lens,&spliced,&normal,&nl,&status);
 RUN(ncc_bk_flatten,1,&files,&stride,&N,&win,&normal,&nl,&names,&flat,&rows,&status,&scratch);
 expand_pack(t,r,N,cap,win,flat,rows,dst,length,status,scratch,lanes);
 if(r->error){int rc=r->error;e17bi_release(t,out);return rc;}return 0;
}
