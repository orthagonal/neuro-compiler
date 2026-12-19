/* Native launch scheduling only. All records, counts and validity masks are
 * opaque device addresses. Caller supplies one ordered runtime stream. */
#include "runtime.h"
#include <string.h>
#include <stdint.h>
#include <limits.h>
typedef E2I I;
static void*al(const E2Runtime*rt,E2Result*r,size_t n){
    void*p=0;
    if(r->error)return 0;
    if(!n||n>SIZE_MAX/8||r->allocation_count>=128||n*8>SIZE_MAX-r->allocated){
        r->error=1;
        return 0;
    }
    int e=rt->alloc(rt->user,&p,n*8);
    if(e||!p){
        r->error=e?e:1;
        return 0;
    }
    r->allocations[r->allocation_count++]=p;
    r->allocated+=n*8;
    return p;
}
#define P(n) ((I*)al(rt,r,(size_t)(n)))
static void run(const E2Runtime*rt,E2Result*r,const char*name,I w,I b,void**a){
    if(r->error)return;
    if(w<1||w>INT_MAX||b<1||b>65535){
        r->error=1;
        return;
    }
    r->error=rt->launch(rt->user,name,(unsigned)w,(unsigned)b,a);
    r->launches++;
}
#define RUN(name,w,b,...) do{void*aa[]={__VA_ARGS__};run(rt,r,#name,w,b,aa);}while(0)
static int finish(const E2Runtime*rt,E2Result*r){
    int e=r->error;
    if(e)release_rewrite_storage(rt,r);
    return e;
}
static int dims(I b,I c){
    return b>=1&&b<=2047&&c>=1&&c<=2047&&b*c<=2047;
}
int slice_rewrite_graphs(const E2Runtime*rt,I B,I C,const I*graph,GraphSlices*out){
    if(!rt||!out||!graph||!dims(B,C))return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I N=B*C;
    out->B=B;
    out->C=C;
    I*canon=out->canonical=P(B*197),*ok=out->canonical_ok=P(B),*roots=out->roots=P(N*5),*count=out->count=P(B),*overflow=out->overflow=P(B),*crop=out->graphs=P(N*197),*ids=out->ids=P(N*32),*valid=out->valid=P(N),*order=out->order=P(N*32),*op=P(N*32),*ref=P(N*64),*val=P(N*32),*width=P(N),*mask=P(N*32),*scratch=P(N*2048);
    out->packed=(PackedRewriteGraph){
        N,op,ref,val,width,mask};
    RUN(ncc_e9_canon,1,B,&B,&graph,&canon,&scratch,&ok);
    RUN(ncc_e9_roots,1,B,&B,&C,&canon,&ok,&roots,&count,&overflow,&scratch);
    RUN(ncc_e9_crop,C,B,&B,&C,&canon,&roots,&count,&crop,&ids,&valid,&scratch);
    RUN(ncc_e9_pack,32,N,&N,&crop,&valid,&op,&ref,&val,&width,&mask,&order);
    return finish(rt,r);
}
int materialize_rewrite_graphs(const E2Runtime*rt,I B,const I*graph,const I*valid,const GraphRewriteResult*edit,GraphBatch*out){
    if(!rt||!out||!graph||!valid||!edit||B<1||B>2047||edit->B!=B||edit->R<1||edit->R>32||!edit->op||!edit->ref||!edit->val||!edit->root||!edit->live||!edit->ok)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    out->B=B;
    I*o=out->graph=P(B*197),*ok=out->valid=P(B),*scratch=P(B*128),R=edit->R;
RUN(ncc_e9_materialize,1,B,&B,&R,&graph,&valid,(void*)&edit->op,
        (void*)&edit->ref,(void*)&edit->val,(void*)&edit->root,(void*)&edit->live,
        (void*)&edit->ok,&o,&ok,&scratch);
    return finish(rt,r);
}
int splice_rewrite_graphs(const E2Runtime*rt,const GraphSlices*c,const GraphBatch*h,GraphBatch*out){
    if(!rt||!out||!c||!h||!dims(c->B,c->C)||h->B!=c->B*c->C||!c->canonical||!c->roots||!c->ids||!h->graph||!h->valid)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=c->B,C=c->C,N=B*C;
    out->B=N;
    I*o=out->graph=P(N*197),*ok=out->valid=P(N),*scratch=P(N*2048);
    RUN(ncc_e9_splice,C,B,&B,&C,(void*)&c->canonical,(void*)&c->roots,(void*)&c->ids,(void*)&h->graph,(void*)&h->valid,&o,&ok,&scratch);
    return finish(rt,r);
}
int apply_root_rewrite(const E2Runtime*rt,I B,const I*graph,const I*valid,const I*root,const I*tid,const RootRewriteAssets*a,GraphBatch*out){
    if(!rt||!out||!graph||!valid||!root||!tid||!a||a->C<2||!a->kind||!a->literal||!a->same||!a->widths||!a->length||!a->dst||B<1||B>2047)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    out->B=B;
    I*o=out->graph=P(B*197),*ok=out->valid=P(B),*scratch=P(B*2048);
RUN(ncc_e9_root_apply,1,B,&B,(void*)&a->C,&graph,&valid,
        &root,&tid,(void*)&a->kind,(void*)&a->literal,(void*)&a->same,
        (void*)&a->widths,(void*)&a->length,(void*)&a->dst,&o,&ok,&scratch);
    return finish(rt,r);
}
int choose_rewrite_graph(const E2Runtime*rt,I B,I C,const I*graph,const I*valid,const I*candidate,const I*accepted,const I*proved,GraphSelection*out){
    if(!rt||!out||!dims(B,C)||!graph||!valid||!candidate||!accepted||!proved)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    out->B=B;
    I N=B*C,*base=P(B),*cost=P(N),*scratch=P(N*128),*o=out->graph=P(B*197),*pick=out->selected=P(B),*best=out->cost=P(B);
    RUN(ncc_e9_cost,1,B,&B,&graph,&valid,&base,&scratch);
    RUN(ncc_e9_cost,1,N,&N,&candidate,&accepted,&cost,&scratch);
    RUN(ncc_e9_choose,1,B,&B,&C,&graph,&base,&candidate,&cost,&accepted,&proved,&o,&pick,&best);
    return finish(rt,r);
}

int extract_rewrite_id_column(const E2Runtime*rt,const RewriteProposals*p,I slot,const I*valid,RewriteIDColumn*out){
    if(!rt||!p||!out||!valid||p->B<1||p->B>2047||p->R!=1||p->K<1||slot<0||slot>=p->K||!p->ids||!p->match)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=p->B,K=p->K,*ids=out->ids=P(B);
    out->B=B;
    RUN(ncc_e9_column,1,B,&B,&K,&slot,(void*)&p->ids,(void*)&p->match,&valid,&ids);
    return finish(rt,r);
}
