#include "compiler/backend/coff_pe/native_e17bg/runtime.h"
#include <stdint.h>
#include <string.h>
typedef E2I I;typedef unsigned U;typedef unsigned char B;
static void *take(const E2Runtime*t,E2Object*o,size_t n,size_t w){void*p=0;E2Result*r=&o->storage;if(r->error)return 0;if(!n)n=1;if(n>SIZE_MAX/w||n*w>SIZE_MAX-r->allocated||r->allocation_count>=128){r->error=1;return 0;}int rc=t->alloc(t->user,&p,n*w);if(rc||!p){r->error=rc?rc:1;return 0;}r->allocations[r->allocation_count++]=p;r->allocated+=n*w;return p;}
#define A(T,n) ((T*)take(t,o,(size_t)(n),sizeof(T)))
#define RUN(name,n,b,...) do{void*a[]={__VA_ARGS__};if(!o->storage.error){o->storage.error=t->launch(t->user,#name,(unsigned)(n),(unsigned)(b),a);o->storage.launches++;}}while(0)
static I max(I a,I b){return a>b?a:b;}
int e17bk_pe_link(const E2Runtime*t,const E2Compilation*c,I bn,const B*entry,I en,I ni,const B*catalog,E2Object*o){if(!t||!t->alloc||!t->release||!t->copy||!t->launch||!t->sync||!c||!o||!entry||en<1||en>255||bn<1||bn>8||ni<1||ni>32||!catalog)return 1;I C=0,S=0,R=1,P=0;for(I b=0;b<bn;b++){const E2Object*x=&c[b].object;if(c[b].completed!=5||x->B!=1||!x->bytes||!x->count||!x->valid||!x->status||x->capacity<184||x->capacity>4000000||c[b].symbols.S<1||c[b].symbols.S>65532||c[b].machine.M<1||c[b].machine.M>65535||c[b].symbols.NR<0||c[b].symbols.NR>65535||c[b].machine.F<1||c[b].machine.F>21845)return 1;C=max(C,x->capacity);S=max(S,c[b].symbols.S+3);R=max(R,max(c[b].machine.M,max(c[b].symbols.NR,3*c[b].machine.F)));P+=c[b].machine.F;}
 I cap=bn*(C+4*8192)+65536;memset(o,0,sizeof*o);o->B=1;o->capacity=cap;
 B*input=A(B,bn*C),*iv=A(B,bn),*file=o->bytes=A(B,cap),*valid=o->valid=A(B,1),*scratch=A(B,P*12);I*ic=A(I,bn),*obj=A(I,bn*4),*sec=A(I,bn*24),*g=A(I,25),*imp=A(I,ni*7),*dll=A(I,ni*5),*imeta=A(I,3),*layout=o->sections=A(I,4),*count=o->count=A(I,1),*patch=A(I,bn*4*R*3);U*ist=A(U,bn),*status=o->status=A(U,1),*claims=A(U,cap);
 for(I b=0;b<bn&&!o->storage.error;b++){const E2Object*x=&c[b].object;int rc=t->copy(t->user,input+b*C,x->bytes,(size_t)x->capacity);if(!rc)rc=t->copy(t->user,ic+b,x->count,8);if(!rc)rc=t->copy(t->user,iv+b,x->valid,1);if(!rc)rc=t->copy(t->user,ist+b,x->status,4);o->storage.error=rc;}
 RUN(ncc_bg_init,cap,1,&cap,&count,&valid,&status,&file,&claims);
 RUN(ncc_bg_parse,bn,1,&bn,&C,&S,&R,&input,&ic,&ist,&iv,&obj,&sec,&status);
 RUN(ncc_bg_symbols,S,bn,&bn,&C,&S,&input,&obj,&sec,&status);
 RUN(ncc_bg_groups,4,1,&bn,&sec,&g,&status);
 RUN(ncc_bk_pe_import_use,ni,1,&bn,&C,&ni,&catalog,&input,&obj,&sec,&imp,&status);
 RUN(ncc_bk_pe_import_plan,1,1,&ni,&catalog,&imp,&dll,&imeta,&g,&status);
 RUN(ncc_bk_pe_layout,1,1,&cap,&g,&layout,&status);
 RUN(ncc_bg_copy,C,bn,&C,&input,&sec,&g,&status,&file);
 RUN(ncc_bk_pe_import_write,ni,1,&ni,&catalog,&imp,&dll,&imeta,&g,&status,&file);
 RUN(ncc_bk_pe_reloc,R,bn*4,&bn,&C,&R,&input,&obj,&sec,&g,&ni,&catalog,&imp,&status,&claims,&patch);
 RUN(ncc_bg_patch,R,bn*4,&R,&patch,&status,&file);
 RUN(ncc_bg_pdata,P,1,&P,&g,&file,&status,&scratch);
 RUN(ncc_bg_pdata_copy,P*12,1,&P,&g,&status,&scratch,&file);
 RUN(ncc_bk_pe_header,1,1,&bn,&C,&en,&entry,&input,&obj,&sec,&g,&layout,&imeta,&status,&file);
 RUN(ncc_bg_finish,1,1,&status,&layout,&count,&valid);
 if(o->storage.error){int rc=o->storage.error;e2_object_release(t,o);return rc;}return 0;
}
