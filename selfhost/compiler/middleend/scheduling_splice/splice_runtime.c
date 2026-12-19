#include "runtime.h"
#include <string.h>
#include <limits.h>
static int reserve(const E2Runtime*r,MachineCodeSplice*s,void**p,size_t bytes){int rc=r->alloc(r->user,p,bytes);if(!rc&&*p)s->owned[s->n++]=*p;else if(!rc)rc=1;return rc;}
int e10_splice_release(const E2Runtime*r,MachineCodeSplice*s){int rc=r->sync(r->user);while(s->n){int x=r->release(r->user,s->owned[--s->n]);if(!rc)rc=x;}return rc;}
int e10_splice(const E2Runtime*r,const E2Machine*m,int C,const unsigned*e,const MachineGraphCode*o,MachineCodeSplice*s){if(!r||!m||!e||!o||!s||!o->length||!o->bytes||!r->alloc||!r->release||!r->sync||!r->launch)return 1;E2I B=m->B,F=m->F,M=m->M,TEXT=m->TEXT;if(B<1||B>512||F<1||F>4096||B*F>4096||M<1||M>1000000||TEXT<1||TEXT>64000000||B*TEXT>INT_MAX||B*M>INT_MAX||C<2||C>128)return 1;memset(s,0,sizeof *s);s->machine=*m;E2Machine*z=&s->machine;int rc=0;
#define ALLOC(field,size) do{rc=reserve(r,s,(void**)&field,size);if(rc)goto fail;}while(0)
 ALLOC(z->fn_size,(size_t)B*F*8);ALLOC(z->fn_offsets,(size_t)B*(F+1)*8);ALLOC(z->text,(size_t)B*TEXT);ALLOC(z->relocations,(size_t)B*M*32);ALLOC(s->used,(size_t)B*F*4);
#define RUN(name,n,...) do{void*a[]={__VA_ARGS__};rc=r->launch(r->user,#name,(unsigned)(n),1,a);if(rc)goto fail;}while(0)
 RUN(ncc_e10_pick,B*F,&B,&F,&M,&TEXT,&C,(void*)&m->fn_offsets,(void*)&m->fn_size,(void*)&m->rel_prefix,(void*)&m->relocations,(void*)&m->status,(void*)&m->valid,&e,(void*)&o->length,&z->fn_size,&s->used);
 RUN(ncc_e10_bases,B*(F+1),&B,&F,&z->fn_size,&z->fn_offsets);
 RUN(ncc_e10_text,B*TEXT,&B,&F,&TEXT,&C,(void*)&m->fn_offsets,&z->fn_offsets,&z->fn_size,&s->used,(void*)&m->text,(void*)&o->bytes,&z->text);
 RUN(ncc_e10_rela,B*M,&B,&F,&M,(void*)&m->fn_offsets,&z->fn_offsets,(void*)&m->rel_prefix,(void*)&m->relocations,(void*)&m->status,(void*)&m->valid,&z->relocations);
 return 0;
fail:e10_splice_release(r,s);return rc;
}
