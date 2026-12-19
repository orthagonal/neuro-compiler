#include "runtime.h"
typedef E2I I;
#define RUN(n,g,b,...) do{void*args[]={__VA_ARGS__};int rc=t->launch(t->user,#n,(unsigned)(g),(unsigned)(b),args);if(rc)return rc;}while(0)
static int valid(const E2Runtime*t,const ControlFlowGraph*g,const ControlFlowState*s,ControlFlowScratch*w){
    return t&&t->launch&&g&&s&&w&&g->N>0&&g->N<=4097&&g->R>0&&g->R<=1000001&&g->R*g->N<=268435455&&g->V>0&&g->V<=1000000&&g->Q>=0&&g->Q<=268435455&&g->entry>=0&&g->entry<g->N&&g->blocks&&g->rows&&g->values&&(g->Q==0||g->refs)&&g->bank&&s->active&&s->succ&&s->phi&&w->reach[0]&&w->reach[1]&&w->dom[0]&&w->dom[1]&&w->ids&&w->bad&&w->chosen&&w->accepted;
}
static int validate_impl(const E2Runtime*t,const ControlFlowGraph*g,const ControlFlowState*s,ControlFlowScratch*w){
    I N=g->N,R=g->R,V=g->V,Q=g->Q,e=g->entry;
    const I*a=s->active,*suc=s->succ,*p=s->phi,*block=g->blocks,*row=g->rows,*val=g->values,*refs=g->refs;
    I*r=w->reach[0],*r2=w->reach[1],*d=w->dom[0],*d2=w->dom[1];
    unsigned*bad=w->bad;
    RUN(ncc_e14_seed,N*N,1,&N,&e,&a,&r,&d);
    for(I k=0;k<N;k++){
        RUN(ncc_e14_round_init,N*N,1,&N,&e,&a,&r,&r2,&d2);
        RUN(ncc_e14_round_edges,2*N*N,1,&N,&e,&a,&suc,&r,&d,&r2,&d2);
        I*tmp=r;
        r=r2;
        r2=tmp;
        tmp=d;
        d=d2;
        d2=tmp;
    }
    RUN(ncc_e14_blocks,N,1,&N,&R,&e,&a,&suc,&block,&row,&r,&bad);
    RUN(ncc_e14_rows,R,1,&N,&R,&V,&a,&suc,&block,&row,&val,&p,&d,&bad);
    if(Q)RUN(ncc_e14_uses,Q,1,&N,&R,&V,&Q,&a,&row,&val,&refs,&d,&bad);
    return 0;
}
int e14_validate(const E2Runtime*t,const ControlFlowGraph*g,const ControlFlowState*s,ControlFlowScratch*w){
    if(!valid(t,g,s,w))return 1;
    unsigned*bad=w->bad;
    RUN(ncc_e14_clear,1,1,&bad);
    return validate_impl(t,g,s,w);
}
int e14_features(const E2Runtime*t,const ControlFlowGraph*g,const ControlFlowState*s,float*f){
    if(!t||!t->launch||!g||!s||!f||g->N<1||g->N>4097)return 1;
    I N=g->N,e=g->entry;
    const I*a=s->active,*suc=s->succ,*block=g->blocks,*row=g->rows;
    RUN(ncc_e14_features,N,1,&N,&e,&a,&suc,&block,&row,&f);
    return 0;
}
int e14_infer(const E2Runtime*t,I N,I C,const DenseDecisionNetwork*m,const float*x,float*a,float*b,float*y){
    if(!t||!t->launch||!m||!x||!a||!b||!y||N<1||N>4097||(C!=1&&C!=4))return 1;
    I D=128,H=96;
    const float*w0=m->w[0],*b0=m->b[0],*w1=m->w[1],*b1=m->b[1],*w2=m->w[2],*b2=m->b[2];
    RUN(ncc_e8_dense,H,N,&N,&D,&H,&x,&w0,&b0,&a);
    RUN(ncc_e13_relu,H,N,&N,&H,&a,&b);
    RUN(ncc_e8_dense,H,N,&N,&H,&H,&b,&w1,&b1,&a);
    RUN(ncc_e13_relu,H,N,&N,&H,&a,&b);
    RUN(ncc_e8_dense,C,N,&N,&H,&C,&b,&w2,&b2,&y);
    return 0;
}
static int propose(const E2Runtime*t,const ControlFlowGraph*g,const ControlFlowState*s,ControlFlowScratch*w,I requested,I neural,const float*loc,const I*top){
    if(!valid(t,g,s,w)||requested>=g->N||requested< -1||(neural&&(!loc||!top))||!w->proposal.active||!w->proposal.succ||!w->proposal.phi)return 1;
    int rc=e14_validate(t,g,s,w);
    if(rc)return rc;
    I N=g->N,R=g->R,e=g->entry;
    const I*a=s->active,*suc=s->succ,*block=g->blocks,*row=g->rows,*p=s->phi,*bank=g->bank;
    I*ids=w->ids,*chosen=w->chosen,*ao=w->proposal.active,*so=w->proposal.succ,*po=w->proposal.phi;
    unsigned*bad=w->bad;
    RUN(ncc_e14_match,N,1,&N,&e,&a,&suc,&block,&row,&p,&bank,&bad,&ids);
    RUN(ncc_e14_select,1,1,&N,&requested,&neural,&ids,&loc,&top,&chosen);
    I n=N>R*N?N:R*N;
    RUN(ncc_e14_apply,n,1,&N,&R,&a,&suc,&row,&p,&chosen,&ao,&so,&po);
    return validate_impl(t,g,&w->proposal,w);
}
int e14_step(const E2Runtime*t,const ControlFlowGraph*g,const ControlFlowState*s,ControlFlowState*out,ControlFlowScratch*w,I requested,I neural,const float*loc,const I*top){
    if(!out||!out->active||!out->succ||!out->phi)return 1;
    int rc=propose(t,g,s,w,requested,neural,loc,top);
    if(rc)return rc;
    I N=g->N,R=g->R,n=R*N;
    const I*a=s->active,*suc=s->succ,*p=s->phi,*b=w->proposal.active,*v=w->proposal.succ,*q=w->proposal.phi,*chosen=w->chosen;
    I*ao=out->active,*so=out->succ,*po=out->phi,*accepted=w->accepted;
    unsigned*bad=w->bad;
    RUN(ncc_e14_commit,n,1,&N,&R,&a,&suc,&p,&b,&v,&q,&bad,&chosen,&ao,&so,&po,&accepted);
    return 0;
}
int e14_certificate(const E2Runtime*t,const ControlFlowGraph*g,const ControlFlowState*s,const ControlFlowState*target,ControlFlowScratch*w,I requested){
    if(!target||!target->active||!target->succ||!target->phi||requested<0)return 1;
    int rc=propose(t,g,s,w,requested,0,0,0);
    if(rc)return rc;
    I N=g->N,R=g->R;
    const I*a=w->proposal.active,*suc=w->proposal.succ,*p=w->proposal.phi,*b=target->active,*v=target->succ,*q=target->phi;
    unsigned*bad=w->bad;
    RUN(ncc_e14_compare,R*N,1,&N,&R,&a,&suc,&p,&b,&v,&q,&bad);
    const I*chosen=w->chosen;
    RUN(ncc_e14_require_choice,1,1,&chosen,&bad);
    return 0;
}
int e14_replay(const E2Runtime*t,const ControlFlowGraph*g,const ControlFlowState*in,
    ControlFlowState*out,ControlFlowState*ping,ControlFlowScratch*w,I*history,I neural,
    const DenseDecisionNetwork*locator,const DenseDecisionNetwork*selector,float*features,
    float*h0,float*h1,float*loc,float*logits,I*top){
    if(!valid(t,g,in,w)||!out||!ping||!history||(neural&&(!locator||!selector||!features||!h0||!h1||!loc||!logits||!top)))return 1;
    I N=g->N,C=4,K=1;
    const ControlFlowState*cur=in;
    for(I i=0;i<N;i++){
        ControlFlowState*dst=(N-i)%2?out:ping;
        ControlFlowScratch local=*w;
        local.accepted=history+i;
        if(neural){
            int rc=e14_features(t,g,cur,features);
            if(rc)return rc;
            rc=e14_infer(t,N,1,locator,features,h0,h1,loc);
            if(rc)return rc;
            rc=e14_infer(t,N,4,selector,features,h0,h1,logits);
            if(rc)return rc;
            RUN(ncc_e8_top,C,N,&N,&C,&K,&logits,&top);
        }
        int rc=e14_step(t,g,cur,dst,&local,-1,neural,loc,top);
        if(rc)return rc;
        cur=dst;
    }
    return 0;
}
