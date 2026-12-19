#include "runtime.h"
#ifdef NCC_R20_INLINE
#include "compiler/middleend/r20_live/recovery7_pack.h"
#endif
#include <stdint.h>
#include <limits.h>
#include <stdlib.h>
#define TILE 64
#define CHUNK 32
typedef E2I I;
static void *get(const E2Runtime*t,E2Result*r,size_t n,size_t size){
    void*p=0;
    if(r->error)return NULL;
    if(!n||n>SIZE_MAX/size||r->allocation_count>=128){
        r->error=1;
        return NULL;
    }
    int e=t->alloc(t->user,&p,n*size);
    if(e||!p){
        r->error=e?e:1;
        return NULL;
    }
    r->allocations[r->allocation_count++]=p;
    return p;
}
#define NEW(T,n) ((T*)get(t,&w,(size_t)(n),sizeof(T)))
#define RUN(name,N,B,...) do{void*av[]={__VA_ARGS__};if(!w.error)w.error=t->launch(t->user,#name,(unsigned)(N),(unsigned)(B),av);}while(0)
static int release(const E2Runtime*t,E2Result*w){
    int rc=w->error,e=t->sync(t->user);
    if(!rc)rc=e;
    while(w->allocation_count){
        e=t->release(t->user,w->allocations[--w->allocation_count]);
        if(!rc)rc=e;
    }
    return rc;
}
static void dense(const E2Runtime*t,E2Result*w0,I R,I N,I M,const float*x,const float*a,const float*b,float*y){
    void*av[]={&R,&N,&M,&x,&a,&b,&y};
    if(!w0->error)w0->error=t->launch(t->user,"ncc_e8_dense",(unsigned)M,(unsigned)R,av);
}
static void gelu(const E2Runtime*t,E2Result*w0,I R,I N,const float*x,float*y){
    void*av[]={&R,&N,&x,&y};
    if(!w0->error)w0->error=t->launch(t->user,"ncc_e8_gelu",(unsigned)N,(unsigned)R,av);
}
static void top(const E2Runtime*t,E2Result*w0,I R,I N,I K,const float*x,I*y){
    void*av[]={&R,&N,&K,&x,&y};
    if(!w0->error)w0->error=t->launch(t->user,"ncc_e8_top",(unsigned)N,(unsigned)R,av);
}
int e17bw_r6(const E2Runtime*t,const E2SSA*s,E2Result*r,const AllocationRefinementModel*m,I*stats,int win64){
    if(!t||!t->alloc||!t->release||!t->launch||!t->sync||!s||!r||!m||!stats||s->B!=1||m->C!=15||!m->bank||!m->e0w||!m->e0b||!m->e1w||!m->e1b||!m->qkvw||!m->qkvb||!m->aw||!m->ab||!m->ow||!m->ob||!m->s0w||!m->s0b||!m->s1w||!m->s1b||!m->s2w||!m->s2b)return 1;
    I O=r->O,V=r->V,F=r->F,K=r->K,W=r->W,win=win64,chunk=CHUNK,cap=TILE,four=4,zero=0;
    if(O<1||V<1||F<1||K<1||W<(V+31)/32||O>INT_MAX)return 1;
    if(F>4096||!s->counts||!s->blocks||!r->block_offsets)return 1;
    I maxB=chunk,maxR=maxB*cap,tiles=(O+cap-1)/cap+F,slots=tiles*cap,minus=-1;
    E2Result w={0};
    I*length=NEW(I,F),*base=NEW(I,F),*prefix=NEW(I,K),*map=NEW(I,slots),*inverse=NEW(I,O);
    RUN(ncc_bw_r6_counts,F,1,&O,&K,&F,&s->counts,&r->count,&s->blocks,&r->block_offsets,&s->producer,&r->mir_status,&r->ra_status,&length);
    RUN(ncc_bw_r6_tilebase,F,1,&F,&length,&base);
    RUN(ncc_bw_r6_blockbase,K,1,&K,&F,&s->counts,&s->blocks,&r->block_offsets,&length,&prefix);
    RUN(ncc_e2_fill,slots,1,&slots,&minus,&map);
    RUN(ncc_e2_fill,O,1,&O,&minus,&inverse);
RUN(ncc_bw_r6_scatter,O,1,&O,&K,&F,&slots,&s->counts,
        &r->count,&r->headers,&s->blocks,&r->block_offsets,&length,
        &base,&prefix,&map,&inverse);
 /* Actual tile extent is allocation metadata, not a proposal or graph readback.
  * Keep conservative preallocated map and original bound when the API is absent. */
    if(t->read_capacity&&!w.error){
        I last_base=0,last_len=0;
        int rc=t->read_capacity(t->user,&last_base,base+F-1);
        if(!rc)rc=t->read_capacity(t->user,&last_len,length+F-1);
        if(rc||last_base<0||last_base>tiles||last_len<0||last_len>O||last_base+(last_len+cap-1)/cap>tiles)w.error=rc?rc:1;
        else tiles=last_base+(last_len+cap-1)/cap;
    }
    I*gain=NEW(I,O),*mask=NEW(I,maxR),*anchors=NEW(I,maxB*4),*ids=NEW(I,maxR*4);
float*f=NEW(float,maxR*142),*f1=NEW(float,maxR*48),*f2=NEW(float,
        maxR*48),*f3=NEW(float,maxR*32),*f4=NEW(float,maxR*32),*qkv=NEW(float,
        maxR*96),*att=NEW(float,maxR*32),*cat=NEW(float,maxR*64),*logits=NEW(float,
        maxR),*masked=NEW(float,maxR),*s0=NEW(float,maxR*143),*s1=NEW(float,
        maxR*64),*s2=NEW(float,maxR*64),*s3=NEW(float,maxR*48),*s4=NEW(float,
        maxR*48),*score=NEW(float,maxR*15);
 /* Preserve all eight R17 rounds, then restore the original learned R6
  * locator/selector on residual opportunities. Every round re-certifies the
  * current homes before committing; no mixed-snapshot proposals. */
    for(int phase=0;phase<(win64?2:1)&&!w.error;phase++)for(int round=0;round<8&&!w.error;round++){
        RUN(ncc_e2_fill,O,1,&O,&zero,&gain);
        if(win64&&phase==0){
RUN(ncc_r17_ra_propose,O,1,&O,&V,&F,&K,&W,&win,
                &map,&length,&base,&inverse,&s->producer,&r->mir_status,
                &r->ra_status,&r->count,&r->headers,&r->operands,&r->owner,
                &r->bank,&r->width,&r->begin,&r->end,&r->live_out,&r->home,
                &m->bank,&gain);
            if(getenv("NCC_R16_RA_CAPTURE"))RUN(ncc_r17_ra_report,1,1,&O,&gain);
        }else for(I offset=0;offset<tiles&&!w.error;offset+=chunk){
            I n=tiles-offset<chunk?tiles-offset:chunk,B=n,R=B*cap;
RUN(ncc_bw_r6_features,cap*142,B,&O,&V,&offset,
                &map,&inverse,&r->count,&r->headers,&r->operands,&r->owner,
                &r->bank,&r->width,&r->home,&r->begin,&r->end,&s->producer,
                &r->mir_status,&r->ra_status,&f,&mask);
            dense(t,&w,R,142,48,f,m->e0w,m->e0b,f1);
            gelu(t,&w,R,48,f1,f2);
            dense(t,&w,R,48,32,f2,m->e1w,m->e1b,f3);
            gelu(t,&w,R,32,f3,f4);
            dense(t,&w,R,32,96,f4,m->qkvw,m->qkvb,qkv);
            RUN(ncc_e8_r6_attention,cap*32,B,&cap,&qkv,&mask,&att);
            dense(t,&w,R,32,32,att,m->aw,m->ab,f3);
            RUN(ncc_e8_r6_concat,64,R,&R,&f4,&f3,&cat);
            dense(t,&w,R,64,1,cat,m->ow,m->ob,logits);
            RUN(ncc_e8_mask_logits,cap,B,&cap,&logits,&mask,&masked);
            top(t,&w,B,cap,four,masked,anchors);
            RUN(ncc_e8_r6_selector_input,143,R,&R,&f,&logits,&s0);
            dense(t,&w,R,143,64,s0,m->s0w,m->s0b,s1);
            gelu(t,&w,R,64,s1,s2);
            dense(t,&w,R,64,48,s2,m->s1w,m->s1b,s3);
            gelu(t,&w,R,48,s3,s4);
            dense(t,&w,R,48,15,s4,m->s2w,m->s2b,score);
            top(t,&w,R,15,four,score,ids);
RUN(ncc_bw_r6_propose,cap,B,&O,&V,&F,&K,&W,&win,
                &offset,&map,&length,&base,&r->count,&r->headers,&r->operands,
                &r->owner,&r->bank,&r->width,&r->begin,&r->end,&r->live_out,
                &r->home,&ids,&anchors,&mask,&m->bank,&gain);
        }
        if(win64&&phase==0&&getenv("NCC_R16_RA_CAPTURE")){
            I epoch=round;
RUN(ncc_r16_ra_teacher_capture,F,1,&O,&V,&F,
                &epoch,&r->count,&r->headers,&r->operands,&gain,&map,&length,
                &base,&r->begin,&r->end,&r->home,&m->bank);
        }
        RUN(ncc_bw_r6_commit,F,1,&O,&V,&F,&r->count,&r->headers,&r->operands,&gain,&map,&length,&base,&r->home,&stats);
    }
    return release(t,&w);
}
/* All four exact source contracts use original serialized queries and feature
 * vectors; a target may be applied only if its bound output matches one of
 * the certified alternatives. Caller owns a private mutable SSA packet. */
int report_function_decisions(const E2Runtime*t,E2FinalSSA*final,const FunctionDecisionAssets*a,I*used){
    if(!t||!t->alloc||!t->release||!t->launch||!t->sync||!final||!a||!a->features||!a->queries||!a->kinds||!a->lengths||!a->expected||!a->expected_lengths||!a->alternative||!a->alternative_lengths)return 1;
    E2SSA*s=&final->ssa;
    I C=s->C,K=s->K,E=s->E,G=s->G,P=s->P,F=s->F,L=a->bank.L,M=a->bank.M,BK=a->bank.K;
    if(s->B!=1||C<1||K<1||E<0||G<0||P<0||F<1||!s->counts||!s->rows||!s->args||!s->targets||!s->mem||!s->live||!s->blocks||!s->producer||!final->active||!final->reach||(E&&!s->order)||(G&&!s->edges)||(P&&!s->phi)||L!=511||M!=460||BK!=750||a->bank.R!=12)return 1;
 /* Preserve all function lanes; tile only the independent neural lookup. */
    if(F>4096)return 1;
    E2Result w={0};
    I*meta=NEW(I,F*16),*ok=NEW(I,F),*input=meta,*ids=NULL,N=F,zero=0;
RUN(ncc_bw_r13_discover,F,1,&C,&K,&E,&G,&P,&F,&s->counts,
        &s->rows,&s->args,&s->mem,&s->targets,&s->order,&s->edges,
        &s->blocks,&s->phi,&s->live,&final->reach,&s->producer,&meta);
    RUN(ncc_e2_fill,F,1,&F,&zero,&ok);
#ifdef NCC_R20_INLINE
    if(t->read_capacity&&!w.error){
        input=NEW(I,F*16);
        ids=NEW(I,F);
        if(!w.error)w.error=r20_r13_pack(t,F,meta,input,ids,&N);
        if(!w.error&&(N<0||N>F))w.error=1;
    }
#endif
    if(w.error)return release(t,&w);
 /* Only the allocation extent N is read. All metadata, IDs, query fields
  * and accepted decisions remain resident. A zero-size allocation is skipped. */
    if(!N){
        if(used)w.error=t->copy(t->user,used,ok,(size_t)F*8);
        return release(t,&w);
    }
    I*accepted=ids?NEW(I,N):ok;
    I cap=N<256?N:256;
    I*q=NEW(I,cap*L),*kind=NEW(I,cap*L),*n=NEW(I,cap),*match=NEW(I,cap*BK),*choice=NEW(I,cap),*out=NEW(I,cap*M),*outlen=NEW(I,cap);
    float*features=NEW(float,cap*256),*loc=NEW(float,cap),*logits=NEW(float,cap*BK);
    for(I base=0;base<N&&!w.error;base+=cap){
        I b=N-base<cap?N-base:cap;
        I*mv=input+base*16,*tile_ok=accepted+base;
        RUN(ncc_bw_r13_queries,L>256?L:256,b,&b,&L,&mv,&a->queries,&a->kinds,&a->lengths,&a->features,&q,&kind,&n,&features);
        if(!w.error)w.error=e17bt_propose(t,b,&a->bank,q,kind,n,features,match,loc,logits,choice);
        if(!w.error)w.error=e17bt_bind(t,b,&a->bank,q,match,choice,out,outlen);
RUN(ncc_bw_r13_gate,b,1,&b,&M,&mv,&choice,&out,&outlen,
            &a->expected,&a->expected_lengths,&a->alternative,&a->alternative_lengths,&tile_ok);
    }
#ifdef NCC_R20_INLINE
    if(ids&&!w.error)w.error=r20_r13_unmap(t,N,ids,accepted,ok);
#endif
    RUN(ncc_bw_r13_tables,1,1,&F,&G,&P,&K,&C,&s->counts,&s->rows,&s->blocks,&meta,&ok,&s->edges,&s->phi);
    RUN(ncc_bw_r13_rows,C>K?C:K,1,&C,&K,&F,&s->counts,&s->rows,&s->args,&s->mem,&s->live,&final->active,&s->blocks,&final->reach,&meta,&ok);
    if(!w.error&&used)w.error=t->copy(t->user,used,ok,(size_t)F*8);
    return release(t,&w);
}
int apply_function_decisions(const E2Runtime*t,E2FinalSSA*f,const FunctionDecisionAssets*a){
    return report_function_decisions(t,f,a,0);
}

