/* C17 device launch scheduling; no host tensor reads or CPU fallback. */
#include "runtime.h"
#include <stdint.h>
#include <limits.h>
#include <string.h>
typedef E2I I;
static void *alloc(const E2Runtime*rt,E2Result*r,size_t n,size_t s){
    void*p=0;
    if(r->error)return 0;
    if(!n)n=1;
    if(n>SIZE_MAX/s||r->allocation_count>=128||n*s>SIZE_MAX-r->allocated){
        r->error=1;
        return 0;
    }
    int rc=rt->alloc(rt->user,&p,n*s);
    if(rc||!p){
        r->error=rc?rc:1;
        return 0;
    }
    r->allocated+=n*s;
    r->allocations[r->allocation_count++]=p;
    return p;
}
#define P(T,n) ((T*)alloc(rt,r,(size_t)(n),sizeof(T)))
static void launch(const E2Runtime*rt,E2Result*r,const char*name,I n,I b,void**a){
    if(r->error||!n)return;
    if(n<0||n>INT_MAX||b<1||b>65535){
        r->error=1;
        return;
    }
    r->error=rt->launch(rt->user,name,(unsigned)n,(unsigned)b,a);
    r->launches++;
}
#define RUN(name,n,b,...) do{void*aa[]={__VA_ARGS__};launch(rt,r,#name,n,b,aa);}while(0)
static void copy(const E2Runtime*rt,E2Result*r,void*d,const void*s,size_t n){
    if(!r->error&&n)r->error=rt->copy(rt->user,d,s,n);
}
static void fill(const E2Runtime*rt,E2Result*r,I b,I N,I val,I*out){
    RUN(ncc_e2_fill,N,b,&N,&val,&out);
}
int release_rewrite_storage(const E2Runtime*rt,E2Result*r){
    if(!rt||!r)return 1;
    int err=rt->sync(rt->user);
    while(r->allocation_count){
        int rc=rt->release(rt->user,r->allocations[--r->allocation_count]);
        if(!err)err=rc;
    }
    memset(r,0,sizeof*r);
    return err;
}
static int end(const E2Runtime*rt,E2Result*r){
    int e=r->error;
    if(e)release_rewrite_storage(rt,r);
    return e;
}
static int graph_ok(const PackedRewriteGraph*g){
    return g&&g->B>=1&&g->B<=2047&&g->op&&g->ref&&g->val&&g->width&&g->out;
}
static int model_ok(const RewriteClassifier*m,I n,I h,I C){
    return m&&m->input==n&&m->hidden==h&&m->hidden2==128&&m->classes>0&&m->classes<=C&&m->w0&&m->b0&&m->nw&&m->nb&&m->w1&&m->b1&&m->w2&&m->b2;
}
static void dense(const E2Runtime*rt,E2Result*r,I R,I N,I M,const float*x,const float*w,const float*b,float*y){
    RUN(ncc_e8_dense,M,R,&R,&N,&M,&x,&w,&b,&y);
}
static void gelu(const E2Runtime*rt,E2Result*r,I R,I N,float*x,float*y){
    RUN(ncc_e8_gelu,N,R,&R,&N,&x,&y);
}
static void top(const E2Runtime*rt,E2Result*r,I R,I N,I K,const float*x,I*ids){
    RUN(ncc_e8_top,N,R,&R,&N,&K,&x,&ids);
}
static void classifier(const E2Runtime*rt,E2Result*r,I R,const RewriteClassifier*m,const float*x,float*y){
    I N=m->input,H=m->hidden,H2=m->hidden2,C=m->classes;
    float*a=P(float,R*H),*b=P(float,R*H),*d=P(float,R*H2),*e=P(float,R*H2);
    const float*nw=m->nw,*nb=m->nb;
    dense(rt,r,R,N,H,x,m->w0,m->b0,a);
    RUN(ncc_e8_norm,H,R,&R,&H,&a,&nw,&nb,&b);
    gelu(rt,r,R,H,b,a);
    dense(rt,r,R,H,H2,a,m->w1,m->b1,d);
    gelu(rt,r,R,H2,d,e);
    dense(rt,r,R,H2,C,e,m->w2,m->b2,y);
}
int propose_root_rewrites(const E2Runtime*rt,const PackedRewriteGraph*g,const RootRewriteBank*t,const RewriteClassifier*m,I K,int lookup,RewriteProposals*out){
    if(!rt||!out||!graph_ok(g)||!t||t->C<2||!t->kind||!t->literal||!t->same||!t->widths||(lookup?(!t->bucket||t->K<1||t->K>t->C):(!model_ok(m,3350,128,t->C)||K<1||K>m->classes)))return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=g->B,C=t->C,R=B*32;
    if(lookup)K=t->K;
    out->B=B;
    out->R=32;
    out->K=K;
    I*ids=out->ids=P(I,R*K),*ok=out->match=P(I,R*K),*uid=P(I,R*31),*uv=P(I,R*31),*uk=P(I,R*31),*vv=P(I,R*31);
    const I*op=g->op,*ref=g->ref,*val=g->val,*w=g->width,*o=g->out,*tk=t->kind,*tv=t->literal,*ts=t->same,*tw=t->widths,*bucket=t->bucket;
    RUN(ncc_e8_unfold,992,B,&op,&ref,&val,&uid,&uv,&uk,&vv);
    if(lookup){
        RUN(ncc_e8_root_bucket,32*K,B,&K,&op,&bucket,&ids);
    }else{
        float*f=P(float,R*3350),*logits=out->logits=P(float,R*m->classes);
        RUN(ncc_e8_root_features,32*3350,B,&uid,&uv,&uk,&vv,&w,&o,&f);
        classifier(rt,r,R,m,f,logits);
        top(rt,r,R,m->classes,K,logits,ids);
    }
    RUN(ncc_e8_root_match,32*K,B,&K,&C,&uid,&uv,&uk,&vv,&w,&ids,&tk,&tv,&ts,&tw,&ok);
    return end(rt,r);
}
static int region_ok(const RegionRewriteBank*t){
    return t&&t->C>=2&&t->op&&t->ref&&t->fixed&&t->val&&t->out&&t->widths;
}
static void region_match(const E2Runtime*rt,E2Result*r,const PackedRewriteGraph*g,const RegionRewriteBank*t,I K,const I*id,I*ok){
    I C=t->C,B=g->B;
    const I*op=g->op,*ref=g->ref,*val=g->val,*w=g->width,*o=g->out,*to=t->op,*tr=t->ref,*tf=t->fixed,*tv=t->val,*tu=t->out,*tw=t->widths;
    RUN(ncc_e8_region_match,K,B,&K,&C,&op,&ref,&val,&w,&o,&id,&to,&tr,&tf,&tv,&tu,&tw,&ok);
}
int propose_region_rewrites(const E2Runtime*rt,const PackedRewriteGraph*g,const RegionRewriteBank*t,const RewriteClassifier*m,I K,int lookup,RewriteProposals*out){
    if(!rt||!out||!graph_ok(g)||!region_ok(t)||(lookup?(!t->keys||!t->index_ids||!t->hash_weights||t->K<1||t->K>=t->C):(!model_ok(m,4513,192,t->C)||K<1||K>m->classes)))return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=g->B;
    if(lookup)K=t->K;
    out->B=B;
    out->R=1;
    out->K=K;
    I*ids=out->ids=P(I,B*K),*ok=out->match=P(I,B*K);
    const I*op=g->op,*ref=g->ref,*val=g->val,*w=g->width,*o=g->out;
    if(lookup){
        I*h=P(I,B),C=t->C-1;
        const I*weights=t->hash_weights,*keys=t->keys,*ix=t->index_ids;
        RUN(ncc_e8_fingerprint,1,B,&op,&ref,&o,&weights,&h);
        RUN(ncc_e8_index,K,B,&C,&K,&keys,&ix,&h,&ids);
    }else{
        float*f=P(float,B*4513),*logits=out->logits=P(float,B*m->classes);
        RUN(ncc_e8_region_features,4513,B,&op,&ref,&val,&w,&o,&f);
        classifier(rt,r,B,m,f,logits);
        top(rt,r,B,m->classes,K,logits,ids);
    }
    region_match(rt,r,g,t,K,ids,ok);
    return end(rt,r);
}
int apply_region_rewrites(const E2Runtime*rt,const PackedRewriteGraph*g,const RegionRewriteBank*t,const I*id,I R,const I*order,GraphRewriteResult*out){
    if(!rt||!out||!graph_ok(g)||!region_ok(t)||!id||!order||R<1||R>32||!t->act||!t->alias||!t->newop||!t->newref||!t->nu||!t->nr||!t->lv)return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=g->B,C=t->C;
    out->B=B;
    out->R=R;
I*safe=P(I,B),*match=P(I,B),*rep=P(I,B*32),*rep2=P(I,
        B*32),*cv=P(I,B*32),*use=P(I,B*32),*acts=P(I,B*32),*valid=P(I,
        B*32),*keep=P(I,B*64),*reach=P(I,B*4096),*reach2=P(I,B*4096),*ao=out->op=P(I,
        B*64),*ar=out->ref=P(I,B*128),*av=out->val=P(I,B*64),*root=out->root=P(I,
        B*R),*live=out->live=P(I,B*64),*ok=out->ok=P(I,B);
    const I*op=g->op,*ref=g->ref,*val=g->val,*w=g->width,*act=t->act,*alias=t->alias,*no=t->newop,*nr=t->newref,*nu=t->nu,*cr=t->nr,*lv=t->lv;
    region_match(rt,r,g,t,1,id,match);
    RUN(ncc_e8_safe_id,1,B,&C,&id,&match,&safe);
    RUN(ncc_e8_edit_prepare,32,B,&op,&val,&w,&safe,&act,&alias,&no,&nr,&nu,&cr,&lv,&rep,&cv,&use,&acts,&valid);
    for(int j=0;j<5;j++){
        RUN(ncc_e8_rep,32,B,&rep,&rep2);
        I*x=rep;
        rep=rep2;
        rep2=x;
    }
    RUN(ncc_e8_edit_rows,64,B,&op,&ref,&val,&safe,&acts,&no,&nr,&rep,&cv,&use,&ao,&ar,&av,&keep);
    RUN(ncc_e8_edit_roots,R,B,&R,&order,&rep,&root);
    RUN(ncc_e8_shift_guard,32,B,&ao,&ar,&av,&keep,&w,&valid);
    RUN(ncc_e8_adjacency,4096,B,&ar,&keep,&reach);
    for(int j=0;j<6;j++){
        RUN(ncc_e8_reach,4096,B,&reach,&reach2);
        I*x=reach;
        reach=reach2;
        reach2=x;
    }
    RUN(ncc_e8_live,64,B,&R,&root,&reach,&keep,&live);
    RUN(ncc_e8_accept,1,B,&valid,&match,&ok);
    return end(rt,r);
}
static void cost(const E2Runtime*rt,E2Result*r,const AllocationRefinementInput*g,const I*home,const I*strict,I*offset,I*frame,I*saved,I*len,I*ok,I*size){
    I B=g->B,O=g->O,V=g->V;
    const I*h=g->h,*o=g->o,*valid=g->valid,*width=g->width,*begin=g->begin,*e=g->end,*active=g->active;
    RUN(ncc_e8_r6_layout,V,B,&V,&active,&home,&offset,&frame,&saved);
    RUN(ncc_e8_r6_cost_rows,O,B,&O,&V,&h,&o,&valid,&home,&width,&offset,&frame,&saved,&len);
    RUN(ncc_e8_r6_cost,1,B,&O,&len,&frame,&saved,&size);
    RUN(ncc_e8_r6_legal,V,B,&V,&begin,&e,&active,&home,&strict,&ok);
}
int refine_register_allocation(const E2Runtime*rt,const AllocationRefinementInput*g,const AllocationRefinementModel*m,I K,int rounds,int guard,AllocationRefinementResult*out){
    if(!rt||!out||!g||!m||m->C!=15||!m->bank||g->B<1||g->B>65535||g->O<1||g->O>1024||g->V<1||g->V>1024||g->B*g->O>65535||g->B*g->V*g->V>8000000||K<0||K>m->C||rounds<1||rounds>64||!g->h||!g->o||!g->valid||!g->home||!g->begin||!g->end||!g->active||!g->width||(K&&(!m->e0w||!m->e0b||!m->e1w||!m->e1b||!m->qkvw||!m->qkvb||!m->aw||!m->ab||!m->ow||!m->ob||!m->s0w||!m->s0b||!m->s1w||!m->s1b||!m->s2w||!m->s2b)))return 1;
    memset(out,0,sizeof*out);
    E2Result*r=&out->storage;
    I B=g->B,O=g->O,V=g->V,R=B*O,C=m->C,A=K<O?K:O,strict_mode=1,loose_mode=0;
    const I*h=g->h,*o=g->o,*valid=g->valid,*begin=g->begin,*e=g->end,*active=g->active,*bank=m->bank;
I*home=P(I,B*V),*next=P(I,B*V),*best=P(I,B*V),*best2=P(I,
        B*V),*rel=P(I,B*V*V),*strict=P(I,B*V*V),*candidate=P(I,R),*gain=P(I,
        R),*allow=P(I,R),*anchors=P(I,B*A),*ids=P(I,R*K),*mask=P(I,
        R),*offset=P(I,B*V),*frame=P(I,B),*saved=P(I,B),*len=P(I,
        R),*ok=P(I,B*V),*size=P(I,B),*bestsize=P(I,B),*size2=P(I,B);
    float*f=0,*f1=0,*f2=0,*f3=0,*f4=0,*qkv=0,*att=0,*cat=0,*logits=0,*masked=0,*s0=0,*s1=0,*s2=0,*s3=0,*s4=0,*score=0;
    if(K){
        f=P(float,R*142);
        f1=P(float,R*48);
        f2=P(float,R*48);
        f3=P(float,R*32);
        f4=P(float,R*32);
        qkv=P(float,R*96);
        att=P(float,R*32);
        cat=P(float,R*64);
        logits=P(float,R);
        masked=P(float,R);
        s0=P(float,R*143);
        s1=P(float,R*64);
        s2=P(float,R*64);
        s3=P(float,R*48);
        s4=P(float,R*48);
        score=P(float,R*C);
    }
    copy(rt,r,home,g->home,B*V*8);
    copy(rt,r,best,g->home,B*V*8);
    fill(rt,r,B,V*V,0,rel);
    fill(rt,r,B,V*V,0,strict);
    RUN(ncc_e8_r6_rel,O,B,&O,&V,&loose_mode,&h,&o,&valid,&begin,&e,&rel);
    RUN(ncc_e8_r6_rel,O,B,&O,&V,&strict_mode,&h,&o,&valid,&begin,&e,&strict);
    cost(rt,r,g,home,strict,offset,frame,saved,len,ok,bestsize);
    for(int j=0;j<rounds;j++){
        RUN(ncc_e8_r6_candidate,O,B,&O,&V,&h,&o,&valid,&begin,&e,&active,&home,&rel,&candidate,&gain);
        if(K){
            RUN(ncc_e8_r6_features,O*142,B,&O,&V,&h,&o,&valid,&home,&begin,&e,&f,&mask);
            dense(rt,r,R,142,48,f,m->e0w,m->e0b,f1);
            gelu(rt,r,R,48,f1,f2);
            dense(rt,r,R,48,32,f2,m->e1w,m->e1b,f3);
            gelu(rt,r,R,32,f3,f4);
            dense(rt,r,R,32,96,f4,m->qkvw,m->qkvb,qkv);
            RUN(ncc_e8_r6_attention,O*32,B,&O,&qkv,&mask,&att);
            dense(rt,r,R,32,32,att,m->aw,m->ab,f3);
            RUN(ncc_e8_r6_concat,64,R,&R,&f4,&f3,&cat);
            dense(rt,r,R,64,1,cat,m->ow,m->ob,logits);
            RUN(ncc_e8_mask_logits,O,B,&O,&logits,&mask,&masked);
            top(rt,r,B,O,A,masked,anchors);
            RUN(ncc_e8_r6_selector_input,143,R,&R,&f,&logits,&s0);
            dense(rt,r,R,143,64,s0,m->s0w,m->s0b,s1);
            gelu(rt,r,R,64,s1,s2);
            dense(rt,r,R,64,48,s2,m->s1w,m->s1b,s3);
            gelu(rt,r,R,48,s3,s4);
            dense(rt,r,R,48,C,s4,m->s2w,m->s2b,score);
            top(rt,r,R,C,K,score,ids);
        }
        RUN(ncc_e8_r6_allow,O,B,&O,&K,&A,&C,&h,&bank,&candidate,&anchors,&ids,&allow);
        RUN(ncc_e8_r6_update,V,B,&O,&V,&h,&o,&home,&allow,&gain,&next);
        I*x=home;
        home=next;
        next=x;
        if(guard){
            cost(rt,r,g,home,strict,offset,frame,saved,len,ok,size);
            RUN(ncc_e8_r6_best,V,B,&V,&ok,&size,&home,&bestsize,&best,&size2,&best2);
            x=best;
            best=best2;
            best2=x;
            x=bestsize;
            bestsize=size2;
            size2=x;
        }}
    if(!guard){
        cost(rt,r,g,home,strict,offset,frame,saved,len,ok,size);
        out->home=home;
        out->size=size;
    }else{
        out->home=best;
        out->size=bestsize;
    }
    return end(rt,r);
}
