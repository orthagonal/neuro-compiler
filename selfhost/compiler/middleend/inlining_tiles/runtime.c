#include "runtime.h"
#include "compiler/middleend/core_4/runtime.h"
int e17bn_machine_run(const E2Runtime*,const E2SSA*,const E2Result*,const E2MachineSymbols*,E2I,E2I,E2I,int,E2Machine*,const BackendOptimizationAssets*,E2I*);
#include <limits.h>
#include <stdint.h>
#include <string.h>
typedef E2I I;
int clear_inline_tile_workspace(const E2Runtime*rt,I Q,InlineTileWorkspace*i){
    if(!rt||!rt->launch||!i||!i->length||Q<1||Q>INT_MAX)return 1;
    void*a[]={&Q,&i->length};
    return rt->launch(rt->user,"ncc_e12_zero",(unsigned)Q,1,a);
}
int scatter_inline_tiles(const E2Runtime*rt,I Q,int C,int G,const unsigned*elig,const I*slot,const MachineGraphCode*r,InlineTileWorkspace*i){
    if(!rt||!rt->launch||!r||!i||!i->length||!i->code||!r->length||!r->bytes||!elig||!slot||Q<1||Q>INT_MAX||C<3||C>32||G<1||G>512)return 1;
    void*a[]={&Q,&C,&G,&elig,&slot,(void*)&r->bytes,(void*)&r->length,&i->length,&i->code};
    return rt->launch(rt->user,"ncc_e12_scatter",(unsigned)G,1,a);
}
typedef struct {const E2Runtime *rt;
    const E2SSA*s;
    const E2Result*r;
    const RegionalCandidates*c;
    InlineTileWorkspace*i;
    I N,M,Q;
    I *first,*last,*targeted,*winner,*changed;
    unsigned char*body;
    int hit;
}
Hook;
static int al(void*u,void**p,size_t n){
    Hook*h=u;
    return h->rt->alloc(h->rt->user,p,n);
}
static int fr(void*u,void*p){
    Hook*h=u;
    return h->rt->release(h->rt->user,p);
}
static int cp(void*u,void*d,const void*s,size_t n){
    Hook*h=u;
    return h->rt->copy(h->rt->user,d,s,n);
}
static int sy(void*u){
    Hook*h=u;
    return h->rt->sync(h->rt->user);
}
static int go(void*u,const char*name,unsigned n,unsigned b,void**a){
    Hook*x=u;
    const E2Runtime*t=x->rt;
    int rc=t->launch(t->user,name,n,b,a);
    if(rc||strcmp(name,"ncc_e2_encode_rows"))return rc;
    if(x->hit++||b!=1)return 1;
 /* Exact argument mapping from unchanged E2 encode.c/pipeline.c. */
    I M=*(I*)a[0],N=*(I*)a[2],S=x->s->C,H=x->r->H,F=x->r->F,Q=x->Q;
    int C=x->c->C;
    if(M!=x->M||N!=x->N)return 1;
#define RUN(nm,num,...) do{if(!rc){void*args[]={__VA_ARGS__};rc=t->launch(t->user,#nm,(unsigned)(num),1,args);}}while(0)
    if(x->changed)RUN(ncc_bn_mask_region,Q,&Q,&F,(void*)&x->c->meta,&x->changed,&x->i->length);
    RUN(ncc_e12_init,S>M?S:M,&S,&M,&x->first,&x->last,&x->targeted,&x->winner);
    RUN(ncc_e12_map,M,&S,&M,&N,&H,a[3],(void*)&x->r->phys_count,a[4],(void*)&x->r->phys_headers,a[13],a[8],&x->first,&x->last,&x->targeted);
RUN(ncc_e12_propose,Q,&S,&M,&N,&H,&F,&C,a[3],(void*)&x->r->phys_count,
        a[4],(void*)&x->r->phys_headers,a[11],a[12],a[13],a[14],
        &x->targeted,a[8],&x->first,&x->last,(void*)&x->s->rows,
        (void*)&x->r->home,(void*)&x->r->record,(void*)&x->r->owner,
        (void*)&x->r->bank,(void*)&x->r->width,(void*)&x->r->frame,
        (void*)&x->r->saved,(void*)&x->c->op,(void*)&x->c->count,
        (void*)&x->c->ids,(void*)&x->c->leaf,(void*)&x->c->reason,
        (void*)&x->c->meta,(void*)&x->c->keep,&x->i->length,&x->i->code,
        &x->i->proposal,&x->body);
    RUN(ncc_e12_vote,Q,&Q,&x->i->proposal,&x->winner);
    RUN(ncc_e12_apply,Q,&Q,&C,&x->i->proposal,&x->winner,&x->body,a[11],a[12],a[9],a[10],&x->i->chosen);
#undef RUN
    return rc;
}
int e12_machine_run_post(const E2Runtime*t,const E2SSA*s,
    const E2Result*r,const E2MachineSymbols*sm,I N,I M,I TEXT,
    int rounds,const RegionalCandidates*c,InlineTileWorkspace*i,E2Machine*out,
    const BackendOptimizationAssets*asset){
    if(!t||!t->alloc||!t->release||!t->copy||!t->launch||!t->sync||!s||!r||!c||!i||!out||s->B!=1||r->B!=1||s->C<1||s->C>1000000||M<1||M>2000000||c->C<3||c->C>32||!i->length||!i->code||!i->proposal||!i->chosen||!c->op||!c->count||!c->ids||!c->leaf||!c->reason||!c->meta||!c->keep)return 1;
    I Q=3*s->C;
    if(Q*(64*c->C+32)>128000000)return 1;
    Hook h={.rt=t,.s=s,.r=r,.c=c,.i=i,.N=N,.M=M,.Q=Q};
    int rc=0;
    void**p[]={ (void**)&h.first,(void**)&h.last,(void**)&h.targeted,(void**)&h.winner,(void**)&h.body};
    size_t sizes[]={s->C*8,s->C*8,M*8,M*8,(size_t)Q*(64*c->C+32)};
    for(int j=0;j<5&&!rc;j++)rc=t->alloc(t->user,p[j],sizes[j]);
    if(!rc&&asset&&asset->recovery&&asset->recovery->epilogue)rc=t->alloc(t->user,(void**)&h.changed,(size_t)r->F*8);
    E2Runtime hook={&h,al,fr,cp,go,sy};
    if(!rc)rc=e17bn_machine_run(&hook,s,r,sm,N,M,TEXT,rounds,out,asset,h.changed);
    int e=t->sync(t->user);
    if(!rc)rc=e;
    for(int j=0;j<5;j++)if(*p[j]){
        e=t->release(t->user,*p[j]);
        if(!rc)rc=e;
    }
    if(h.changed){
        e=t->release(t->user,h.changed);
        if(!rc)rc=e;
    }
 /* Result allocations are from the underlying runtime; release with it. */
    return rc;
}

int e12_machine_run(const E2Runtime*t,const E2SSA*s,const E2Result*r,
    const E2MachineSymbols*sm,I N,I M,I TEXT,int rounds,const RegionalCandidates*c,
    InlineTileWorkspace*i,E2Machine*out){
    return e12_machine_run_post(t,s,r,sm,N,M,TEXT,rounds,c,i,out,NULL);
}
