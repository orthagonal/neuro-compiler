#include "compiler/middleend/integrated_pipeline/runtime.h"
/* Included by compiler/middleend/graph_bdd/runtime.c. CUDA launch scheduling only. */
static int k5_choose_multi(const E2Runtime*rt,I B,I C,const I*source,I*g,const I*valid,const GraphBatch*h){E2Result tmp={0};I*proved=take(rt,&tmp,B*C,8);int*scratch=take(rt,&tmp,B*C*(3*4096+8192+4*8192+5*256+2*32*64+3*64),4);int rc=tmp.error;GraphSelection choice={0};if(!rc){void*a[]={&B,&C,(void*)&source,(void*)&valid,(void*)&h->graph,(void*)&h->valid,&proved,&scratch};rc=rt->launch(rt->user,"ncc_k5_pair_proof",(unsigned)C,(unsigned)B,a);}if(!rc)rc=choose_rewrite_graph(rt,B,C,g,valid,h->graph,h->valid,proved,&choice);if(!rc)rc=rt->copy(rt->user,g,choice.graph,(size_t)B*197*8);rc=done(rt,&choice.storage,rc);return done(rt,&tmp,rc);}
/* Full and cropped bank candidates, every original top-8 rank. Reuse the
 * exact E8 tensor models and E9 materializer. Root search uses both original commutative views and every top-8 rank. */
static int k5_regions_multi(const E2Runtime*rt,I B,const I*original,I*g,const I*valid,const GraphRewriteAssets*a,int crop){E2Result tmp={0};GraphSlices cr={0};PackedRewriteGraph p={0};I*order=0;I K=8,R=32,C=crop?64:1;int rc=tmp.error;RewriteProposals pr={0};const RegionRewriteBank*t=crop?&a->slice:&a->full;const RewriteClassifier*m=crop?&a->slice_net:&a->full_net;if(!rc&&crop){I*masked=take(rt,&tmp,B*197,8);rc=tmp.error;if(!rc){void*aa[]={&B,(void*)&original,(void*)&valid,&masked};rc=rt->launch(rt->user,"ncc_k5_mask_graph",(unsigned)B,1,aa);}if(!rc)rc=slice_rewrite_graphs(rt,B,C,masked,&cr);p=cr.packed;order=cr.order;}else if(!rc)rc=pack(rt,&tmp,B,original,valid,&p,&order);const I*src=crop?cr.graphs:original,*ok=crop?cr.valid:valid;if(!rc)rc=propose_region_rewrites(rt,&p,t,m,K,0,&pr);for(I k=0;k<K&&!rc;k++){RewriteIDColumn ids={0};GraphRewriteResult edit={0};GraphBatch h={0},sp={0};rc=extract_rewrite_id_column(rt,&pr,k,ok,&ids);if(!rc)rc=apply_region_rewrites(rt,&p,t,ids.ids,R,order,&edit);if(!rc)rc=materialize_rewrite_graphs(rt,p.B,src,ok,&edit,&h);if(!rc&&crop)rc=splice_rewrite_graphs(rt,&cr,&h,&sp);if(!rc)rc=k5_choose_multi(rt,B,C,original,g,valid,crop?&sp:&h);rc=done(rt,&sp.storage,rc);rc=done(rt,&h.storage,rc);rc=done(rt,&edit.storage,rc);rc=done(rt,&ids.storage,rc);}rc=done(rt,&pr.storage,rc);rc=done(rt,&cr.storage,rc);return done(rt,&tmp,rc);}
static int k5_root_multi(const E2Runtime*rt,I B,const I*original,I*g,const I*valid,const GraphRewriteAssets*a){E2Result tmp={0};I K=8,C=32,N=B*C;I*view=take(rt,&tmp,B*197,8),*dup=take(rt,&tmp,N*197,8),*ok=take(rt,&tmp,N,8),*root=take(rt,&tmp,N,8),*tid=take(rt,&tmp,N,8);int rc=tmp.error;for(I v=0;v<2&&!rc;v++){E2Result ptmp={0};PackedRewriteGraph p={0};I*order=0;RewriteProposals pr={0};void*va[]={&B,&original,(void*)&valid,&v,&view};rc=rt->launch(rt->user,"ncc_e9_view",197,(unsigned)B,va);if(!rc)rc=pack(rt,&ptmp,B,view,valid,&p,&order);if(!rc)rc=propose_root_rewrites(rt,&p,&a->root,&a->root_net,K,0,&pr);for(I start=0;start<32*K&&!rc;start+=C){GraphBatch h={0};void*aa[]={&B,&C,&K,&start,&view,(void*)&valid,&pr.ids,&pr.match,&dup,&ok,&root,&tid};rc=rt->launch(rt->user,"ncc_k5_root_expand",(unsigned)N,1,aa);if(!rc)rc=apply_root_rewrite(rt,N,dup,ok,root,tid,&a->dest,&h);if(!rc)rc=k5_choose_multi(rt,B,C,original,g,valid,&h);rc=done(rt,&h.storage,rc);}rc=done(rt,&pr.storage,rc);rc=done(rt,&ptmp,rc);}return done(rt,&tmp,rc);}
/* Original Python hybrid: all three proposal families see the same round
 * input; accept the cheapest independently proved graph, then repeat at most
 * three times. Per-graph convergence masks prevent further proposals. */
int rewrite_multiple_graphs(const E2Runtime*rt,I B,I*g,const I*valid,const GraphRewriteAssets*a){if(!rt||!a||!g||!valid||B<1||B>512)return 1;int rc=0;for(I j=0;j<B&&!rc;j+=4){I nb=B-j<4?B-j:4;E2Result tmp={0};I*orig=take(rt,&tmp,nb*197,8),*active=take(rt,&tmp,nb,8),*next=take(rt,&tmp,nb,8);I*dst=g+j*197;rc=tmp.error;if(!rc)rc=rt->copy(rt->user,active,valid+j,nb*8);for(int round=0;round<3&&!rc;round++){if(!rc)rc=rt->copy(rt->user,orig,dst,nb*197*8);if(!rc)rc=k5_root_multi(rt,nb,orig,dst,active,a);if(!rc)rc=k5_regions_multi(rt,nb,orig,dst,active,a,0);if(!rc)rc=k5_regions_multi(rt,nb,orig,dst,active,a,1);if(!rc){void*aa[]={&nb,&orig,&dst,&active,&next};rc=rt->launch(rt->user,"ncc_k5_changed",(unsigned)nb,1,aa);}I*t=active;active=next;next=t;}rc=done(rt,&tmp,rc);}return rc;}
/* One graph body, recorded once. Device cursor controls loop termination.
 * No queue counts or graph tensors are retrieved by the host. */
typedef struct {I C,K,B; E2SSA*s; const GraphRewriteAssets*a; I*stats,*cursor,*queue,*norm,*block,*ix,*rank,*rb,*ua,*us,*base,*g,*ok,*os,*oi,*od,*oo,*proved,*plan,*planok,*owner,*reader,*claimed,*written,*alias;int*scratch;} K5Tile;
static int k5_tile(const E2Runtime*rt,void*user){K5Tile*t=user;I nb=t->B,C=t->C,K=t->K,one=1,inf=0x7fffffffffffffffLL;E2SSA*s=t->s;int rc=0;
#define T(name,n,b,...) do{if(!rc){void*aa[]={__VA_ARGS__};rc=rt->launch(rt->user,#name,(unsigned)(n),(unsigned)(b),aa);}}while(0)
 T(ncc_k5_gather_cursor,nb,1,&nb,&t->cursor,&C,&C,&K,&t->queue,&t->stats,&t->norm,&t->block,&t->ix,&t->rb,&t->ua,&t->us,&t->base,&t->ok,&t->os,&t->oi,&t->od,&t->oo);
 if(!rc)rc=rt->copy(rt->user,t->g,t->base,nb*197*8);if(!rc)rc=rewrite_multiple_graphs(rt,nb,t->g,t->ok,t->a);
 T(ncc_k5_pair_proof,1,nb,&nb,&one,&t->base,&t->ok,&t->g,&t->ok,&t->proved,&t->scratch);
 T(ncc_k5_plan,nb,1,&nb,&C,&t->base,&t->g,&t->proved,&t->os,&t->oi,&t->od,&t->oo,&s->rows,&s->args,&t->rank,&s->live,&t->claimed,&t->plan,&t->planok);
 T(ncc_e2_fill,C,1,&C,&inf,&t->owner);T(ncc_e2_fill,C,1,&C,&inf,&t->reader);
 T(ncc_k5_claim,nb,1,&nb,&t->base,&t->os,&t->od,&t->planok,&t->owner,&t->reader);
 T(ncc_k5_commit,nb,1,&nb,&t->base,&t->os,&t->od,&t->oo,&t->plan,&t->planok,&t->owner,&t->reader,&t->claimed,&t->written,&s->rows,&s->args,&s->mem,&s->live,&t->alias,&t->stats);
#undef T
 return rc;}
int rewrite_live_graphs(const E2Runtime*rt,E2FinalSSA*f,const GraphRewriteAssets*a,I*stats){if(!rt||!f||!a||!stats)return 1;E2SSA*s=&f->ssa;I C=s->C,E=s->E,K=s->K,P=s->P,N=3*C,B=4,U=C*33+P,zero=0,neg=-1;int rc=0;E2Result tmp={0};if(s->B!=1||C<1||E<0||E>C||K<1||P<0||C>2147483647LL/33||P>2147483647LL-C*33||K>=2147483647LL)return 1;
#define AL(name,n) I*name=take(rt,&tmp,(size_t)(n),8)
#define RUN(name,n,b,...) do{if(!rc){void*aa[]={__VA_ARGS__};rc=rt->launch(rt->user,#name,(unsigned)(n),(unsigned)(b),aa);}}while(0)
#define FILL(x,n,v) do{I z=(n),vv=(v);RUN(ncc_e2_fill,z,1,&z,&vv,&x);}while(0)
 AL(norm,C*7);AL(rank,C);AL(keys,C);AL(perm,C);AL(sk,C);AL(sp,C);AL(block,K+1);AL(rb,C);AL(degree,C);AL(ua,C+1);AL(us,U);AL(scan0,N);AL(scan1,N);AL(valid,N);AL(queue,N);AL(cursor,1);AL(base,B*197);AL(g,B*197);AL(ok,B);AL(os,B*8);AL(oi,B*8);AL(od,B*8);AL(oo,B*4);AL(proved,B);AL(plan,B*48);AL(planok,B);AL(owner,C);AL(reader,C);AL(claimed,C);AL(written,C);AL(alias,C);int*scratch=take(rt,&tmp,B*(3*4096+8192+4*8192+5*256+2*32*64+3*64),4);rc=tmp.error;
 FILL(stats,3,zero);FILL(degree,C,zero);FILL(claimed,C,zero);FILL(written,C,zero);FILL(alias,C,neg);
 RUN(ncc_k5_normal,C,1,&C,&E,&K,&s->counts,&s->rows,&s->args,&s->live,&s->order,&s->producer,&norm,&rank,&keys);
 RUN(ncc_k5_rank,C,1,&C,&E,&K,&s->counts,&s->rows,&s->order,&s->producer,&rank,&keys);
 RUN(ncc_e2_iota,C,1,&C,&perm);I*cur=keys,*ix=perm,*next=sk,*nix=sp;for(I w=1;w<C;w*=2){RUN(ncc_e2_merge,C,1,&C,&w,&cur,&ix,&next,&nix);I*t=cur;cur=next;next=t;t=ix;ix=nix;nix=t;}
 RUN(ncc_k5_blocks,C>K+1?C:K+1,1,&C,&K,&cur,&block,&rb);
 int scatter=0;RUN(ncc_k5_uses,U,1,&C,&P,&s->counts,&s->args,&s->mem,&s->phi,&s->live,&s->producer,&degree,&ua,&us,&scatter);
 int mode=0;I*x=degree,*y=scan0;for(I w=1;w<C;w*=2){RUN(ncc_e2_scan,C,1,&C,&w,&mode,&x,&y);x=y;y=y==scan0?scan1:scan0;}RUN(ncc_e2_exclusive,C+1,1,&C,&x,&ua);FILL(degree,C,zero);scatter=1;RUN(ncc_k5_uses,U,1,&C,&P,&s->counts,&s->args,&s->mem,&s->phi,&s->live,&s->producer,&degree,&ua,&us,&scatter);
 RUN(ncc_k5_count,N,1,&C,&C,&K,&norm,&block,&ix,&rb,&ua,&us,&valid);
 x=valid;y=scan0;for(I w=1;w<N;w*=2){RUN(ncc_e2_scan,N,1,&N,&w,&mode,&x,&y);x=y;y=y==scan0?scan1:scan0;}
 RUN(ncc_k5_queue,N,1,&N,&valid,&x,&queue,&stats);
 K5Tile tile={.C=C,.K=K,.B=B,.s=s,.a=a,.stats=stats,.cursor=cursor,.queue=queue,.norm=norm,.block=block,.ix=ix,.rank=rank,.rb=rb,.ua=ua,.us=us,.base=base,.g=g,.ok=ok,.os=os,.oi=oi,.od=od,.oo=oo,.proved=proved,.plan=plan,.planok=planok,.owner=owner,.reader=reader,.claimed=claimed,.written=written,.alias=alias,.scratch=scratch};
 if(!rc)rc=run_cuda_queue_loop(rt,cursor,stats,N,B,k5_tile,&tile);
 RUN(ncc_k5_redirect,C>P?C:P,1,&C,&P,&s->counts,&alias,&written,&s->args,&s->mem,&s->phi,&s->live);
 return done(rt,&tmp,rc);
#undef AL
#undef RUN
#undef FILL
}
