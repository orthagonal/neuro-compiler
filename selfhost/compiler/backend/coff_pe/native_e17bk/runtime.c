#include "compiler/backend/coff_pe/native_e17bh/runtime.h"
#include <stdint.h>
#include <string.h>
typedef E2I I;typedef unsigned U;typedef unsigned char B;
static void *take(const E2Runtime*t,E2Object*o,size_t n,size_t w){void*p=0;E2Result*r=&o->storage;if(r->error)return 0;if(!n)n=1;if(n>SIZE_MAX/w||n*w>SIZE_MAX-r->allocated||r->allocation_count>=128){r->error=1;return 0;}int rc=t->alloc(t->user,&p,n*w);if(rc||!p){r->error=rc?rc:1;return 0;}r->allocations[r->allocation_count++]=p;r->allocated+=n*w;return p;}
#define A(T,n) ((T*)take(t,o,(size_t)(n),sizeof(T)))
#define RUN(name,n,b,...) do{void*a[]={__VA_ARGS__};if(!o->storage.error){o->storage.error=t->launch(t->user,#name,(unsigned)(n),(unsigned)(b),a);o->storage.launches++;}}while(0)
static I max(I a,I b){return a>b?a:b;}
int e17bk_elf_link(const E2Runtime*t,const E2Compilation*c,I bn,const B*entry,I en,E2Object*o){
 if(!t||!t->alloc||!t->release||!t->copy||!t->launch||!t->sync||!c||!o||!entry||en<1||en>255||bn<1||bn>8)return 1;
 I C=0;for(I b=0;b<bn;b++){const E2Object*x=&c[b].object;if(c[b].completed!=5||x->B!=1||!x->bytes||!x->count||!x->valid||!x->status||x->capacity<64||x->capacity>4000000)return 1;C=max(C,x->capacity);}
 I cap=bn*(C+64*4096)+16384,R=C/24;memset(o,0,sizeof*o);o->B=1;o->capacity=cap;
 B*input=A(B,bn*C),*iv=A(B,bn),*file=o->bytes=A(B,cap),*valid=o->valid=A(B,1);I*ic=A(I,bn),*sec=A(I,bn*64*8),*meta=A(I,bn*7),*layout=o->sections=A(I,4),*count=o->count=A(I,1),*patch=A(I,bn*R*3);U*ist=A(U,bn),*status=o->status=A(U,1),*claims=A(U,cap);
 for(I b=0;b<bn&&!o->storage.error;b++){const E2Object*x=&c[b].object;int rc=t->copy(t->user,input+b*C,x->bytes,(size_t)x->capacity);if(!rc)rc=t->copy(t->user,ic+b,x->count,8);if(!rc)rc=t->copy(t->user,iv+b,x->valid,1);if(!rc)rc=t->copy(t->user,ist+b,x->status,4);o->storage.error=rc;}
 RUN(ncc_bh_init,cap,1,&cap,&count,&valid,&status,&file,&claims);
 RUN(ncc_bk_elf_parse,bn,1,&bn,&C,&R,&input,&ic,&ist,&iv,&sec,&meta,&status);
 RUN(ncc_bk_elf_symbols,R,bn,&bn,&C,&input,&sec,&meta,&status);
 RUN(ncc_bk_elf_layout,1,1,&bn,&cap,&sec,&meta,&layout,&status);
 RUN(ncc_bk_elf_copy,C,bn,&C,&input,&sec,&meta,&status,&file);
 RUN(ncc_bk_elf_reloc,R,bn,&bn,&C,&R,&input,&sec,&meta,&status,&claims,&patch);
 RUN(ncc_bh_patch,R,bn,&R,&patch,&status,&file);
 RUN(ncc_bk_elf_header,1,1,&bn,&C,&en,&entry,&input,&sec,&meta,&layout,&status,&file);
 RUN(ncc_bh_finish,1,1,&status,&layout,&count,&valid);
 if(o->storage.error){int rc=o->storage.error;e2_object_release(t,o);return rc;}return 0;
}
