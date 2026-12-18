#include "compiler/shared/device_abi/pipeline.h"
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
typedef E2I I;typedef unsigned U;
#define PTR(T,n) ((T*)reserve(rt,r,(size_t)(n),sizeof(T)))
static void *reserve(const E2Runtime *rt,E2Result *r,size_t n,size_t s){void *p=0;if(r->error)return 0;if(!n)n=1;if(n>SIZE_MAX/s||r->allocation_count>=128||n*s>SIZE_MAX-r->allocated){r->error=1;return 0;}int rc=rt->alloc(rt->user,&p,n*s);if(rc||!p){r->error=rc?rc:1;return 0;}r->allocated+=n*s;r->allocations[r->allocation_count++]=p;return p;}
static void launch(const E2Runtime *rt,E2Result *r,const char *name,I n,I b,void **a){if(r->error||!n)return;if(n<0||n>INT_MAX||b<1||b>65535){r->error=1;return;}r->error=rt->launch(rt->user,name,(unsigned)n,(unsigned)b,a);r->launches++;if(r->error&&getenv("NCC_LIBRARY_TRACE_DIR"))fprintf(stderr,"native GPU kernel %s failed rc=%d lanes=%lld batch=%lld\n",name,r->error,(long long)n,(long long)b);}
/* Arguments are scalar capacity metadata and opaque device addresses only. */
#define RUN(name,n,b,...) do {void *aa[]={__VA_ARGS__};launch(rt,r,#name,n,b,aa);} while(0)
static void copy(const E2Runtime *rt,E2Result *r,void *d,const void *s,size_t n){if(!r->error&&n)r->error=rt->copy(rt->user,d,s,n);}
static void fill(const E2Runtime *rt,E2Result *r,I B,I N,I value,I *out){RUN(ncc_e2_fill,N,B,&N,&value,&out);}
static void fill_u(const E2Runtime *rt,E2Result *r,I B,I N,U value,U *out){RUN(ncc_e2_fill_u,N,B,&N,&value,&out);}
static void sort(const E2Runtime *rt,E2Result *r,I B,I N,const I *keys,I *sorted,I *perm,I *scratch,I *pscratch){I *a=sorted,*b=scratch,*p=perm,*q=pscratch;copy(rt,r,a,keys,(size_t)B*N*8);RUN(ncc_e2_iota,N,B,&N,&p);for(I w=1;w<N;w*=2){RUN(ncc_e2_merge,N,B,&N,&w,&a,&p,&b,&q);I *t=a;a=b;b=t;t=p;p=q;q=t;}if(a!=sorted){copy(rt,r,sorted,a,(size_t)B*N*8);copy(rt,r,perm,p,(size_t)B*N*8);}}
static void scan(const E2Runtime *rt,E2Result *r,I B,I N,int mode,const I *input,I *out,I *scratch){I *a=out,*b=scratch;copy(rt,r,a,input,(size_t)B*N*8);for(I step=1;step<N;step*=2){RUN(ncc_e2_scan,N,B,&N,&step,&mode,&a,&b);I *t=a;a=b;b=t;}if(a!=out)copy(rt,r,out,a,(size_t)B*N*8);}
static void exclusive(const E2Runtime *rt,E2Result *r,I B,I N,const I *in,I *out,I *tmp,I *scratch){scan(rt,r,B,N,0,in,tmp,scratch);RUN(ncc_e2_exclusive,N+1,B,&N,&tmp,&out);}
int e2_release(const E2Runtime *rt,E2Result*r){int rc=rt->sync(rt->user);while(r->allocation_count){int x=rt->release(rt->user,r->allocations[--r->allocation_count]);if(!rc)rc=x;}return rc;}
int e2_run(const E2Runtime *rt,const E2SSA*s,int passes,E2Result*r){
 if(!rt||!s||!r||!rt->alloc||!rt->release||!rt->copy||!rt->launch||!rt->sync)return 1;
 memset(r,0,sizeof *r);I B=s->B,C=s->C,E=s->E,K=s->K,F=s->F,G=s->G,P=s->P,O=s->O;
 if(B<1||B>65535||C<1||C>1000000||E<0||E>C||K<1||K>4096||F<1||F>C||G<0||G>1000000||P<0||P>1000000||O<1||O>4000000||passes<1||passes>8||!s->rows||!s->args||!s->counts||!s->targets||!s->mem||!s->call||!s->live||!s->producer||!s->blocks||(E&&!s->order)||(G&&!s->edges)||(P&&!s->phi))return 1;
 I V=3*C,W=(V+31)/32,R=V+C+P,L=R>O?R:O;if(K>L)L=K;if(C>L)L=C;if(B*K*W>32000000||B*L>32000000)return 1;
 r->B=B;r->C=C;r->O=O;r->K=K;r->F=F;r->P=P;r->V=V;r->W=W;r->R=R;
 const I *counts=s->counts,*rows=s->rows,*args=s->args,*targets=s->targets,*mem=s->mem,*call=s->call,*order=s->order,*edges=s->edges,*blocks=s->blocks,*phi=s->phi;const unsigned char *live=s->live;const U *producer=s->producer;
 I *rank=PTR(I,B*C),*keys=PTR(I,B*L),*length=PTR(I,B*C),*param=PTR(I,B*F*32),*sorted=PTR(I,B*L),*perm=PTR(I,B*L),*tmp=PTR(I,B*L),*ptmp=PTR(I,B*L),*gather=PTR(I,B*L),*scanout=PTR(I,B*L),*scanbuf=PTR(I,B*L);
 I *headers=r->headers=PTR(I,B*O*16),*operands=r->operands=PTR(I,B*O*14),*abi=r->abi=PTR(I,B*C*32),*total=r->count=PTR(I,B),*blockoff=r->block_offsets=PTR(I,B*(K+1)),*roworder=r->row_order=PTR(I,B*C),*rowoff=r->row_offsets=PTR(I,B*(C+1));U *ms=r->mir_status=PTR(U,B),*errors=PTR(U,B);
 fill_u(rt,r,B,1,0,ms);fill_u(rt,r,B,1,0,errors);fill(rt,r,B,C,-1,rank);fill(rt,r,B,F*32,0,param);fill(rt,r,B,C*32,-1,abi);
 RUN(ncc_e2_mir_rank_events,E,B,&C,&E,&counts,&order,&producer,&rank,&ms);
 RUN(ncc_e2_mir_plan_rows,C,B,&C,&E,&K,&F,&counts,&rows,&args,&live,&targets,&call,&rank,&producer,&keys,&length,&param,&ms);
 sort(rt,r,B,C,keys,sorted,perm,tmp,ptmp);copy(rt,r,roworder,perm,(size_t)B*C*8);
 RUN(ncc_e2_gather,C,B,&C,&length,&perm,&gather);exclusive(rt,r,B,C,gather,rowoff,scanout,scanbuf);
 RUN(ncc_e2_block_offsets,K+1,B,&C,&K,&sorted,&rowoff,&blockoff);
 RUN(ncc_e2_mir_expand_rows,C,B,&C,&E,&F,&O,&counts,&rows,&args,&live,&targets,&mem,&call,&perm,&rowoff,&param,&producer,&headers,&operands,&abi,&ms,&errors);
 RUN(ncc_e2_mir_finalize,B,1,&B,&C,&O,&rowoff,&producer,&ms,&errors,&total);
 /* RA counts are copied from the existing device AoS counts. */
 I *rcount=PTR(I,B*3);RUN(ncc_e2_ra_counts,B,1,&B,&counts,&rcount);
 I *begin=r->begin=PTR(I,B*V),*end=r->end=PTR(I,B*V),*owner=r->owner=PTR(I,B*V),*bank=r->bank=PTR(I,B*V),*width=r->width=PTR(I,B*V),*block=PTR(I,B*V),*defpos=PTR(I,B*V),*first=PTR(I,B*K),*last=PTR(I,B*K),*objsize=PTR(I,B*C),*objowner=PTR(I,B*C),*degrees=PTR(I,B*K),*cursor=PTR(I,B*K),*ptr=PTR(I,B*(K+1)),*succ=PTR(I,B*(G?G:1));
 U *status=r->ra_status=PTR(U,B),*use=PTR(U,B*K*W),*defs=PTR(U,B*K*W),*eu=PTR(U,B*K*W),*li=r->live_in=PTR(U,B*K*W),*lo=r->live_out=PTR(U,B*K*W),*alt=PTR(U,B*K*W);
 fill_u(rt,r,B,1,0,status);fill_u(rt,r,B,1,0,errors);fill(rt,r,B,V,LLONG_MAX,begin);fill(rt,r,B,V,0,end);fill(rt,r,B,V,-1,owner);fill(rt,r,B,V,-1,block);fill(rt,r,B,V,0,bank);fill(rt,r,B,V,0,width);
 RUN(ncc_e2_first_last,K,B,&K,&blockoff,&first,&last);fill(rt,r,B,C,0,objsize);fill(rt,r,B,C,-1,objowner);fill(rt,r,B,K,0,degrees);fill(rt,r,B,K,0,cursor);fill_u(rt,r,B,K*W,0,use);fill_u(rt,r,B,K*W,0,defs);fill_u(rt,r,B,K*W,0,eu);fill_u(rt,r,B,K*W,0,li);fill_u(rt,r,B,K*W,0,lo);fill_u(rt,r,B,K*W,0,alt);
 RUN(ncc_e2_ra_definitions,O,B,&O,&V,&K,&F,&total,&headers,&producer,&ms,&status,&begin,&end,&owner,&block,&bank,&width,&first,&last,&objsize,&objowner);copy(rt,r,defpos,begin,(size_t)B*V*8);
 RUN(ncc_e2_ra_uses,O*32,B,&C,&O,&V,&K,&W,&total,&headers,&operands,&args,&defpos,&block,&producer,&ms,&status,&begin,&end,&use,&defs,&objsize,&objowner,&errors);
 RUN(ncc_e2_ra_edge_count,G,B,&G,&K,&rcount,&edges,&blocks,&producer,&ms,&status,&degrees,&errors);RUN(ncc_e2_ra_merge,B,1,&B,&status,&errors);
 exclusive(rt,r,B,K,degrees,ptr,scanout,scanbuf);RUN(ncc_e2_ra_edge_scatter,G,B,&G,&K,&rcount,&edges,&ptr,&cursor,&succ,&producer,&ms,&status);
 RUN(ncc_e2_ra_phi_uses,P,B,&P,&C,&V,&K,&W,&rcount,&phi,&rows,&live,&defpos,&first,&last,&producer,&ms,&status,&begin,&end,&eu,&errors);RUN(ncc_e2_ra_merge,B,1,&B,&status,&errors);
 U *old=li,*next=alt;for(I i=0;i<=K;i++){RUN(ncc_e2_ra_live_round,K*W,B,&K,&G,&W,&ptr,&succ,&use,&defs,&eu,&producer,&ms,&status,&old,&next,&lo);if(i==K)RUN(ncc_e2_ra_live_check,K*W,B,&K,&W,&old,&next,&producer,&ms,&status,&errors);U*t=old;old=next;next=t;}
 if(old!=li)copy(rt,r,li,old,(size_t)B*K*W*4);RUN(ncc_e2_ra_merge,B,1,&B,&status,&errors);RUN(ncc_e2_ra_interval_hulls,V,B,&K,&V,&W,&li,&lo,&first,&last,&owner,&begin,&end);
 I *calls=PTR(I,B*(O+1)),*home=r->home=PTR(I,B*V),*endkeys=PTR(I,B*V),*candidate=PTR(I,B*V),*cross=PTR(I,B*V),*existing=PTR(I,B*V),*prefix=PTR(I,B*V),*suffix=PTR(I,B*V);
 RUN(ncc_e2_call_flags,O,B,&O,&total,&headers,&gather);exclusive(rt,r,B,O,gather,calls,scanout,scanbuf);fill(rt,r,B,V,-1,home);
 for(I i=0;i<passes;i++){RUN(ncc_e2_ra_candidates,V,B,&i,&O,&V,&begin,&end,&owner,&bank,&home,&calls,&producer,&ms,&status,&keys,&endkeys,&candidate,&cross,&existing);sort(rt,r,B,V,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_gather,V,B,&V,&endkeys,&perm,&gather);scan(rt,r,B,V,1,gather,prefix,scanbuf);RUN(ncc_e2_gather,V,B,&V,&existing,&perm,&gather);scan(rt,r,B,V,2,gather,suffix,scanbuf);RUN(ncc_e2_ra_choose,V,B,&O,&V,&perm,&sorted,&prefix,&suffix,&endkeys,&begin,&owner,&candidate,&home);}
 I *sizes=PTR(I,B*R),*offset=PTR(I,B*(R+1)),*base=PTR(I,B*F),*objfirst=PTR(I,B*F),*record=r->record=PTR(I,B*R),*frame=r->frame=PTR(I,B*F),*saved=r->saved=PTR(I,B*F),*moves=r->moves=PTR(I,B*P*8);unsigned char *tied=r->tied=PTR(unsigned char,B*O),*mask=r->move_mask=PTR(unsigned char,B*P),*valid=r->valid=PTR(unsigned char,B);
 RUN(ncc_e2_ra_layout_records,R,B,&C,&V,&P,&F,&R,&owner,&home,&objsize,&objowner,&phi,&rows,&live,&rcount,&keys,&sizes);sort(rt,r,B,R,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_gather,R,B,&R,&sizes,&perm,&gather);exclusive(rt,r,B,R,gather,offset,scanout,scanbuf);fill(rt,r,B,F,0,base);fill(rt,r,B,F,-1,objfirst);fill(rt,r,B,F,0,frame);fill(rt,r,B,F,0,saved);fill(rt,r,B,R,-1,record);
 RUN(ncc_e2_ra_group_starts,R,B,&C,&V,&R,&F,&sorted,&offset,&base,&objfirst);RUN(ncc_e2_ra_layout_finish,(R>O?R:O),B,&C,&V,&P,&F,&R,&O,&K,&perm,&sorted,&offset,&base,&objfirst,&home,&owner,&headers,&operands,&total,&phi,&rows,&rcount,&producer,&ms,&status,&record,&frame,&saved,&tied,&moves,&mask);
 RUN(ncc_e2_ra_valid,B,1,&B,&producer,&ms,&status,&valid);
 /* Count / scan / write physical MIR. All phi snapshots and commits are
  * ordered by the original edge/task keys. No CPU access to selected homes. */
 I GG=G?G:1,T=2*P+GG,H=8*O+104*C+4*P+GG; r->Gphys=GG;r->H=H;
 if(B*H>8947848||B*T>32000000){r->error=1;}
 I *edge_routes=r->edge_routes=PTR(I,B*GG*2),*edgekeys=PTR(I,B*GG),*sortededges=PTR(I,B*GG),*edgeperm=PTR(I,B*GG),*edge_active=r->edge_active=PTR(I,B*GG),*edgeoff=PTR(I,B*(GG+1));
 I LL=T>GG?T:GG;if(O>LL)LL=O;I *rwtmp=PTR(I,B*LL),*rwptmp=PTR(I,B*LL),*rwscan=PTR(I,B*LL),*rwscanbuf=PTR(I,B*LL),*rwlen=PTR(I,B*T),*taskkeys=PTR(I,B*T),*sortedtasks=PTR(I,B*T),*taskperm=PTR(I,B*T),*taskoff=PTR(I,B*(T+1)),*bodylen=PTR(I,B*O),*bodyoff=PTR(I,B*(O+1));
 I *ph=r->phys_headers=PTR(I,B*H*16),*pa=r->phys_operands=PTR(I,B*H*14),*pn=r->phys_count=PTR(I,B),*pb=r->phys_blocks=PTR(I,B*(K+GG+1)),*pf=r->phys_functions=PTR(I,B*(K+GG));unsigned char *pv=r->phys_valid=PTR(unsigned char,B),*active=r->active_blocks=PTR(unsigned char,B*(K+GG));I *bscratch=PTR(I,B*O*30),*escratch=PTR(I,B*T*16),*estate=PTR(I,B*T);
 fill(rt,r,B,GG*2,-1,edge_routes);if(G)copy(rt,r,edge_routes,edges,(size_t)B*G*2*8);fill(rt,r,B,GG,0,edge_active);fill_u(rt,r,B,1,0,errors);
 RUN(ncc_e2_rw_edge_keys,GG,B,&GG,&K,&rcount,&edge_routes,&valid,&edgekeys);sort(rt,r,B,GG,edgekeys,sortededges,edgeperm,rwtmp,rwptmp);
 RUN(ncc_e2_rw_edge_plan,T,B,&C,&V,&K,&GG,&P,&T,&phi,&rows,&rcount,&mask,&home,&sortededges,&edgeperm,&valid,&taskkeys,&rwlen,&edge_active,&errors);RUN(ncc_e2_rw_edge_jumps,GG,B,&GG,&P,&T,&edge_active,&taskkeys,&rwlen);
 sort(rt,r,B,T,taskkeys,sortedtasks,taskperm,rwtmp,rwptmp);RUN(ncc_e2_gather,T,B,&T,&rwlen,&taskperm,&rwtmp);exclusive(rt,r,B,T,rwtmp,taskoff,rwscan,rwscanbuf);RUN(ncc_e2_edge_offsets,GG+1,B,&GG,&P,&T,&sortedtasks,&taskoff,&edgeoff);
 for(int emit=0;emit<2;emit++){RUN(ncc_e2_rw_body_pass,O,B,&C,&O,&V,&K,&GG,&R,&H,&total,&headers,&operands,&home,&bank,&width,&record,&rows,&args,&abi,&sortededges,&edgeperm,&edgeoff,&valid,&bodyoff,&bodylen,&ph,&pa,&errors,&emit,&bscratch);if(!emit)exclusive(rt,r,B,O,bodylen,bodyoff,rwscan,rwscanbuf);}
 RUN(ncc_e2_rw_edge_emit,T,B,&C,&V,&K,&GG,&P,&R,&T,&O,&H,&taskperm,&taskoff,&bodyoff,&phi,&rows,&edge_routes,&blocks,&home,&bank,&width,&record,&sortedtasks,&valid,&ph,&pa,&errors,&escratch,&estate,&mask);
 RUN(ncc_e2_rw_finish,(K>GG?K:GG)+1,B,&B,&O,&H,&K,&GG,&T,&bodyoff,&taskoff,&blockoff,&edgeoff,&edge_routes,&blocks,&valid,&errors,&pn,&pv,&pb,&pf,&status);RUN(ncc_e2_active_blocks,K+GG,B,&K,&GG,&rcount,&edge_active,&active);
 if(r->error){int err=r->error;e2_release(rt,r);return err;}return 0;
}
int e2_machine_release(const E2Runtime *rt,E2Machine*m){return e2_release(rt,&m->storage);}
int e2_machine_run(const E2Runtime*rt,const E2SSA*s,const E2Result*src,const E2MachineSymbols*sy,I N,I M,I TEXT,int rounds,E2Machine*m){
 if(!rt||!s||!src||!sy||!sy->references||!sy->functions||!m||N<1||N>src->H||M<1||M>2000000||TEXT<1||TEXT>32000000||rounds<1||rounds>128)return 1;
 memset(m,0,sizeof *m);E2Result*r=&m->storage;I B=src->B,H=src->H,F=src->F,K=src->K+src->Gphys,K0=src->K,T=N+F,L=T>M?T:M;if(F>L)L=F;if(B*L>8000000||B*TEXT>64000000)return 1;m->B=B;m->N=N;m->M=M;m->F=F;m->K=K;m->TEXT=TEXT;
 I *keys=PTR(I,B*T),*length=PTR(I,B*T),*sorted=PTR(I,B*T),*perm=PTR(I,B*T),*tmp=PTR(I,B*L),*ptmp=PTR(I,B*L),*gather=PTR(I,B*L),*scanout=PTR(I,B*L),*scanbuf=PTR(I,B*L),*offs=PTR(I,B*(T+1));
 I *h=m->headers=PTR(I,B*M*8),*a=m->operands=PTR(I,B*M*21),*n=m->count=PTR(I,B),*rowmap=PTR(I,B*(N+1)),*labels=PTR(I,B*N*4),*blockmap=PTR(I,B*K),*ranges=PTR(I,B*(F+1)),*entry=PTR(I,B*F),*first=PTR(I,B*F),*firstblock=PTR(I,B*F),*nf=PTR(I,B),*scratch=PTR(I,B*T*5);U*status=m->status=PTR(U,B);unsigned char *valid=m->valid=PTR(unsigned char,B);
 const I *pc=src->phys_count,*ph=src->phys_headers,*pa=src->phys_operands,*frame=src->frame,*saved=src->saved,*blocks=s->blocks,*counts=s->counts,*physblocks=src->phys_blocks,*refs=sy->references,*fnmap=sy->functions;
 fill_u(rt,r,B,1,0,status);copy(rt,r,valid,src->phys_valid,B);if(sy->valid&&sy->status){const U*ss=sy->status;const unsigned char*sv=sy->valid;RUN(ncc_e2_symbol_valid,B,1,&B,&ss,&sv,&valid,&status);}RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);RUN(ncc_e2_machine_counts,B,1,&B,&counts,&nf);fill(rt,r,B,F,K0,entry);fill(rt,r,B,F,N,first);
 RUN(ncc_e2_machine_entry,K0,B,&K0,&F,&counts,&blocks,&valid,&entry);RUN(ncc_e2_machine_first,N,B,&N,&H,&F,&pc,&ph,&valid,&first);RUN(ncc_e2_machine_first_block,F,B,&N,&H,&K0,&F,&first,&ph,&entry,&firstblock);
 int probes=0;
 for(int emit=0;emit<2;emit++){
  RUN(ncc_e2_lower_pass_scalar,T,B,&N,&H,&F,&T,&M,&pc,&ph,&pa,&nf,&frame,&saved,&refs,&fnmap,&valid,&keys,&length,&perm,&offs,&h,&a,&rowmap,&labels,&status,&entry,&firstblock,&emit,&scratch,&probes);
  if(!emit){sort(rt,r,B,T,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_gather,T,B,&T,&length,&perm,&gather);exclusive(rt,r,B,T,gather,offs,scanout,scanbuf);RUN(ncc_e2_machine_ranges,F+1,B,&N,&T,&F,&sorted,&offs,&ranges,&n);RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);fill(rt,r,B,N+1,-1,rowmap);fill(rt,r,B,N*4,-1,labels);}
 }
 RUN(ncc_e2_machine_sentinel,B,1,&B,&N,&pc,&n,&rowmap,&valid);RUN(ncc_e2_machine_blockmap,K,B,&N,&K,&physblocks,&rowmap,&blockmap);RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);
 unsigned char *wide=PTR(unsigned char,B*M*15),*shorter=PTR(unsigned char,B*M*15),*iswide=PTR(unsigned char,B*M);I *ll=PTR(I,B*M),*sl=PTR(I,B*M),*target=PTR(I,B*M),*sym=PTR(I,B*M),*reloc=PTR(I,B*M),*fix=PTR(I,B*M),*flag=PTR(I,B*M),*offset=PTR(I,B*M);int *cursor=PTR(int,B*M);
 RUN(ncc_e2_encode_rows,M,B,&M,&K,&N,&n,&h,&a,&blockmap,&labels,&valid,&wide,&shorter,&ll,&sl,&target,&sym,&reloc,&fix,&iswide,&flag,&status,&cursor);RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);
 I *inc=scanout;for(int round=0;round<=rounds;round++){
  RUN(ncc_e2_encode_lengths,M,B,&M,&n,&ll,&sl,&iswide,&valid,&scanout);I *x=scanout,*y=scanbuf;for(I step=1;step<M;step*=2){RUN(ncc_e2_encode_scan,M,B,&M,&step,&n,&h,&x,&y);I *v=x;x=y;y=v;}inc=x;RUN(ncc_e2_encode_offsets,M,B,&M,&n,&ll,&sl,&iswide,&inc,&offset);int final=round==rounds;RUN(ncc_e2_encode_relax,M,B,&M,&n,&h,&ll,&sl,&target,&offset,&valid,&iswide,&status,&final);
 }
 RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);I *size=m->fn_size=PTR(I,B*F),*padded=PTR(I,B*F),*base=m->fn_offsets=PTR(I,B*(F+1)),*prefix=m->rel_prefix=PTR(I,B*(M+1)),*rela=m->relocations=PTR(I,B*M*4);unsigned char*text=m->text=PTR(unsigned char,B*TEXT);
 RUN(ncc_e2_encode_sizes,F,B,&M,&F,&ranges,&inc,&valid,&size,&padded);exclusive(rt,r,B,F,padded,base,scanout,scanbuf);exclusive(rt,r,B,M,flag,prefix,scanout,scanbuf);unsigned char nop=0x90;RUN(ncc_e2_fill_bytes,TEXT,B,&TEXT,&nop,&text);
 RUN(ncc_e2_encode_text,M*15,B,&M,&F,&TEXT,&n,&h,&ll,&sl,&iswide,&wide,&shorter,&target,&offset,&base,&sym,&reloc,&fix,&prefix,&valid,&text,&rela,&status);RUN(ncc_e2_encode_validate,B,1,&B,&M,&n,&valid,&status);
 if(r->error){int err=r->error;e2_release(rt,r);return err;}return 0;
}
int e2_symbols_release(const E2Runtime*rt,E2Symbols*s){return e2_release(rt,&s->storage);}
int e2_symbols_run(const E2Runtime*rt,const E2SSA*s,const E2Result*src,const E2SymbolInput*in,I N,E2Symbols*sy){
 if(!rt||!s||!src||!in||!sy||N<1||N>src->H||in->G<0||in->NR<0||in->AC<0||in->SC<0||in->Q<0||in->L<8||in->L>4096||in->DC<0||in->D<1||in->DC>in->D||in->D>32000000||!in->data_counts||!in->origins||(!in->has_names&&(!in->ast||!in->source||!in->AC||!in->SC))||(in->G&&!in->globals)||(in->NR&&!in->datarel)||(in->DC&&!in->raw_data)||(in->has_names&&(!in->fn_names||!in->fn_bind))||(in->Q&&(!in->origin_ids||!in->origin_names)))return 1;
 memset(sy,0,sizeof *sy);E2Result*r=&sy->storage;I B=src->B,H=src->H,F=src->F,G=in->G,NR=in->NR,AC=in->AC,SC=in->SC,Q=in->Q,L=in->L,DC=in->DC,D=in->D,S=F+G+N+NR,max=S>G?S:G;if(NR>max)max=NR;if(B*max>8000000||B*S*L>64000000||B*D>64000000)return 1;sy->S=S;sy->N=N;sy->G=G;sy->NR=NR;sy->L=L;sy->D=D;
 I *counts=sy->counts=PTR(I,B*5),*meta=sy->meta=PTR(I,B*S*8),*len=PTR(I,B*S),*hash=PTR(I,B*S),*sorted=PTR(I,B*max),*perm=PTR(I,B*max),*tmp=PTR(I,B*max),*ptmp=PTR(I,B*max),*work=PTR(I,B*max),*scanout=PTR(I,B*max),*scanbuf=PTR(I,B*max),*infos=PTR(I,B*7),*canon=PTR(I,B*S),*head=sy->head=PTR(I,B*S),*locals=sy->locals=PTR(I,B*(S+1)),*globals=sy->globals=PTR(I,B*(S+1)),*str=sy->stringprefix=PTR(I,B*(S+1)),*namesp=sy->nameprefix=PTR(I,B*(S+1)),*map=sy->map=PTR(I,B*S),*fnmap=sy->fnmap=PTR(I,B*F),*refs=sy->refs=PTR(I,B*N),*align=sy->alignment=PTR(I,B);unsigned char *names=sy->names=PTR(unsigned char,B*S*L),*data=sy->data=PTR(unsigned char,B*D),*valid=sy->valid=PTR(unsigned char,B);U*status=sy->status=PTR(U,B);
 const I *scount=s->counts,*pc=src->phys_count,*ph=src->phys_headers,*pa=src->phys_operands,*dc=in->data_counts,*g=in->globals,*origins=in->origins,*dr=in->datarel,*fb=in->fn_bind,*ids=in->origin_ids;const unsigned char *ast=in->ast,*source=in->source,*fn=in->fn_names,*on=in->origin_names,*raw=in->raw_data;I hn=in->has_names;unsigned char zero=0;
 fill_u(rt,r,B,1,0,status);copy(rt,r,valid,src->phys_valid,B);RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);RUN(ncc_e2_symbol_counts,B,1,&B,&scount,&dc,&pc,&counts);RUN(ncc_e2_ast_info,B,1,&B,&AC,&ast,&infos,&status);RUN(ncc_e2_fill_bytes,D,B,&D,&zero,&data);
 RUN(ncc_e2_symbol_candidates,S,B,&N,&H,&F,&G,&NR,&S,&L,&AC,&SC,&Q,&hn,&DC,&counts,&g,&origins,&dr,&ast,&source,&infos,&fn,&fb,&ids,&on,&ph,&pa,&valid,&names,&meta,&len,&hash,&status);RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);
 if(NR){RUN(ncc_e2_symbol_reloc_keys,NR,B,&NR,&counts,&dr,&work);sort(rt,r,B,NR,work,sorted,perm,tmp,ptmp);RUN(ncc_e2_symbol_reloc_check,NR,B,&NR,&counts,&sorted,&valid,&status);}
 if(G){RUN(ncc_e2_symbol_alignment,G,B,&G,&counts,&g,&work);scan(rt,r,B,G,1,work,scanout,scanbuf);RUN(ncc_e2_symbol_last,B,1,&B,&G,&scanout,&align);}else fill(rt,r,B,1,1,align);
 sort(rt,r,B,S,hash,sorted,perm,tmp,ptmp);RUN(ncc_e2_symbol_canonical,S,B,&S,&L,&sorted,&perm,&hash,&names,&meta,&len,&valid,&canon,&head,&status);RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);
 for(I mode=0;mode<4;mode++){I*out=mode==0?locals:mode==1?globals:mode==2?str:namesp;RUN(ncc_e2_symbol_weights,S,B,&S,&head,&meta,&len,&mode,&work);exclusive(rt,r,B,S,work,out,scanout,scanbuf);}
 RUN(ncc_e2_symbol_maps,(S>D?S:D),B,&N,&F,&G,&NR,&S,&L,&AC,&SC,&DC,&D,&counts,&canon,&head,&meta,&locals,&globals,&str,&map,&fnmap,&refs,&raw,&data,&ast,&source,&infos,&valid,&status);RUN(ncc_e2_encode_validate,B,1,&B,&N,&pc,&valid,&status);
 if(r->error){int e=r->error;e2_release(rt,r);return e;}return 0;
}
int e2_object_release(const E2Runtime*rt,E2Object*o){return e2_release(rt,&o->storage);}
int e2_object_run(const E2Runtime*rt,const E2Machine*m,const E2Symbols*sy,const E2SymbolInput*in,I OBJ,E2Object*o){
 if(!rt||!m||!sy||!in||!o||OBJ<1||OBJ>64000000||m->N!=sy->N||m->B*OBJ>64000000)return 1;memset(o,0,sizeof *o);E2Result*r=&o->storage;I B=m->B,F=m->F,M=m->M,N=m->N,TEXT=m->TEXT,S=sy->S,G=sy->G,NR=sy->NR,L=sy->L,D=sy->D;o->B=B;o->capacity=OBJ;
 I*sections=o->sections=PTR(I,B*20),*size=o->count=PTR(I,B);U*status=o->status=PTR(U,B);unsigned char *valid=o->valid=PTR(unsigned char,B),*bytes=o->bytes=PTR(unsigned char,B*OBJ);unsigned char zero=0;
 const I *base=m->fn_offsets,*fnsize=m->fn_size,*rp=m->rel_prefix,*rela=m->relocations,*counts=sy->counts,*sp=sy->stringprefix,*np=sy->nameprefix,*locals=sy->locals,*globals=sy->globals,*align=sy->alignment,*meta=sy->meta,*head=sy->head,*map=sy->map,*dr=in->datarel;const unsigned char *text=m->text,*data=sy->data,*names=sy->names;const U*ms=m->status,*ss=sy->status;const unsigned char *mv=m->valid,*sv=sy->valid;
 fill_u(rt,r,B,1,0,status);fill(rt,r,B,20,0,sections);RUN(ncc_e2_object_control,B,1,&B,&ms,&ss,&mv,&sv,&status);RUN(ncc_e2_fill_bytes,OBJ,B,&OBJ,&zero,&bytes);RUN(ncc_e2_object_layout,B,1,&B,&F,&S,&M,&D,&TEXT,&OBJ,&base,&counts,&sp,&np,&locals,&globals,&rp,&align,&mv,&status,&sections,&size,&valid,&status);
 RUN(ncc_e2_object_headers,9,B,&OBJ,&sections,&locals,&align,&S,&valid,&bytes);I bulk=TEXT>D?TEXT:D;if(bulk<77)bulk=77;RUN(ncc_e2_object_bulk,bulk,B,&OBJ,&TEXT,&D,&sections,&text,&data,&valid,&bytes);I records=S>M?S:M;if(records<NR)records=NR;RUN(ncc_e2_object_records,records,B,&OBJ,&S,&L,&F,&M,&N,&G,&NR,&sections,&meta,&names,&np,&head,&map,&base,&fnsize,&rp,&rela,&counts,&dr,&valid,&bytes);
 if(r->error){int e=r->error;e2_release(rt,r);return e;}return 0;
}
int e2_plan_release(const E2Runtime*rt,E2FinalSSA*s){return e2_release(rt,&s->storage);}
int e2_plan_run(const E2Runtime*rt,const E2Plan*p,int rr,int ur,int lr,E2FinalSSA*s){
 if(!rt||!p||!s||!p->counts||!p->blocks||!p->vp||!p->vt||!p->ev||!p->args||!p->targets||!p->mem||!p->order||!p->origins||rr<1||ur<1||lr<1||rr>4096||ur>4096||lr>4096)return 1;
 I B=p->B,K=p->K,F=p->F,V=p->V,E=p->E,G=p->G,A=p->A,LC=p->LC,P=p->P,D=p->D,O=p->O;if(B<1||B>65535||K<1||K>4096||F<1||F>1000000||V<1||V>1000000||E<1||E>1000000||G<0||G>1000000||A<1||A>1000000||LC<1||LC>1000000||P<0||P>1000000||D<0||D>33000000||O<1||(G&&!p->edges))return 1;
 I C=LC+E,L=33*E;if(K>L)L=K;if(G>L)L=G;if(F>L)L=F;if(B*L>33000000||B*C>1000000)return 1;memset(s,0,sizeof *s);E2Result*r=&s->storage;
 const I *c=p->counts,*blocks=p->blocks,*vp=p->vp,*vt=p->vt,*ev=p->ev,*args=p->args,*targets=p->targets,*mem=p->mem,*edges=p->edges,*order=p->order,*origins=p->origins;
 I *widths=PTR(I,B*K),*seen=PTR(I,B*E),*lp=s->lp=PTR(I,B*(K+1)),*ep=PTR(I,B*(G+1)),*pp=PTR(I,B*(G+1)),*dp=PTR(I,B*(33*E+1));U*err=PTR(U,B);U*reach=PTR(U,B*K),*altreach=PTR(U,B*K),*accepted=PTR(U,B*A);
 I *tmp=PTR(I,B*L),*ptmp=PTR(I,B*L),*scanout=PTR(I,B*L),*scanbuf=PTR(I,B*L);I max=K;if(F>max)max=F;if(E>max)max=E;if(G>max)max=G;
 fill_u(rt,r,B,1,0,err);fill(rt,r,B,E,0,seen);fill(rt,r,B,K,0,widths);fill_u(rt,r,B,K,0,reach);fill_u(rt,r,B,A,0,accepted);
 RUN(ncc_e2_ssa_validate,max,B,&K,&F,&V,&E,&G,&A,&c,&blocks,&vp,&vt,&ev,&args,&targets,&mem,&edges,&order,&seen,&widths,&err);exclusive(rt,r,B,K,widths,lp,scanout,scanbuf);RUN(ncc_e2_ssa_init,K>A?K:A,B,&K,&A,&LC,&E,&c,&blocks,&lp,&reach,&accepted,&err);
 U *old=reach,*next=altreach;for(int i=0;i<rr&&i<K;i++){copy(rt,r,next,old,(size_t)B*K*4);RUN(ncc_e2_ssa_reach,G,B,&K,&G,&c,&edges,&old,&next,&err);U*t=old;old=next;next=t;}if(old!=reach)copy(rt,r,reach,old,(size_t)B*K*4);
 I *good=PTR(I,B*G),*pred=PTR(I,B*K),*lastpred=PTR(I,B*K),*packed=PTR(I,B*G*2),*pw=PTR(I,B*G);fill(rt,r,B,G,0,good);fill(rt,r,B,G,0,pw);fill(rt,r,B,K,0,pred);fill(rt,r,B,K,-1,lastpred);RUN(ncc_e2_ssa_edges,K>G?K:G,B,&K,&G,&A,&c,&blocks,&edges,&reach,&good,&pred,&lastpred,&accepted,&err);exclusive(rt,r,B,G,good,ep,scanout,scanbuf);RUN(ncc_e2_ssa_edgepack,G,B,&K,&G,&edges,&good,&ep,&lp,&pred,&packed,&pw,&err);exclusive(rt,r,B,G,pw,pp,scanout,scanbuf);
 I *keys=PTR(I,B*E),*sorted=PTR(I,B*(E>F?E:F)),*perm=PTR(I,B*(E>F?E:F)),*wr=PTR(I,B*E),*prefix=PTR(I,B*E),*last=PTR(I,B*LC),*previous=PTR(I,B*E);fill(rt,r,B,E,LC,keys);fill(rt,r,B,LC,-1,last);RUN(ncc_e2_ssa_keys,E,B,&K,&E,&LC,&c,&lp,&ev,&keys,&last,&err);sort(rt,r,B,E,keys,sorted,perm,tmp,ptmp);RUN(ncc_e2_ssa_writer_rank,E,B,&E,&c,&ev,&perm,&wr,&err);scan(rt,r,B,E,1,wr,prefix,scanbuf);RUN(ncc_e2_ssa_last,LC>E?LC:E,B,&E,&K,&LC,&lp,&keys,&perm,&prefix,&last,&previous,&err);
 I *rows=PTR(I,B*C*7),*rep=s->rep=PTR(I,B*C),*altrep=PTR(I,B*C);RUN(ncc_e2_ssa_rows,C,B,&K,&F,&V,&E,&G,&LC,&c,&blocks,&vp,&vt,&ev,&args,&lp,&pred,&lastpred,&edges,&last,&previous,&rows,&rep,&err);I *a=rep,*b=altrep;for(I step=1;step<=C;step*=2){RUN(ncc_e2_ssa_jump,C,B,&C,&a,&b,&err);I*t=a;a=b;b=t;}if(a!=rep)copy(rt,r,rep,a,(size_t)B*C*8);RUN(ncc_e2_ssa_alias_check,C,B,&C,&rep,&err);
 I *phi=PTR(I,B*P*3),*oa=PTR(I,B*C*32),*ot=PTR(I,B*C*2),*om=PTR(I,B*C),*oo=PTR(I,B*E),*call=PTR(I,B*C);unsigned char *active=s->active=PTR(unsigned char,B*C),*outlive=PTR(unsigned char,B*C),*outreach=s->reach=PTR(unsigned char,B*K),*outaccepted=s->accepted=PTR(unsigned char,B*A);
 RUN(ncc_e2_ssa_phi,P?P:1,B,&K,&E,&G,&LC,&P,&edges,&lp,&pp,&last,&rep,&phi,&err);RUN(ncc_e2_ssa_operands,C,B,&K,&E,&LC,&c,&lp,&args,&targets,&mem,&order,&rep,&oa,&ot,&om,&oo,&err);
 U *flags=PTR(U,B*C),*alt=PTR(U,B*C);fill_u(rt,r,B,C,0,flags);RUN(ncc_e2_ssa_undef_seed,C,B,&C,&K,&E,&c,&lp,&rows,&rep,&flags,&err);int reverse=0;old=flags;next=alt;for(int i=0;i<ur&&i<=LC&&P;i++){copy(rt,r,next,old,(size_t)B*C*4);RUN(ncc_e2_ssa_phi_closure,P,B,&C,&P,&G,&pp,&phi,&old,&next,&active,&reverse,&err);U*t=old;old=next;next=t;}RUN(ncc_e2_ssa_undef_check,P>E?P:E,B,&C,&P,&G,&K,&E,&A,&c,&lp,&pp,&phi,&ev,&blocks,&reach,&rep,&old,&accepted,&err);
 I *origin_keys=PTR(I,B*F);RUN(ncc_e2_ssa_origin_keys,F,B,&F,&c,&origins,&origin_keys);sort(rt,r,B,F,origin_keys,sorted,perm,tmp,ptmp);fill_u(rt,r,B,C,0,flags);RUN(ncc_e2_ssa_active,C,B,&C,&K,&E,&F,&A,&c,&lp,&rows,&rep,&blocks,&reach,&accepted,&sorted,&perm,&call,&active,&flags,&err);
 I *depflags=PTR(I,B*33*E),*ds=PTR(I,B*D),*dd=PTR(I,B*D),DN=33*E;fill(rt,r,B,DN,0,depflags);RUN(ncc_e2_ssa_depflags,DN,B,&C,&K,&E,&c,&lp,&oa,&om,&active,&depflags,&err);exclusive(rt,r,B,DN,depflags,dp,scanout,scanbuf);RUN(ncc_e2_ssa_deppack,DN,B,&C,&K,&E,&D,&lp,&oa,&om,&depflags,&dp,&ds,&dd,&err);
 reverse=1;old=flags;next=alt;for(int i=0;i<lr&&i<C;i++){copy(rt,r,next,old,(size_t)B*C*4);RUN(ncc_e2_ssa_depclosure,D,B,&C,&E,&D,&dp,&ds,&dd,&old,&next,&err);RUN(ncc_e2_ssa_phi_closure,P,B,&C,&P,&G,&pp,&phi,&old,&next,&active,&reverse,&err);U*t=old;old=next;next=t;}
 I *counts=PTR(I,B*8);fill(rt,r,B,8,0,counts);max=C;if(P>max)max=P;if(D>max)max=D;if(K>max)max=K;if(A>max)max=A;RUN(ncc_e2_ssa_finish,max,B,&C,&K,&E,&G,&P,&A,&D,&c,&lp,&pp,&ep,&dp,&phi,&rows,&oa,&om,&ds,&dd,&reach,&accepted,&old,&outlive,&outreach,&outaccepted,&counts,&err);
 E2SSA *z=&s->ssa;z->B=B;z->C=C;z->E=E;z->K=K;z->F=F;z->G=G;z->P=P;z->O=O;z->counts=counts;z->rows=rows;z->args=oa;z->targets=ot;z->mem=om;z->call=call;z->order=oo;z->edges=packed;z->blocks=blocks;z->phi=phi;z->live=outlive;z->producer=err;
 if(r->error){int e=r->error;e2_plan_release(rt,s);return e;}return 0;
}
int e2_compile_release(const E2Runtime*rt,E2Compilation*c){int rc=0,x;if(c->completed>=5){x=e2_object_release(rt,&c->object);if(!rc)rc=x;}if(c->completed>=4){x=e2_machine_release(rt,&c->machine);if(!rc)rc=x;}if(c->completed>=3){x=e2_symbols_release(rt,&c->symbols);if(!rc)rc=x;}if(c->completed>=2){x=e2_release(rt,&c->allocated);if(!rc)rc=x;}if(c->completed>=1){x=e2_plan_release(rt,&c->final);if(!rc)rc=x;}c->completed=0;return rc;}
int e2_compile_plan(const E2Runtime*rt,const E2Plan*p,const E2SymbolInput*in,I n,I m,I text,I obj,E2Compilation*c){if(!c)return 1;memset(c,0,sizeof *c);int rc=e2_plan_run(rt,p,256,128,128,&c->final);if(rc)return rc;c->completed=1;const E2SSA*s=&c->final.ssa;rc=e2_run(rt,s,8,&c->allocated);if(rc)goto fail;c->completed=2;rc=e2_symbols_run(rt,s,&c->allocated,in,n,&c->symbols);if(rc)goto fail;c->completed=3;E2MachineSymbols sy={c->symbols.refs,c->symbols.fnmap,c->symbols.valid,c->symbols.status};rc=e2_machine_run(rt,s,&c->allocated,&sy,n,m,text,16,&c->machine);if(rc)goto fail;c->completed=4;rc=e2_object_run(rt,&c->machine,&c->symbols,in,obj,&c->object);if(rc)goto fail;c->completed=5;return 0;fail:e2_compile_release(rt,c);return rc;}
