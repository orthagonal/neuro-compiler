#include "runtime.h"
#include <stdint.h>
#include <limits.h>
int discover_regional_candidates(const E2Runtime*rt,const E2SSA*s,RegionalCandidates*c){
    if(!rt||!rt->alloc||!rt->release||!rt->copy||!rt->launch||!rt->sync||!s||!c||!s->counts||!s->rows||!s->args||!s->mem||!s->live||!s->producer||(s->P&&!s->phi)||!c->op||!c->width||!c->value||!c->ref||!c->count||!c->ids||!c->leaf||!c->reason||!c->meta||!c->keep||!c->prefix)return 1;
    E2I B=s->B,S=s->C,P=s->P;
    int C=c->C;
    if(B<1||B>512||S<1||S>1000000||P<0||P>1000000||C<3||C>32||B*S>INT_MAX/3||B*P>INT_MAX)return 1;
    E2I N=B*S,Q=3*N,PH=B*P;
    E2I *scratch=0,*uses=0,*tmp=0,*in=c->prefix,*out=0;
    int rc=rt->alloc(rt->user,(void**)&scratch,(size_t)Q*40*8);
    if(!rc)rc=rt->alloc(rt->user,(void**)&uses,(size_t)N*8);
    if(!rc)rc=rt->alloc(rt->user,(void**)&tmp,(size_t)Q*8);
    out=tmp;
    if(!rc){
        void*a[]={&N,&uses};
        rc=rt->launch(rt->user,"ncc_e11_clear",(unsigned)N,1,a);
    }
    if(!rc){
        void*a[]={&B,&S,(void*)&s->counts,(void*)&s->args,(void*)&s->mem,(void*)&s->live,(void*)&s->producer,&uses};
        rc=rt->launch(rt->user,"ncc_e11_uses",(unsigned)N,1,a);
    }
    if(!rc&&PH){
        void*a[]={&B,&S,&P,(void*)&s->counts,(void*)&s->phi,(void*)&s->live,(void*)&s->producer,&uses};
        rc=rt->launch(rt->user,"ncc_e11_phi_uses",(unsigned)PH,1,a);
    }
    if(!rc){
        void*a[]={&B,&S,&C,(void*)&s->counts,(void*)&s->rows,(void*)&s->args,(void*)&s->mem,(void*)&s->live,(void*)&s->producer,&c->op,&c->width,&c->value,&c->ref,&c->count,&c->ids,&c->leaf,&c->reason,&scratch};
        rc=rt->launch(rt->user,"ncc_e11_regions",(unsigned)Q,1,a);
    }
    if(!rc){
        void*a[]={&B,&S,&C,(void*)&s->rows,&uses,&c->op,&c->ref,&c->count,&c->ids,&c->reason,&c->meta,&c->keep,&c->prefix};
        rc=rt->launch(rt->user,"ncc_e11_boundary",(unsigned)Q,1,a);
    }
    for(E2I step=1;step<Q&&!rc;step*=2){
        void*a[]={&Q,&step,&in,&out};
        rc=rt->launch(rt->user,"ncc_e11_scan",(unsigned)Q,1,a);
        E2I*t=in;
        in=out;
        out=t;
    }
    if(!rc&&in!=c->prefix)rc=rt->copy(rt->user,c->prefix,in,(size_t)Q*8);
    int r=rt->sync(rt->user);
    if(!rc)rc=r;
    if(tmp){
        r=rt->release(rt->user,tmp);
        if(!rc)rc=r;
    }
    if(uses){
        r=rt->release(rt->user,uses);
        if(!rc)rc=r;
    }
    if(scratch){
        r=rt->release(rt->user,scratch);
        if(!rc)rc=r;
    }
    return rc;
}
int gather_regional_candidates(const E2Runtime*rt,E2I Q,const RegionalCandidates*c,E2I start,PackedMachineGraph*g,unsigned*eligible,E2I*slot){
    if(!rt||!rt->launch||!c||!g||!eligible||!slot||!c->prefix||!c->op||!c->width||!c->value||!c->ref||!c->count||!g->op||!g->width||!g->value||!g->refs||!g->count||Q<1||Q>INT_MAX||start<0||start>Q||g->B<1||g->B>512||c->C<3||c->C>32||g->C!=c->C||(long long)g->B*g->C*g->C*18>8000000)return 1;
    int C=c->C,G=g->B;
    void*a[]={&Q,&C,&start,&G,(void*)&c->prefix,(void*)&c->op,(void*)&c->width,(void*)&c->value,(void*)&c->ref,(void*)&c->count,&g->op,&g->width,&g->value,&g->refs,&g->count,&eligible,&slot};
    return rt->launch(rt->user,"ncc_e11_gather",(unsigned)G,1,a);
}
