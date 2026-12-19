if(!rt||!s||!r||!rt->alloc||!rt->release||!rt->copy||!rt->launch||!rt->sync)return 1;
memset(r,0,sizeof *r);
I B=s->B,C=s->C,E=s->E,K=s->K,F=s->F,G=s->G,P=s->P,O=s->O;
if(B<1||B>65535||C<1||C>1000000||E<0||E>C||K<1||K>4096||F<1||F>C||G<0||G>1000000||P<0||P>1000000||O<1||O>4000000||passes<1||passes>10||!s->rows||!s->args||!s->counts||!s->targets||!s->mem||!s->call||!s->live||!s->producer||!s->blocks||(E&&!s->order)||(G&&!s->edges)||(P&&!s->phi))return 1;
I V=3*C,W=(V+31)/32,R=V+C+P,L=R>O?R:O;
if(K>L)L=K;
if(C>L)L=C;
if(B*K*W>32000000||B*L>32000000)return 1;
r->B=B;
r->C=C;
r->O=O;
r->K=K;
r->F=F;
r->P=P;
r->V=V;
r->W=W;
r->R=R;
const I *counts=s->counts,*rows=s->rows,*args=s->args,*targets=s->targets,*mem=s->mem,*call=s->call,*order=s->order,*edges=s->edges,*blocks=s->blocks,*phi=s->phi;
const unsigned char *live=s->live;
const U *producer=s->producer;
I *rank=PTR(I,B*C),*keys=PTR(I,B*L),*length=PTR(I,B*C),*param=PTR(I,
    B*F*32),*sorted=PTR(I,B*L),*perm=PTR(I,B*L),*tmp=PTR(I,B*L),*ptmp=PTR(I,
    B*L),*gather=PTR(I,B*L),*scanout=PTR(I,B*L),*scanbuf=PTR(I,B*L);
I *headers=NULL,*operands=NULL,*abi=r->abi=PTR(I,B*C*32),*total=r->count=PTR(I,
    B),*blockoff=r->block_offsets=PTR(I,B*(K+1)),*roworder=r->row_order=PTR(I,
    B*C),*rowoff=r->row_offsets=PTR(I,B*(C+1));
U *ms=r->mir_status=PTR(U,B),*errors=PTR(U,B);
fill_u(rt,r,B,1,0,ms);
fill_u(rt,r,B,1,0,errors);
fill(rt,r,B,C,-1,rank);
fill(rt,r,B,F*32,0,param);
fill(rt,r,B,C*32,-1,abi);
RUN(ncc_e2_mir_rank_events,E,B,&C,&E,&counts,&order,&producer,&rank,&ms);
RUN(ncc_e2_mir_plan_rows,C,B,&C,&E,&K,&F,&counts,&rows,&args,&live,&targets,&call,&rank,&producer,&keys,&length,&param,&ms);
sort(rt,r,B,C,keys,sorted,perm,tmp,ptmp);
copy(rt,r,roworder,perm,(size_t)B*C*8);
RUN(ncc_e2_gather,C,B,&C,&length,&perm,&gather);
exclusive(rt,r,B,C,gather,rowoff,scanout,scanbuf);
 /* Exact initial MIR row count is already produced by the device scan.
  * Use only scalar capacity metadata. Keep the original allocation contract
  * for small, batched and non-Win64 paths. Never truncate a learned pass. */
E2SSA sized=*s;
if(win64&&B==1&&O>65535&&rt->read_capacity&&!r->error){
    I actual=0,upper=O;
    int rc=rt->read_capacity(rt->user,&actual,rowoff+C);
    if(rc||actual<0||actual>upper){
        fprintf(stderr,"initial MIR capacity rejected rc=%d actual=%lld upper=%lld\n",rc,actual,upper);
        r->error=rc?rc:1;
    }
    else{
        O=actual?actual:1;
        sized.O=O;
        s=&sized;
        r->O=O;
        if(getenv("NCC_DIAGNOSTIC_STAGES"))fprintf(stderr,"initial MIR capacity: %lld -> %lld rows\n",upper,O);
    }
}
if(!r->error&&schedule&&O>65535/B){
    fprintf(stderr,"R11 MIR candidate capacity exceeds current launch limit: O=%lld B=%lld\n",O,B);
    r->error=1;
}
headers=r->headers=PTR(I,B*O*16);
operands=r->operands=PTR(I,B*O*14);
RUN(ncc_e2_block_offsets,K+1,B,&C,&K,&sorted,&rowoff,&blockoff);
RUN(ncc_e2_mir_expand_rows,C,B,&C,&E,&F,&O,&counts,&rows,
    &args,&live,&targets,&mem,&call,&perm,&rowoff,&param,&producer,
    &headers,&operands,&abi,&ms,&errors);
RUN(ncc_e2_mir_finalize,B,1,&B,&C,&O,&rowoff,&producer,&ms,&errors,&total);
capture_mir_stage(rt,"initial",headers,operands,total,O);
