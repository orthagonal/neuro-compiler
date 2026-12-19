#include "runtime.h"
#include <stdint.h>
#include <string.h>
typedef E2I I;
static void *take(const E2Runtime*rt,E2Result*r,size_t n,size_t s){
    void*p=0;
    if(r->error)return 0;
    if(!n||n>SIZE_MAX/s||r->allocation_count>=128){
        r->error=1;
        return 0;
    }
    int e=rt->alloc(rt->user,&p,n*s);
    if(e||!p){
        r->error=e?e:1;
        return 0;
    }
    r->allocations[r->allocation_count++]=p;
    return p;
}
static int done(const E2Runtime*rt,E2Result*r,int rc){
    int e=release_rewrite_storage(rt,r);
    return rc?rc:e;
}
static int choose(const E2Runtime*rt,I B,I C,I*g,const I*valid,const GraphBatch*h){
    E2Result tmp={0};
    I*proved=take(rt,&tmp,B*C,8);
    void*scratch=take(rt,&tmp,B*C*64*25,8);
    int*bdd=take(rt,&tmp,B*C*(3*4096+8192+4*8192+5*256+2*32*64+3*64),4);
    int rc=tmp.error;
    GraphSelection choice={0};
    if(!rc){
        void*a[]={&B,&C,&g,(void*)&valid,(void*)&h->graph,(void*)&h->valid,&proved,&scratch,&bdd};
        rc=rt->launch(rt->user,"ncc_bp_proof",(unsigned)C,(unsigned)B,a);
    }
    if(!rc)rc=choose_rewrite_graph(rt,B,C,g,valid,h->graph,h->valid,proved,&choice);
    if(!rc)rc=rt->copy(rt->user,g,choice.graph,(size_t)B*197*8);
    rc=done(rt,&choice.storage,rc);
    return done(rt,&tmp,rc);
}
static int pack(const E2Runtime*rt,E2Result*r,I B,const I*g,const I*valid,PackedRewriteGraph*p,I**order){
    I*o=take(rt,r,B*32,8),*rf=take(rt,r,B*64,8),*v=take(rt,r,B*32,8),*w=take(rt,r,B,8),*m=take(rt,r,B*32,8),*ord=take(rt,r,B*32,8);
    *p=(PackedRewriteGraph){
        B,o,rf,v,w,m};
    *order=ord;
    if(r->error)return r->error;
    void*a[]={&B,(void*)&g,(void*)&valid,&o,&rf,&v,&w,&m,&ord};
    return rt->launch(rt->user,"ncc_e9_pack",32,(unsigned)B,a);
}
static int rooted(const E2Runtime*rt,I B,I*g,const I*valid,const GraphRewriteAssets*a){
    E2Result tmp={0};
    PackedRewriteGraph p={0};
    I*order=0,*root=take(rt,&tmp,B,8),*id=take(rt,&tmp,B,8);
    RewriteProposals pr={0};
    GraphBatch h={0};
    int rc=tmp.error;
    I K=8;
    if(!rc)rc=pack(rt,&tmp,B,g,valid,&p,&order);
    if(!rc)rc=propose_root_rewrites(rt,&p,&a->root,&a->root_net,K,0,&pr);
    if(!rc){
        void*aa[]={&B,&K,(void*)&valid,&pr.ids,&pr.match,&root,&id};
        rc=rt->launch(rt->user,"ncc_bp_root_pick",(unsigned)B,1,aa);
    }
    if(!rc)rc=apply_root_rewrite(rt,B,g,valid,root,id,&a->dest,&h);
    if(!rc)rc=choose(rt,B,1,g,valid,&h);
    rc=done(rt,&h.storage,rc);
    rc=done(rt,&pr.storage,rc);
    return done(rt,&tmp,rc);
}
static int regional(const E2Runtime*rt,const PackedRewriteGraph*p,const I*g,
    const I*valid,const I*order,const RegionRewriteBank*t,const RewriteClassifier*m,GraphBatch*h){
    I B=p->B,K=8,R=32;
    E2Result tmp={0};
    I*id=take(rt,&tmp,B,8);
    RewriteProposals pr={0};
    GraphRewriteResult edit={0};
    int rc=tmp.error;
    if(!rc)rc=propose_region_rewrites(rt,p,t,m,K,0,&pr);
    if(!rc){
        void*a[]={&B,&K,(void*)&valid,&pr.ids,&pr.match,&id};
        rc=rt->launch(rt->user,"ncc_bp_region_pick",(unsigned)B,1,a);
    }
    if(!rc)rc=apply_region_rewrites(rt,p,t,id,R,order,&edit);
    if(!rc)rc=materialize_rewrite_graphs(rt,B,g,valid,&edit,h);
    rc=done(rt,&edit.storage,rc);
    rc=done(rt,&pr.storage,rc);
    return done(rt,&tmp,rc);
}
static int full(const E2Runtime*rt,I B,I*g,const I*valid,const GraphRewriteAssets*a){
    E2Result tmp={0};
    PackedRewriteGraph p={0};
    I*order=0;
    GraphBatch h={0};
    int rc=pack(rt,&tmp,B,g,valid,&p,&order);
    if(!rc)rc=regional(rt,&p,g,valid,order,&a->full,&a->full_net,&h);
    if(!rc)rc=choose(rt,B,1,g,valid,&h);
    rc=done(rt,&h.storage,rc);
    return done(rt,&tmp,rc);
}
static int sliced(const E2Runtime*rt,I B,I*g,const I*valid,const GraphRewriteAssets*a){
    I C=64;
    GraphSlices crop={0};
    GraphBatch h={0},spliced={0};
    int rc=slice_rewrite_graphs(rt,B,C,g,&crop);
    if(!rc)rc=regional(rt,&crop.packed,crop.graphs,crop.valid,crop.order,&a->slice,&a->slice_net,&h);
    if(!rc)rc=splice_rewrite_graphs(rt,&crop,&h,&spliced);
    if(!rc)rc=choose(rt,B,C,g,valid,&spliced);
    rc=done(rt,&spliced.storage,rc);
    rc=done(rt,&h.storage,rc);
    return done(rt,&crop.storage,rc);
}
int rewrite_bounded_graphs(const E2Runtime*rt,I B,I*g,const I*valid,const GraphRewriteAssets*a){
    if(!rt||!a||!g||!valid||B<1||B>512)return 1;
    int rc=0;
    for(I j=0;j<B&&!rc;j+=4){
        I nb=B-j<4?B-j:4;
        rc=rooted(rt,nb,g+j*197,valid+j,a);
        if(!rc)rc=full(rt,nb,g+j*197,valid+j,a);
        if(!rc)rc=sliced(rt,nb,g+j*197,valid+j,a);
    }
    return rc;
}
int optimize_packed_machine_graph_for_target(const E2Runtime*rt,const E2Runtime*r19,
    const PackedMachineGraph*in,const unsigned*eligible,const GraphRewriteAssets*a,
    MachineGraphCode*out,int win64){
    if(!rt||!r19||!in||!eligible||!a||!out||in->B<1||in->B>512||in->C<2||in->C>32)return 1;
    int B=in->B,C=in->C,rc=win64?e10_optimize_win64(r19,in,out):e10_optimize(r19,in,out);
    if(rc)return rc;
    E2Result tmp={0};
    size_t N=(size_t)B*C;
    PackedMachineGraph alt={B,C,take(rt,&tmp,N,4),take(rt,&tmp,N,4),take(rt,&tmp,N,8),take(rt,&tmp,N*2,4),take(rt,&tmp,B,4)};
    MachineGraphCode res={take(rt,&tmp,N*64,1),take(rt,&tmp,B,4),take(rt,&tmp,B,4),take(rt,&tmp,B,4),0,0};
    I*g=take(rt,&tmp,(size_t)B*197,8),*valid=take(rt,&tmp,B,8),*original=take(rt,&tmp,(size_t)B*197,8);
    rc=tmp.error;
#define COPY(x,y,n) if(!rc)rc=rt->copy(rt->user,x,y,n)
    COPY(alt.op,in->op,N*4);
    COPY(alt.width,in->width,N*4);
    COPY(alt.value,in->value,N*8);
    COPY(alt.refs,in->refs,N*8);
    COPY(alt.count,in->count,(size_t)B*4);
    if(!rc){
        void*aa[]={&B,&C,(void*)&in->op,(void*)&in->width,(void*)&in->value,(void*)&in->refs,(void*)&in->count,(void*)&eligible,&g,&valid};
        rc=rt->launch(rt->user,"ncc_bp_pack",(unsigned)B,1,aa);
    }
    COPY(original,g,(size_t)B*197*8);
/* Fixed-capacity tiles. No graph counts, match bits or proof results are read
 * by the host. Use all three original models; one bounded candidate per site. */
    if(!rc)rc=rewrite_bounded_graphs(rt,B,g,valid,a);
    if(!rc){
        void*aa[]={&B,&original,&g,&valid};
        rc=rt->launch(rt->user,"ncc_bp_changed",(unsigned)B,1,aa);
    }
    if(!rc){
        void*aa[]={&B,&C,&g,&valid,&alt.op,&alt.width,&alt.value,&alt.refs,&alt.count};
        rc=rt->launch(rt->user,"ncc_bp_unpack",(unsigned)B,1,aa);
    }
    if(!rc)rc=win64?e10_optimize_win64(r19,&alt,&res):e10_optimize(r19,&alt,&res);
    if(!rc){
        void*aa[]={&B,&C,&out->length,&res.length,&res.bytes,&out->bytes};
        rc=rt->launch(rt->user,"ncc_bp_bytes",(unsigned)(N*64),1,aa);
    }
    if(!rc){
        void*aa[]={&B,&C,&out->length,&out->recipe,&out->kind,&res.length,&res.recipe,&res.kind};
        rc=rt->launch(rt->user,"ncc_bp_lengths",(unsigned)B,1,aa);
    }
    return done(rt,&tmp,rc);
#undef COPY
}

int optimize_packed_machine_graph(const E2Runtime*rt,const E2Runtime*r19,const PackedMachineGraph*in,const unsigned*eligible,const GraphRewriteAssets*a,MachineGraphCode*out){
    return optimize_packed_machine_graph_for_target(rt,r19,in,eligible,a,out,0);
}

#include "runtime/gpu/k5_queue_recovery/integrate.inc"
