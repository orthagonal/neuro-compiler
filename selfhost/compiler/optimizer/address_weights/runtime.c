#include "runtime.h"
#include "g4b16c_core.h"
#include "compiler/optimizer/isel_ids_templates/g3c_compact.h"
#include <stdio.h>
#include <stdlib.h>
typedef E2I I;
typedef unsigned U;
int rewrite_address_modes(const E2Runtime*t,const E2SSA*s,E2Result*r,const float*w,const I*guard){
    if(!t||!s||!r||!w||!t->alloc||!t->release||!t->launch||!t->sync)return 1;
    I C=s->C,O=r->O,P=s->P;
    if(s->B!=1||C<1||O<1||P<0||C>1000000)return 1;
    if(O>65535)return 1;
    void*own[20];
    int n=0,rc=0;
#define AL(ty,p,N) ty*p=0;do{rc=t->alloc(t->user,(void**)&p,(size_t)(N)*sizeof(*p));if(rc||!p){if(!rc)rc=1;goto done;}own[n++]=p;}while(0)
#define RUN(name,N,...) do{void*av[]={__VA_ARGS__};rc=t->launch(t->user,#name,(unsigned)(N),1,av);if(rc)goto done;}while(0)
    AL(I,defs,C);
    AL(I,num,C);
    AL(I,uses,C);
    AL(I,refs,C);
    AL(I,prot,C);
    AL(U,obs,O);
    AL(U,bad,1);
    AL(I,q,11*O);
    AL(I,choice,5*O);
    AL(U,drop,O);
    AL(I,total,1);
    AL(I,tile_bound,1);
    AL(I,keep,O);
    AL(I,scan_a,O);
    AL(I,scan_b,O);
    AL(I,prefix,O+1);
    AL(I,oh,O*16);
    AL(I,oo,O*14);
    AL(I,cstats,1);
    I zero=0,one=1,tile=256;
    U uz=0;
    RUN(ncc_e2_fill,C,&C,&O,&defs);
    RUN(ncc_e2_fill,C,&C,&zero,&num);
    RUN(ncc_e2_fill,C,&C,&zero,&uses);
    RUN(ncc_e2_fill,C,&C,&zero,&refs);
    RUN(ncc_e2_fill,C,&C,&zero,&prot);
    RUN(ncc_e2_fill,1,&one,&zero,&total);
    RUN(ncc_e2_fill_u,O,&O,&uz,&obs);
    RUN(ncc_e2_fill_u,1,&one,&uz,&bad);
    RUN(ncc_e2_fill_u,O,&O,&uz,&drop);
    RUN(ncc_bq_mir_counts,O,&C,&O,&r->count,&s->producer,&r->mir_status,&r->headers,&r->operands,&defs,&num,&uses,&obs,&bad);
    RUN(ncc_br_refs,C>P?C:P,&C,&P,&s->counts,&s->args,&s->mem,&s->call,&s->phi,&s->live,&s->producer,&refs,&prot);
RUN(ncc_br_collect,O,&C,&O,&r->count,&s->counts,&s->rows,
        &s->args,&s->live,&s->producer,&r->mir_status,&r->headers,
        &r->operands,&defs,&num,&uses,&refs,&prot,&guard,&q,&total);
    if(getenv("NCC_ADDRESS_DIAGNOSTICS")&&t->read_bytes){
        I tv=0;
        if(t->sync(t->user)==0&&!t->read_bytes(t->user,&tv,total,8))fprintf(stderr,"G4B16C address candidates=%lld\\n",(long long)tv);
    }
    if(getenv("NCC_ADDRESS_DUMP_Q")&&t->read_bytes){
        const char*base=getenv("NCC_ADDRESS_DUMP_Q");
        char path[1024];
        snprintf(path,sizeof path,"%s.q",base);
        I*host=(I*)malloc((size_t)11*O*sizeof(I));
        if(host&&t->sync(t->user)==0&&!t->read_bytes(t->user,host,q,(size_t)11*O*sizeof(I))){
            FILE*f=fopen(path,"wb");
            if(f){
                fwrite(host,sizeof(I),(size_t)11*O,f);
                fclose(f);
            }}
        free(host);
    }/* The frozen selector only reads its total as a <=256 work bound.
 * Slice by MIR row (not data-dependent host decisions), so the number
 * of candidate rows in each invocation is provably <=256. Each q record
 * keeps global IDs and drop[] is shared; commit is still unit-wide. */
    I five=5*O;
    RUN(ncc_e2_fill,five,&five,&zero,&choice);
    if((rc=t->sync(t->user)))goto done;
    if((rc=ncc_g4b16c_select_cuda(O,q,w,choice,drop)))goto done;
    if((rc=t->sync(t->user)))goto done;
    if(getenv("NCC_ADDRESS_DUMP_Q")&&t->read_bytes){
        const char*base=getenv("NCC_ADDRESS_DUMP_Q");
        char path[1024];
        snprintf(path,sizeof path,"%s.choice",base);
        I*host=(I*)malloc((size_t)5*O*sizeof(I));
        if(host&&!t->read_bytes(t->user,host,choice,(size_t)5*O*sizeof(I))){
            FILE*f=fopen(path,"wb");
            if(f){
                fwrite(host,sizeof(I),(size_t)5*O,f);
                fclose(f);
            }}
        free(host);
    }
    if(getenv("NCC_ADDRESS_DIAGNOSTICS")&&t->read_bytes){
        I dq[11]={0},*dc=(I*)malloc((size_t)5*O*sizeof(I));
        U *dd=(U*)malloc((size_t)O*sizeof(U));
        if(dc&&dd&&!t->read_bytes(t->user,dq,q,sizeof dq)&&!t->read_bytes(t->user,dc,choice,(size_t)5*O*sizeof(I))&&!t->read_bytes(t->user,dd,drop,(size_t)O*sizeof(U))){
            I cs=0,cd=0;
            for(I j=0;j<O;j++){
                cs+=dc[5*j]!=0;
                cd+=dd[j]!=0;
            }
fprintf(stderr,"G4B16C model q0=%lld c0=%lld,%lld,%lld,%lld,%lld d0=%u selected=%lld dropped=%lld\\n",
                (long long)dq[0],(long long)dc[0],(long long)dc[1],(long long)dc[2],
                (long long)dc[3],(long long)dc[4],dd[0],(long long)cs,(long long)cd);
        }
        free(dc);
        free(dd);
    }
    if(getenv("NCC_ADDRESS_DIAGNOSTICS")&&t->read_bytes){
        I ao[14]={0};
if(!t->read_bytes(t->user,ao,r->operands,sizeof ao))fprintf(stderr,
            "G4B16C before o0=%lld,%lld,%lld,%lld\\n",(long long)ao[0],
            (long long)ao[1],(long long)ao[2],(long long)ao[3]);
    }
    RUN(ncc_br_commit,O,&O,&r->count,&q,&choice,&drop,&r->headers,&r->operands);
    if(getenv("NCC_ADDRESS_DIAGNOSTICS")&&t->read_bytes){
        I ao[14]={0};
if(!t->sync(t->user)&&!t->read_bytes(t->user,ao,r->operands,sizeof ao))fprintf(stderr,
            "G4B16C commit o0=%lld,%lld,%lld,%lld\\n",(long long)ao[0],
            (long long)ao[1],(long long)ao[2],(long long)ao[3]);
    }
    rc=ncc_g4b16c_keep_cuda(O,r->count,drop,keep);
    if(rc)goto done;
    if((rc=t->sync(t->user)))goto done;
    rc=t->copy(t->user,scan_a,keep,(size_t)O*8);
    if(rc)goto done;
    I mode=0;
    I*sa=scan_a,*sb=scan_b;
    for(I step=1;step<O;step*=2){
        RUN(ncc_e2_scan,O,&O,&step,&mode,&sa,&sb);
        I*st=sa;
        sa=sb;
        sb=st;
    }
    if(sa!=scan_a){
        rc=t->copy(t->user,scan_a,sa,(size_t)O*8);
        if(rc)goto done;
    }
    if((rc=t->copy(t->user,prefix,scan_a,(size_t)O*8)))goto done;
    RUN(ncc_e6_mir_compact,O,&O,&keep,&prefix,&r->headers,&r->operands,&oh,&oo);
    if(getenv("NCC_ADDRESS_DIAGNOSTICS")&&t->read_bytes){
        I kh=0,ks=0,pp=0,oo0[4]={0};
if(!t->sync(t->user)&&!t->read_bytes(t->user,&kh,keep,8)&&!t->read_bytes(t->user,&ks,scan_a,8)&&!t->read_bytes(t->user,&pp,prefix,8)&&!t->read_bytes(t->user,oo0,oo,32))fprintf(stderr,
            "G4B16C compact keep=%lld scan=%lld prefix=%lld oo=%lld,%lld,%lld,%lld\\n",
            (long long)kh,(long long)ks,(long long)pp,(long long)oo0[0],
            (long long)oo0[1],(long long)oo0[2],(long long)oo0[3]);
    }
    if((rc=t->copy(t->user,r->headers,oh,(size_t)O*16*8)))goto done;
    if((rc=t->copy(t->user,r->operands,oo,(size_t)O*14*8)))goto done;
    I NB=s->K+1,NR=C+1;
    RUN(ncc_e6_mir_offsets,NB,&O,&NB,&prefix,&r->count,&r->block_offsets);
    RUN(ncc_e6_mir_offsets,NR,&O,&NR,&prefix,&r->count,&r->row_offsets);
    RUN(ncc_e6_mir_count,O,&O,&prefix,&r->count,&keep,&cstats);
    done:{int e=t->sync(t->user);
        if(!rc)rc=e;
        while(n){
            e=t->release(t->user,own[--n]);
            if(!rc)rc=e;
        }}
    return rc;
}
