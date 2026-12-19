#include "compiler/optimizer/epilogue_moves_spills/runtime.h"
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <stdio.h>
#ifdef NCC_R20_INLINE
#include "ep_pack.h"
#endif
typedef E2I I;
typedef unsigned U;
typedef unsigned char B;
static void *reserve(const E2Runtime*rt,E2Result*r,size_t n,size_t s){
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
#define PTR(T,n) ((T*)reserve(rt,r,(size_t)(n),sizeof(T)))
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
static void fill(const E2Runtime*rt,E2Result*r,I batch,I N,I val,I*out){
    RUN(ncc_e2_fill,N,batch,&N,&val,&out);
}
static void fillu(const E2Runtime*rt,E2Result*r,I batch,I N,U val,U*out){
    RUN(ncc_e2_fill_u,N,batch,&N,&val,&out);
}
static void scan(const E2Runtime*rt,E2Result*r,I batch,I N,I*input,I*out,I*tmp){
    I*a=input,*b=tmp;
    int mode=0;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,batch,&N,&step,&mode,&a,&b);
        I*t=a;
        a=b;
        b=t;
    }
    if(a!=out)copy(rt,r,out,a,(size_t)batch*N*8);
}
/* The existing capacity API reads only a scalar tensor extent. Actual native
 * row count bounds every broad candidate and every observer (<=3 per row).
 * Keep the historical minimum workspace for byte-for-byte small-unit behavior;
 * retain legacy bounded ABI for batched/diagnostic callers without this API. */
static int e7_capacity(const E2Runtime*rt,const NativeMIRView*n,I multiplier,I legacy,I*out){
    I bound=n->M*multiplier;
    *out=bound<legacy?bound:legacy;
    if(n->B==1&&rt->read_capacity&&bound>legacy){
        I actual=0;
        int rc=rt->read_capacity(rt->user,&actual,n->count);
        if(rc)return rc;
        if(actual<0||actual>n->M)return 1;
        I need=actual*multiplier;
        if(need>*out)*out=need;
    }
    return 0;
}
int remove_redundant_moves(const E2Runtime*rt,NativeMIRView*n,const PhysicalMIRView*q,const float*w,const I*forward,const I*del,int lookup,E2Result*r,I**stats_out){
    if(!rt||!n||!q||!r||!stats_out||!forward||!del||(!lookup&&!w))return 1;
    I batch=n->B,M=n->M,P=q->P,F=n->F,L=n->L,G=n->G,FR=F+1,K=M<4096?M:4096;
    if(batch<1||batch>65535||M<1||M>1000000||P<1||P>2000000||F<1||F>1000000||L<1||G<1||batch*M>2000000)return 1;
    {int rc=e7_capacity(rt,n,1,4096,&K);
        if(rc)return rc;
    }
    memset(r,0,sizeof*r);
    I *stats=PTR(I,batch*4);
    *stats_out=stats;
I *entry=PTR(I,batch*M),*prev=PTR(I,batch*M),*flags=PTR(I,
        batch*M),*prefix=PTR(I,batch*M),*scratch=PTR(I,batch*M),*dest=PTR(I,
        batch*M),*src=PTR(I,batch*M),*deleted=PTR(I,batch*M);
B*clean=PTR(B,batch*M),*st=PTR(B,batch*M),*ld=PTR(B,
        batch*M),*rr=PTR(B,batch*M),*candidate=PTR(B,batch*M),*legal=PTR(B,
        batch*M),*take=PTR(B,batch*M);
    float*x=PTR(float,batch*M*24),*h=PTR(float,batch*K*32),*g=PTR(float,batch*K*16),*score=PTR(float,batch*K);
    I *nh=n->headers,*no=n->operands;
    const I*count=n->count,*labels=n->labels,*blockmap=n->blockmap,*ranges=n->function_ranges,*ph=q->headers,*po=q->operands,*pc=q->count,*frames=q->frame_bytes,*saved=q->callee_saved_mask;
    const B*valid=n->valid,*pv=q->valid;
    const U*status=n->status,*ps=q->status;
    I lookup64=lookup!=0;
    fill(rt,r,batch,M,0,entry);
    fill(rt,r,batch,4,0,stats);
    RUN(ncc_e7_entries,L,batch,&M,&L,&labels,&entry);
    RUN(ncc_e7_entries,G,batch,&M,&G,&blockmap,&entry);
    RUN(ncc_e7_entries,FR,batch,&M,&FR,&ranges,&entry);
    for(I mode=0;mode<4;mode++){
if(mode<2)RUN(ncc_e7_metadata,M,batch,&M,&P,&F,&mode,
            &nh,&no,&count,&valid,&status,&ranges,&ph,&po,&pc,&pv,&ps,
            &frames,&saved,&clean,&st,&ld,&rr);
        RUN(ncc_e7_collect,M,batch,&M,&mode,&nh,&no,&count,&valid,&status,&pv,&ps,&entry,&st,&ld,&rr,&candidate,&legal,&prev,&x);
        if(mode<3){
            RUN(ncc_e6_flags,M,batch,&M,&candidate,&flags);
            scan(rt,r,batch,M,flags,prefix,scratch);
            RUN(ncc_e7_cap,M,batch,&M,&K,&prefix,&candidate,&legal);
            if(!lookup){
                RUN(ncc_e6_layer1,M*32,batch,&M,&K,&candidate,&prefix,&x,&w,&h);
                RUN(ncc_e6_layer2,K*16,batch,&M,&K,&prefix,&h,&w,&g);
                RUN(ncc_e6_layer3,K,batch,&M,&K,&prefix,&g,&w,&score);
            }
            RUN(ncc_e6_choose,M,batch,&M,&K,&lookup64,&candidate,&legal,&prefix,&score,&take);
        }else copy(rt,r,take,legal,(size_t)batch*M);
        fill(rt,r,batch,M,0,deleted);
        RUN(ncc_e7_bind,M,batch,&M,&mode,&take,&prev,&dest,&src,&deleted,&stats);
        if(mode<2){
            I size=M*3,stride=7;
            for(I field=0;field<7;field++)RUN(ncc_e6_edit_i64,M,batch,&size,&M,&stride,&field,&forward,&dest,&src,&src,&take,&no,&no);
            if(mode==1)RUN(ncc_e7_update_meta,M,batch,&M,&take,&ld,&rr);
        }
        else{
            RUN(ncc_e7_delete_mask,M,batch,&M,&mode,&deleted,&take,&dest,&stats);
            I stride=8,field=0;
            RUN(ncc_e6_edit_i64,M,batch,&M,&M,&stride,&field,&del,&dest,&src,&src,&take,&nh,&nh);
        }
    }
    if(r->error){
        int rc=r->error;
        release_mir_rewrite(rt,r);
        return rc;
    }
    return 0;
}
static void scanmode(const E2Runtime*rt,E2Result*r,I B,I N,int mode,I*in,I*out,I*tmp){
    I*a=in,*b=tmp;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&a,&b);
        I*t=a;
        a=b;
        b=t;
    }
    if(a!=out)copy(rt,r,out,a,(size_t)B*N*8);
}
int analyze_physical_dataflow(const E2Runtime*rt,NativeMIRView*n,const PhysicalMIRView*q,const I*forward,const I*del,E2Result*r,I**stats_out){
    if(!rt||!n||!q||!r||!stats_out||!del)return 1;
    I batch=n->B,M=n->M,P=q->P,F=n->F,L=n->L,G=n->G,FR=F+1,K=M<8192?M:8192,N=K*6;
    if(batch<1||batch>65535||M<1||M>1000000||P<1||P>2000000||F<1||F>1000000||L<1||G<1||batch*M>2000000||batch*N>12000000)return 1;
    {int rc=e7_capacity(rt,n,1,8192,&K);
        if(rc)return rc;
        N=K*6;
        if(batch*N>12000000)return 1;
    }
    memset(r,0,sizeof*r);
    I*stats=PTR(I,batch*7);
    *stats_out=stats;
I*entry=PTR(I,batch*M),*flags=PTR(I,batch*M),*prefix=PTR(I,
        batch*M),*scratch=PTR(I,batch*M),*start=PTR(I,batch*M),*seg=PTR(I,
        batch*M),*ix=PTR(I,batch*K),*keys=PTR(I,batch*N),*ks=PTR(I,
        batch*N),*sortbuf=PTR(I,batch*N),*perm=PTR(I,batch*N),*order=PTR(I,
        batch*N),*permbuf=PTR(I,batch*N),*wp=PTR(I,batch*N),*np=PTR(I,
        batch*N),*scanbuf=PTR(I,batch*N),*scanout=PTR(I,batch*N),*ptr=PTR(I,
        batch*N),*ptr2=PTR(I,batch*N),*root=PTR(I,batch*N),*nxt=PTR(I,
        batch*N),*source=PTR(I,batch*K),*dest=PTR(I,batch*K),*src=PTR(I,batch*K);
B*clean=PTR(B,batch*M),*st=PTR(B,batch*M),*ld=PTR(B,
        batch*M),*rr=PTR(B,batch*M),*safe=PTR(B,batch*M),*imm=PTR(B,
        batch*M),*ast=PTR(B,batch*M),*ald=PTR(B,batch*M),*barrier=PTR(B,
        batch*M),*write=PTR(B,batch*N),*real=PTR(B,batch*N),*dw=PTR(B,
        batch*K*2),*good=PTR(B,batch*K),*red=PTR(B,batch*K),*dead0=PTR(B,
        batch*K),*dead=PTR(B,batch*K),*take=PTR(B,batch*K);
    I*nh=n->headers,*no=n->operands;
    const I*count=n->count,*labels=n->labels,*blockmap=n->blockmap,*ranges=n->function_ranges,*ph=q->headers,*po=q->operands,*pc=q->count,*frames=q->frame_bytes,*saved=q->callee_saved_mask;
    const B*valid=n->valid,*pv=q->valid;
    const U*status=n->status,*ps=q->status;
    I mode=1;
    fill(rt,r,batch,M,0,entry);
    fill(rt,r,batch,7,0,stats);
    RUN(ncc_e7_entries,L,batch,&M,&L,&labels,&entry);
    RUN(ncc_e7_entries,G,batch,&M,&G,&blockmap,&entry);
    RUN(ncc_e7_entries,FR,batch,&M,&FR,&ranges,&entry);
    for(int round=0;round<(forward?2:1);round++){
        RUN(ncc_e7_metadata,M,batch,&M,&P,&F,&mode,&nh,&no,&count,&valid,&status,&ranges,&ph,&po,&pc,&pv,&ps,&frames,&saved,&clean,&st,&ld,&rr);
        RUN(ncc_e7_df_safe,M,batch,&M,&nh,&no,&count,&valid,&status,&clean,&st,&ld,&rr,&safe,&imm,&ast,&ald,&barrier,&flags);
        scan(rt,r,batch,M,flags,prefix,scratch);
        RUN(ncc_e7_df_start,M,batch,&M,&nh,&entry,&barrier,&start);
        scanmode(rt,r,batch,M,1,start,seg,scratch);
        fill(rt,r,batch,K,M-1,ix);
        RUN(ncc_e7_df_compact,M,batch,&M,&K,&safe,&prefix,&ix);
        RUN(ncc_e7_df_events,N,batch,&M,&K,&prefix,&ix,&seg,&no,&imm,&ast,&keys,&perm,&write,&real,&dw,&good);
        copy(rt,r,ks,keys,(size_t)batch*N*8);
        copy(rt,r,order,perm,(size_t)batch*N*8);
        I*a=ks,*b=sortbuf,*p=order,*q1=permbuf;
        for(I width=1;width<N;width*=2){
            RUN(ncc_e2_merge,N,batch,&N,&width,&a,&p,&b,&q1);
            I*t=a;
            a=b;
            b=t;
            t=p;
            p=q1;
            q1=t;
        }
        if(a!=ks){
            copy(rt,r,ks,a,(size_t)batch*N*8);
            copy(rt,r,order,p,(size_t)batch*N*8);
        }
        RUN(ncc_e7_df_observers,N,batch,&N,&order,&write,&real,&wp,&np);
        scanmode(rt,r,batch,N,1,wp,scanout,scanbuf);
        copy(rt,r,wp,scanout,(size_t)batch*N*8);
        scanmode(rt,r,batch,N,2,np,scanout,scanbuf);
        copy(rt,r,np,scanout,(size_t)batch*N*8);
        RUN(ncc_e7_df_graph,N,batch,&M,&K,&keys,&ks,&order,&wp,&np,&write,&ix,&no,&imm,&ptr,&root,&nxt);
        a=ptr;
        b=ptr2;
        for(I v=N+1;v;v>>=1){
            RUN(ncc_e7_df_double,N,batch,&N,&a,&b);
            I*t=a;
            a=b;
            b=t;
        }
        if(a!=ptr)copy(rt,r,ptr,a,(size_t)batch*N*8);
        RUN(ncc_e7_df_red,K,batch,&M,&K,&ix,&entry,&good,&dw,&root,&ptr,&nxt,&red,&dead0);
        RUN(ncc_e7_df_dead,K,batch,&M,&K,&ix,&entry,&good,&dw,&nxt,&red,&dead0,&dead);
        if(forward&&!round){
            RUN(ncc_e7_df_forward,K,batch,&M,&K,&ix,&seg,&no,&entry,&good,&ald,&red,&dead,&ks,&order,&wp,&root,&ptr,&take,&source);
            RUN(ncc_e7_df_bind_forward,K,batch,&K,&ix,&source,&take,&dest,&src,&stats);
            I size=M*3,stride=7;
            for(I field=0;field<7;field++)RUN(ncc_e6_edit_i64,K,batch,&size,&K,&stride,&field,&forward,&dest,&src,&src,&take,&no,&no);
        }
        else{
            RUN(ncc_e7_df_bind_delete,K,batch,&M,&K,&ix,&red,&dead,&ast,&ald,&rr,&imm,&take,&dest,&stats);
            I stride=8,field=0;
            RUN(ncc_e6_edit_i64,K,batch,&M,&K,&stride,&field,&del,&dest,&src,&src,&take,&nh,&nh);
        }
    }
    if(r->error){
        int rc=r->error;
        release_mir_rewrite(rt,r);
        return rc;
    }
    return 0;
}
int rewrite_function_epilogues(const E2Runtime*rt,NativeMIRView*n,const PhysicalMIRView*q,
    const I*rowmap,const float*w,const I*program,int lookup,
    E2Result*r,I**stats_out){
    if(!rt||!n||!q||!rowmap||!r||!stats_out||!program||(!lookup&&!w))return 1;
    I batch=n->B,M=n->M,N=n->L/4,L=n->L,G=n->G,F=n->F,K=N<96?N:96,Q=K*K,T=K*31;
    if(batch<1||batch>65535||M<1||M>1000000||N<1||q->P!=N||L!=4*N||G<1||F<1||batch*M>2000000||batch*Q>2000000)return 1;
    memset(r,0,sizeof*r);
    I*stats=PTR(I,batch*2);
    *stats_out=stats;
    I*entry=PTR(I,batch*M),*length=PTR(I,batch*N),*ret=PTR(I,batch*N),*rp=PTR(I,batch*N),*rtmp=PTR(I,batch*N),*jump=PTR(I,batch);
    I*nh=n->headers,*no=n->operands,*labels=(I*)n->labels;
    const I*nc=n->count,*pc=q->count,*ph=q->headers,*ranges=n->function_ranges,*bm=n->blockmap;
    const B*valid=n->valid;
    const U*status=n->status;
    fill(rt,r,batch,2,0,stats);
    fill(rt,r,batch,M,0,entry);
    fill(rt,r,batch,N,0,length);
    fill(rt,r,batch,1,M,jump);
    RUN(ncc_e7_entries,L,batch,&M,&L,&labels,&entry);
    RUN(ncc_e7_entries,G,batch,&M,&G,&bm,&entry);
    RUN(ncc_e7_ep_owner,M,batch,&M,&N,&nh,&nc,&pc,&valid,&status,&length);
    RUN(ncc_e7_ep_propose,N,batch,&M,&N,&F,&nh,&no,&nc,&pc,&valid,&status,&ph,&rowmap,&ret,&jump);
    scan(rt,r,batch,N,ret,rp,rtmp);
    int expanded=0;
#ifdef NCC_R20_INLINE
 /* Only an allocation extent leaves the device. Every return, candidate,
  * certificate, score and edit stays resident. The original pair budget
  * is retained; do not allocate unbounded quadratic scratch. */
    if(!r->error&&batch==1&&rt->read_capacity){
        I actual=0;
        r->error=rt->read_capacity(rt->user,&actual,rp+N-1);
        if(!r->error&&(actual<0||actual>N))r->error=1;
        if(!r->error&&actual==0)return 0;
        if(!r->error&&actual>K){
            if(actual>1414){
                fprintf(stderr,"N14 epilogue: %lld returns exceed supported pair workspace; abstaining\n",(long long)actual);
                return 0;
            }
            K=actual;
            Q=K*K;
            T=K*31;
            expanded=1;
        }
    }
#endif
    if(r->error){
        int rc=r->error;
        release_mir_rewrite(rt,r);
        return rc;
    }
I*ids=PTR(I,batch*K),*start=PTR(I,batch*K),*lens=PTR(I,
        batch*K),*fn=PTR(I,batch*K),*flags=PTR(I,batch*Q),*prefix=PTR(I,
        batch*Q),*scratch=PTR(I,batch*Q),*slot=PTR(I,batch*K),*uses=PTR(I,
        batch*K),*dest=PTR(I,batch*K),*src=PTR(I,batch*K),*role=PTR(I,
        batch*K),*tail=PTR(I,batch*T),*label=PTR(I,batch*K),*labelval=PTR(I,batch*K);
B*exists=PTR(B,batch*K),*good=PTR(B,batch*K),*last=PTR(B,
        batch*K),*candidate=PTR(B,batch*Q),*legal=PTR(B,batch*Q),*first=PTR(B,
        batch*K),*take=PTR(B,batch*K),*tailmask=PTR(B,batch*T),*labelmask=PTR(B,batch*K);
    float*rel=PTR(float,batch*K),*x=PTR(float,batch*Q*24);
 /* ret was the scan input and can have been overwritten; restore flags. */
    RUN(ncc_e7_ep_propose,N,batch,&M,&N,&F,&nh,&no,&nc,&pc,&valid,&status,&ph,&rowmap,&ret,&jump);
    fill(rt,r,batch,K,N,ids);
    fill(rt,r,batch,K,0,uses);
#ifdef NCC_R20_INLINE
    if(expanded){
        if(!r->error)r->error=r20_ep_pack(rt,N,K,ret,rp,ids);
    }else
#endif
    RUN(ncc_e7_ep_ids,N,batch,&N,&K,&ret,&rp,&ids);
    RUN(ncc_e7_ep_cert,K,batch,&M,&N,&F,&K,&nh,&nc,&ph,&rowmap,&labels,&ranges,&entry,&length,&ids,&exists,&good,&start,&lens,&fn);
    RUN(ncc_e7_ep_rel,K,batch,&K,&ids,&fn,&exists,&rel,&last);
    RUN(ncc_e7_ep_pair,Q,batch,&M,&K,&nh,&no,&ids,&start,&lens,&fn,&jump,&exists,&good,&rel,&last,&candidate,&legal,&x);
 /* The unchanged frozen scorer can use the compact pair count as its
  * activation capacity in a single-unit launch. No change to scoring order. */
    I H=Q;
    float *h=NULL,*g=NULL,*score=NULL;
    if(!lookup){
        RUN(ncc_e6_flags,Q,batch,&Q,&candidate,&flags);
        scan(rt,r,batch,Q,flags,prefix,scratch);
        if(expanded&&!r->error){
            r->error=rt->read_capacity(rt->user,&H,prefix+Q-1);
            if(!r->error&&(H<0||H>Q))r->error=1;
            if(!r->error&&H==0)return 0;
        }
        if(!r->error){
            h=PTR(float,batch*H*32);
            g=PTR(float,batch*H*16);
            score=PTR(float,batch*H);
            RUN(ncc_e6_layer1,Q*32,batch,&Q,&H,&candidate,&prefix,&x,&w,&h);
            RUN(ncc_e6_layer2,H*16,batch,&Q,&H,&prefix,&h,&w,&g);
            RUN(ncc_e6_layer3,H,batch,&Q,&H,&prefix,&g,&w,&score);
        }
    }
    if(lookup)score=PTR(float,1);
    I lookup64=lookup!=0;
    RUN(ncc_e7_ep_choose,K,batch,&K,&lookup64,&legal,&prefix,&score,&first,&slot);
    RUN(ncc_e7_ep_terminal,K,batch,&K,&first,&slot,&take,&uses);
RUN(ncc_e7_ep_bind,K,batch,&K,&M,&ids,&start,&lens,&jump,
        &slot,&take,&uses,&dest,&src,&role,&tail,&tailmask,&label,
        &labelval,&labelmask,&stats);
 /* Original seven learned records, in their original order. */
    I stride=8,field=0;
    const I*op=program;
    RUN(ncc_e6_edit_i64,K,batch,&M,&K,&stride,&field,&op,&dest,&src,&role,&take,&nh,&nh);
    op=program+4;
    field=3;
    RUN(ncc_e6_edit_i64,K,batch,&M,&K,&stride,&field,&op,&dest,&src,&role,&take,&nh,&nh);
    op=program+8;
    field=4;
    RUN(ncc_e6_edit_i64,K,batch,&M,&K,&stride,&field,&op,&dest,&src,&role,&take,&nh,&nh);
    op=program+12;
    field=5;
    RUN(ncc_e6_edit_i64,K,batch,&M,&K,&stride,&field,&op,&dest,&src,&role,&take,&nh,&nh);
    op=program+16;
    stride=21;
    for(field=0;field<21;field++)RUN(ncc_e6_edit_i64,K,batch,&M,&K,&stride,&field,&op,&dest,&src,&role,&take,&no,&no);
    op=program+20;
    stride=8;
    field=0;
    RUN(ncc_e6_edit_i64,T,batch,&M,&T,&stride,&field,&op,&tail,&tail,&tail,&tailmask,&nh,&nh);
    op=program+24;
    stride=1;
    RUN(ncc_e6_edit_i64,K,batch,&L,&K,&stride,&field,&op,&label,&label,&labelval,&labelmask,&labels,&labels);
    if(r->error){
        int rc=r->error;
        release_mir_rewrite(rt,r);
        return rc;
    }
    return 0;
}
int eliminate_spill_reloads(const E2Runtime*rt,NativeMIRView*n,const PhysicalMIRView*q,const float*w,const I*del,int lookup,E2Result*r,I**stats_out){
    if(!rt||!n||!q||!r||!stats_out||!del||(!lookup&&!w))return 1;
    I batch=n->B,M=n->M,P=q->P,F=n->F,L=n->L,G=n->G,FR=F+1,O=3*M,K=O<8192?O:8192,N=K*5,C=M<4096?M:4096;
    if(batch<1||batch>65535||M<1||M>1000000||P<1||P>2000000||F<1||F>1000000||L<1||G<1||batch*M>2000000||batch*N>12000000)return 1;
    {int rc=e7_capacity(rt,n,3,8192,&K);
        if(rc)return rc;
        rc=e7_capacity(rt,n,1,4096,&C);
        if(rc)return rc;
        N=K*5;
        if(batch*N>12000000)return 1;
    }
    memset(r,0,sizeof*r);
    I*stats=PTR(I,batch);
    *stats_out=stats;
I*entry=PTR(I,batch*M),*badfn=PTR(I,batch*F),*obs=PTR(I,
        batch*O),*oprefix=PTR(I,batch*O),*oscratch=PTR(I,batch*O),*keys=PTR(I,
        batch*N),*next=PTR(I,batch*N),*perm=PTR(I,batch*N),*pnext=PTR(I,
        batch*N),*flags=PTR(I,batch*M),*prefix=PTR(I,batch*M),*scratch=PTR(I,
        batch*M),*dest=PTR(I,batch*M);
B*clean=PTR(B,batch*M),*st=PTR(B,batch*M),*ld=PTR(B,
        batch*M),*rr=PTR(B,batch*M),*candidate=PTR(B,batch*M),*legal=PTR(B,
        batch*M),*take=PTR(B,batch*M);
    float*x=PTR(float,batch*M*24),*h=PTR(float,batch*C*32),*g=PTR(float,batch*C*16),*score=PTR(float,batch*C);
    I*nh=n->headers,*no=n->operands;
    const I*count=n->count,*labels=n->labels,*blockmap=n->blockmap,*ranges=n->function_ranges,*ph=q->headers,*po=q->operands,*pc=q->count,*frames=q->frame_bytes,*saved=q->callee_saved_mask;
    const B*valid=n->valid,*pv=q->valid;
    const U*status=n->status,*ps=q->status;
    I mode=1;
    fill(rt,r,batch,M,0,entry);
    fill(rt,r,batch,F,0,badfn);
    fill(rt,r,batch,1,0,stats);
    RUN(ncc_e7_entries,L,batch,&M,&L,&labels,&entry);
    RUN(ncc_e7_entries,G,batch,&M,&G,&blockmap,&entry);
    RUN(ncc_e7_entries,FR,batch,&M,&FR,&ranges,&entry);
    RUN(ncc_e7_metadata,M,batch,&M,&P,&F,&mode,&nh,&no,&count,&valid,&status,&ranges,&ph,&po,&pc,&pv,&ps,&frames,&saved,&clean,&st,&ld,&rr);
    RUN(ncc_e7_sp_native,M,batch,&M,&P,&F,&nh,&no,&count,&valid,&status,&ph,&po,&pc,&frames,&saved,&st,&badfn,&obs);
    RUN(ncc_e7_sp_physical,P,batch,&P,&F,&ph,&po,&pc,&badfn);
    scan(rt,r,batch,O,obs,oprefix,oscratch);/* Restore the original observer flags after scan. badfn OR is idempotent. */RUN(ncc_e7_sp_native,M,batch,&M,&P,&F,&nh,&no,&count,&valid,&status,&ph,&po,&pc,&frames,&saved,&st,&badfn,&obs);
    fill(rt,r,batch,N,(F+1)*65536LL,keys);
    RUN(ncc_e7_sp_keys,O,batch,&M,&F,&K,&obs,&oprefix,&nh,&no,&keys);
    RUN(ncc_e2_iota,N,batch,&N,&perm);
    I*a=keys,*b=next,*p=perm,*q1=pnext;
    for(I width=1;width<N;width*=2){
        RUN(ncc_e2_merge,N,batch,&N,&width,&a,&p,&b,&q1);
        I*t=a;
        a=b;
        b=t;
        t=p;
        p=q1;
        q1=t;
    }
    RUN(ncc_e7_sp_collect,M,batch,&M,&F,&K,&nh,&no,&entry,&st,&badfn,&oprefix,&a,&candidate,&legal,&x);
    if(!lookup){
        RUN(ncc_e6_flags,M,batch,&M,&candidate,&flags);
        scan(rt,r,batch,M,flags,prefix,scratch);
        RUN(ncc_e6_layer1,M*32,batch,&M,&C,&candidate,&prefix,&x,&w,&h);
        RUN(ncc_e6_layer2,C*16,batch,&M,&C,&prefix,&h,&w,&g);
        RUN(ncc_e6_layer3,C,batch,&M,&C,&prefix,&g,&w,&score);
    }
    I lookup64=lookup!=0;
    RUN(ncc_e6_choose,M,batch,&M,&C,&lookup64,&candidate,&legal,&prefix,&score,&take);
    RUN(ncc_e7_sp_bind,M,batch,&M,&take,&dest,&stats);
    I stride=8,field=0;
    RUN(ncc_e6_edit_i64,M,batch,&M,&M,&stride,&field,&del,&dest,&dest,&dest,&take,&nh,&nh);
    if(r->error){
        int rc=r->error;
        release_mir_rewrite(rt,r);
        return rc;
    }
    return 0;
}
/* Original n17_driver/n18_driver native encode(stage=0) order. Explicit Win64
 * contract: never call on an unqualified SysV recipe/frame representation. */
int release_post_allocation_result(const E2Runtime*rt,PostAllocationResult*out){
    if(!rt||!out)return 1;
    int err=0;
    for(int i=3;i>=0;i--)if(out->stages[i].allocation_count){
        int rc=release_mir_rewrite(rt,&out->stages[i]);
        if(!err)err=rc;
    }
    memset(out,0,sizeof*out);
    return err;
}
int optimize_post_allocation(const E2Runtime*rt,NativeMIRView*n,const PhysicalMIRView*q,
    const I*rowmap,const float*w,const I*epilogue,const I*forward,
    const I*del,int version,int lookup,int unread,PostAllocationResult*out){
    if(!out||!rt||(version!=17&&version!=18)||!forward||!del)return 1;
    memset(out,0,sizeof*out);
    int rc=rewrite_function_epilogues(rt,n,q,rowmap,w,epilogue,lookup,&out->stages[0],&out->stats[0]);
    if(!rc){
        out->completed=1;
        rc=remove_redundant_moves(rt,n,q,w,forward,del,lookup,&out->stages[1],&out->stats[1]);
    }
    if(!rc){
        out->completed=2;
        if(version==18){
            rc=analyze_physical_dataflow(rt,n,q,forward,del,&out->stages[2],&out->stats[2]);
            if(!rc){
                out->completed=3;
                if(unread){
                    rc=eliminate_spill_reloads(rt,n,q,w,del,lookup,&out->stages[3],&out->stats[3]);
                    if(!rc)out->completed=4;
                }}}}
    if(rc)release_post_allocation_result(rt,out);
    return rc;
}
