// D5.11 device agendas. The grid owns one translation unit. State survives
// chunk boundaries in global memory, including the logical (unpadded) end.
#include <cooperative_groups.h>
using I = long long;
#define NCC_FACT __device__
#define K5 413
#define FK 413
#define FL 15
#define imin(a,b) ((a)<(b)?(a):(b))
#define ncc_ptx_atomic_or_u64 atomicOr
#define ncc_ptx_atomic_add_u64 atomicAdd
#define ncc_ptx_atomic_exch_u64 atomicExch
#define ncc_ptx_atomic_cas_u64 atomicCAS
#include "compiler/frontend/legacy/ast_lexer/chart_fact.h"
#include "compiler/frontend/legacy/type_forest/forest_fact.h"

extern "C" __global__ void ncc_chart_chunk(
    I steps,I T,I C,I H,const I *terms,const unsigned char *scope,
    const I *state,const I *cp,const I *cr,const I *rp,const I *rr,
    const I *tp,const I *tr,I *fwd,I *rev,I *fs,unsigned long long *keys,
    I *ctl,const I *logical) {
    auto grid=cooperative_groups::this_grid();
    I lane=grid.thread_rank(), stride=grid.size();
    for (I step=0; step<steps; ++step) {
        if (!lane && !ctl[3] && !ctl[4]) {
            ctl[5]=ctl[0];
            if (ctl[5]>C) ctl[3]=1;
            else if (ctl[1]==ctl[5]) ctl[4]=1;
        }
        grid.sync();
        if (ctl[3] || ctl[4]) return;
        I lo=ctl[1], hi=ctl[5];
        for (I j=lo+lane;j<hi;j+=stride)
            ncc_e2_chart_index_fact(0,j,T,C,fs,fwd,rev,ctl);
        grid.sync();
        for (I j=lo+lane;j<hi;j+=stride)
            ncc_dev_e3_propagate_fact(0,j,T,C,H,terms,scope,state,cp,cr,rp,
                rr,tp,tr,fwd,rev,fs,keys,ctl,logical?*logical:-1);
        grid.sync();
        if (!lane && !ctl[3]) {
            ctl[1]=hi;
            ++ctl[2];
            if (ctl[0]==hi) ctl[4]=1;
        }
        grid.sync();
    }
}

__device__ I reserve_slot(I *tail) {
    return atomicAdd((unsigned long long*)tail,1ULL);
}

// q[0..4] holds discovered tail, expanded cursor, ready tail, resolved
// cursor and phase. Each edge contributes up to two distinct reverse links,
// including when both operands name the same child.
extern "C" __global__ void ncc_forest_chunk(
    I steps,I T,I C,I E,I limit,const I *chart,const I *terms,
    const unsigned char *scope,const I *accept,const I *state,const I *term,
    const I *ptr,const I *choices,const I *fs,const I *heads,const I *kind,
    const I *role,I *seen,I *expanded,I *head,I *edges,I *ctl,I *ready,
    I *summary,I *q,I *queue,I *queued,I *pending,I *reverse,I *links,I *work) {
    auto grid=cooperative_groups::this_grid();
    I lane=grid.thread_rank(), stride=grid.size();
    if (!lane && !ctl[2] && !q[0]) {
        queue[0]=ctl[0];
        queued[ctl[0]]=1;
        q[0]=1;
    }
    grid.sync();
    for (I step=0;step<steps;++step) {
        I hi=q[0], lo=q[1], tail=q[2], done=q[3], phase=q[4], err=ctl[2];
        grid.sync();
        if (err || phase==2) return;
        if (lo<hi) {
            for (I j=lo+lane;j<hi;j+=stride) {
                I id=queue[j];
                ncc_e4_forest_expand_fact(0,id,T,C,E,chart,terms,scope,accept,
                    state,term,ptr,choices,fs,heads,queued,seen,expanded,head,edges,ctl);
                for (I k=head[id];k>=0;k=edges[4*k+3]) {
                    for (I slot=0;slot<2;++slot) {
                        I child=edges[4*k+1+slot];
                        if (child<0) continue;
                        ++pending[id];
                        I link=2*k+slot;
                        links[2*link]=id;
                        links[2*link+1]=atomicExch((unsigned long long*)(reverse+child),
                                                   (unsigned long long)link);
                        if (!atomicCAS((unsigned long long*)(queued+child),0ULL,1ULL))
                            queue[reserve_slot(q)]=child;
                    }
                }
            }
            if (!lane) q[1]=hi;
        } else if (!phase) {
            for (I j=lane;j<hi;j+=stride)
                if (!pending[queue[j]]) work[reserve_slot(q+2)]=queue[j];
            if (!lane) q[4]=1;
        } else if (done==tail) {
            if (!lane) ctl[2]=4;
            return;
        } else {
            for (I j=done+lane;j<tail;j+=stride) {
                I id=work[j];
                ncc_e4_forest_reduce_fact(0,id,C,E,limit,chart,expanded,head,edges,
                                          kind,role,ready,ready,summary,ctl);
                for (I link=reverse[id];link>=0;link=links[2*link+1]) {
                    I parent=links[2*link];
                    if (atomicAdd((unsigned long long*)(pending+parent),~0ULL)==1)
                        work[reserve_slot(q+2)]=parent;
                }
            }
            if (!lane) {
                q[3]=tail;
                if (tail==hi) q[4]=2;
            }
        }
        grid.sync();
    }
}

// semantic_e/ssa_finalize.py closure: monotone scatter-max over live edges.
// The seed snapshot is immutable for one wave. A chunk publishes to flags,
// so callers never need a host read to choose between ping-pong buffers.
extern "C" __global__ void ncc_live_chunk(
    I steps,I C,I E,I G,const I *dp,const I *pp,const I *ds,const I *dd,
    const I *phi,const unsigned char *active,unsigned *flags,unsigned *scratch,
    unsigned *control,const unsigned *error) {
    auto grid=cooperative_groups::this_grid();
    I lane=grid.thread_rank(), stride=grid.size();
    if (*error || control[0]) return;
    I deps=dp[E], phis=pp[G];
    unsigned *old=flags,*next=scratch;
    for (I wave=0;wave<steps;++wave) {
        if (!lane) control[1]=0;
        for (I i=lane;i<C;i+=stride) next[i]=old[i];
        grid.sync();
        for (I i=lane;i<deps+phis;i+=stride) {
            I src,dst;
            if (i<deps) {
                src=ds[i]; dst=dd[i];
            } else {
                I p=3*(i-deps);
                src=phi[p]; dst=phi[p+2];
                if (!active[src] || !active[dst]) continue;
            }
            if (old[src] && !old[dst]) {
                atomicOr(next+dst,1u);
                atomicOr(control+1,1u);
            }
        }
        grid.sync();
        if (!lane && !control[1]) control[0]=1;
        grid.sync();
        unsigned *tmp=old;old=next;next=tmp;
        if (control[0]) break;
    }
    if (old!=flags)
        for (I i=lane;i<C;i+=stride) flags[i]=old[i];
}
