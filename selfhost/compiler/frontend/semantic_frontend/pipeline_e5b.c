#include "compiler/frontend/legacy/partition_regions/pipeline_e5.c"
#include "solver.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef NCC_E17AZ_FRONTEND
#include "compiler/middleend/integrated_pipeline/runtime.h"
#endif

static void ncc_e5b_trace_stage(const char *stage,int rc,const E3Lex *l,const E3Meta *m){
 const char *dir=getenv("NCC_LIBRARY_TRACE_DIR");
 if(!dir||!rc)return;
 fprintf(stderr,"native frontend stage %s failed rc=%d B=%lld T=%lld meta_status=%p\n",stage,rc,(long long)(l?l->B:0),(long long)(l?l->T:0),(void*)(m?m->status:0));
}
int e5b_solve_forest(const E2Runtime*rt,const E3Lex*l,const E3Meta*m,const E3Chart*c,E4Forest*f,const E4ForestGrammar*g,const E5Regions*v,const I*prec,const unsigned char*imported,I NC,I stride,I sk,I threshold,int waves,E5BSolution*out){
 if(!rt||!l||!m||!c||!f||!g||!v||!prec||!imported||!out||l->B<1||l->B>65535||l->B!=c->B||l->B!=v->B||l->B!=m->B||l->B!=f->B||l->T!=m->T||l->T!=v->T||l->T!=c->T||c->C!=f->C||l->T<1||l->T>4000000||c->C<1||c->C>16000000||f->E<1||f->E>16000000||NC<1||NC>1000000||stride<2||stride>128||sk<1||sk>128||threshold<1||threshold>f->limit||waves<1||waves>4000000)return 1;
 I B=l->B,T=l->T,C=f->C,E=f->E,lim=f->limit,slots=B*T*stride;if(slots>16000000||B*T*sk>16000000||B*C>32000000||B*E>16000000||B*NC>4000000){if(getenv("NCC_LIBRARY_TRACE_DIR"))fprintf(stderr,"e5b solve capacity slots=%lld stack=%lld chart=%lld edges=%lld NC=%lld\n",(long long)slots,(long long)(B*T*sk),(long long)(B*C),(long long)(B*E),(long long)(B*NC));return 1;}
 memset(out,0,sizeof *out);E2Result*r=&out->storage;out->B=B;out->T=T;out->NC=NC;
 const I*tc=l->count,*chartctl=c->control,*forestctl=f->control,*fs=c->facts,*chartheads=c->forward,*expanded=f->expanded,*heads=f->heads,*kind=g->kind,*role=g->role,*regionctl=v->count,*regions=v->rows,*regstatus=v->status,*regionof=v->regionof,*prior=v->prior,*sorted=v->sorted,*rank=v->rank,*first=v->first,*lasttd=v->last_td,*possible=v->possible,*terms=m->terms,*spell=m->spell;I*edges=f->edges,*summary=f->summary;
 I*reverse=PTR(I,B*C),*pending=PTR(I,B*C),*queue=PTR(I,B*C),*links=PTR(I,4*B*E),*report=PTR(I,4*B*T),*ready=PTR(I,B*T),*state=out->region_state=PTR(I,B*T),*nodes=out->region_nodes=PTR(I,B*T),*attempts=out->attempts=PTR(I,B*T),*chosen=PTR(I,6*slots),*rows=PTR(I,6*slots),*ord=PTR(I,slots),*stack=PTR(I,4*B*T*sk),*mem=PTR(I,12*slots),*events=PTR(I,10*slots),*offset=PTR(I,B*T),*final=out->rows=PTR(I,6*B*NC),*count=out->count=PTR(I,B),*status=out->status=PTR(I,B);unsigned char*binding=out->binding=PTR(unsigned char,B*T),*bad=PTR(unsigned char,3*slots);
 fill(rt,r,B,T,0,state);fill(rt,r,B,T,0,nodes);fill(rt,r,B,T,0,attempts);fill(rt,r,B,6*NC,-1,final);copy(rt,r,binding,imported,(size_t)(B*T));
 RUN(ncc_e5b_reverse_init,C,B,&C,&reverse,&pending,&queue);RUN(ncc_e5b_reverse_build,C,B,&C,&E,&chartctl,&forestctl,&expanded,&heads,&edges,&reverse,&links);
 for(int wave=0;wave<waves;wave++){RUN(ncc_e5b_ready,T,B,&T,&regionctl,&regions,&regionof,&prior,&state,&ready);RUN(ncc_e5b_bind,T,B,&T,&regionof,&prior,&ready,&imported,&binding);RUN(ncc_e5b_refine,T,B,&T,&C,&E,&lim,&threshold,&regionctl,&regions,&ready,&terms,&fs,&chartheads,&expanded,&heads,&edges,&summary,&kind,&role,&sorted,&rank,&first,&lasttd,&binding,&possible,&reverse,&links,&pending,&queue,&report);RUN(ncc_e5b_solve,T,B,&T,&C,&E,&lim,&stride,&sk,&regionctl,&regions,&ready,&fs,&heads,&edges,&summary,&kind,&role,&terms,&spell,&prec,&binding,&chosen,&rows,&ord,&stack,&mem,&events,&bad,&state,&nodes,&attempts);}
 RUN(ncc_e5b_layout,B,1,&B,&T,&NC,&tc,&regionctl,&regstatus,&state,&nodes,&kind,&role,&offset,&final,&count,&status);RUN(ncc_e5b_pack,T*stride,B,&T,&stride,&NC,&regionof,&regions,&nodes,&offset,&status,&chosen,&final);
 if(r->error){int rc=r->error;e2_release(rt,r);return rc;}return 0;
}
int e5b_solution_release(const E2Runtime*rt,E5BSolution*x){return e2_release(rt,&x->storage);}

/* E5 window scheduling with factorized solve replacing full-file rank enumeration. */
int e5b_partition(const E2Runtime*rt,const E3Lex*l,const E3Meta*m,const E3TokenStructure*s,const E3Grammar*g,const E4ForestGrammar*fg,const I*prec,const unsigned char*initial,const E5Options*opt,I stride,I stackstride,I threshold,int waves,E5Partition*out){if(!rt||!l||!m||!s||!g||!fg||!prec||!opt||!out||l->B<1||l->B>65535||l->T<1||l->T>4000000||l->B*l->T>4000000||m->B!=l->B||m->T!=l->T)return 1;I B=l->B,T=l->T,W=opt->window,target=opt->target,NC=opt->rows,LC=opt->local_rows,root=opt->root,E=opt->edges,limit=opt->candidates,C=opt->chart;int epochs=opt->epochs;if(target<2||W<target||W>4000000||NC<1||NC>1000000||LC<1||LC>1000000||B*NC>4000000||B*W>4000000||B*LC>4000000||epochs<1||(!g->cooperative&&epochs>4096)||C<1||C>16000000||E<1||E>16000000||limit<2||limit>134217728||root<0||root>=413)return 1;I iterations=(T+target-1)/target,ES=1;while(ES<2*LC)ES*=2;if(B*ES>16000000||B*iterations>4000000)return 1;memset(out,0,sizeof *out);E2Result*r=&out->storage;out->B=B;out->T=T;out->NC=NC;out->windows=iterations;E5Cuts cuts={0};int rc=e5_cuts(rt,l,m,s,&cuts);if(rc)return rc;I*state=out->state=PTR(I,4*B),*rows=out->rows=PTR(I,6*B*NC),*count=out->count=PTR(I,B),*status=out->status=PTR(I,B),*reports=out->reports=PTR(I,6*B*iterations),*plan=PTR(I,7*B),*logical=PTR(I,B),*wt=PTR(I,B*(W+1)),*ws=PTR(I,B*(W+1)),*top=PTR(I,B),*commit=PTR(I,B),*bad=PTR(I,B),*scratch=PTR(I,B*LC*12),*events=PTR(I,B*ES*5),*keys=PTR(I,B*W),*sorted=PTR(I,B*W),*order=PTR(I,B*W),*tmp=PTR(I,B*W),*ptmp=PTR(I,B*W);unsigned char*context=out->context=PTR(unsigned char,B*(T+1)),*im=PTR(unsigned char,B*W);U*metastatus=PTR(U,B);const I*tc=l->count,*terms=m->terms,*spell=m->spell,*next=cuts.next,*kind=fg->kind,*role=fg->role;const U*tokenstatus=s->status;E3Lex wl={0};wl.B=B;wl.T=W;wl.count=logical;E3Meta wm={0};wm.B=B;wm.T=W;wm.terms=wt;wm.spell=ws;wm.status=metastatus;fill(rt,r,B,6*NC,-1,rows);RUN(ncc_e5_partition_init,T+1,B,&T,&NC,&tc,&tokenstatus,&kind,&role,&initial,&state,&rows,&context);
 if(getenv("NCC_LIBRARY_TRACE_DIR")&&r->error)fprintf(stderr,"parser partition init runtime error=%d\n",r->error);E5Pool pool={0};pool.base=rt;pool.api=(E2Runtime){&pool,e5_pool_alloc,e5_pool_release,e5_pool_copy,e5_pool_launch,e5_pool_defer_sync,rt->cooperative};const E2Runtime*wr=&pool.api;
 E3TokenStructure ts={0};E3Chart chart={0};E4Forest forest={0};E5Regions regions={0};E5BSolution solution={0};
#ifdef NCC_E17AZ_FRONTEND
 void*exec=0;int graph_mode=iterations>1&&!g->cooperative&&e16_graph_enabled(rt);
#endif
 for(I it=0;it<iterations&&!r->error;it++){RUN(ncc_e5_partition_plan,B,1,&B,&T,&target,&W,&tc,&next,&state,&plan,&logical);fill_u(rt,r,B,1,0,metastatus);RUN(ncc_e5_partition_gather,W+1,B,&T,&W,&plan,&terms,&spell,&context,&wt,&ws,&im,&metastatus);if(r->error){rc=r->error;goto cleanup;}
#ifdef NCC_E17AZ_FRONTEND
 if(exec){rc=e16_graph_replay(rt,exec);if(rc)goto cleanup;goto window_ready;}
 if(graph_mode&&it==1){rc=e16_graph_begin(rt);if(rc)goto cleanup;}
#endif
 rc=e3_token_structure(wr,&wl,&wm,T+1,context,0,&ts);if(rc){ncc_e5b_trace_stage("token_structure",rc,&wl,&wm);goto cleanup;}rc=e3_chart(wr,&wl,&wm,&ts,g,C,epochs,&chart);if(rc){ncc_e5b_trace_stage("chart",rc,&wl,&wm);goto cleanup;}e5_diag_control(rt,"chart",chart.control);rc=e4_forest(wr,&wl,&wm,&ts,&chart,fg,root,E,limit,epochs,&forest);if(rc){ncc_e5b_trace_stage("forest",rc,&wl,&wm);goto cleanup;}e5_diag_control(rt,"forest",forest.control);rc=e5_regions(wr,&wl,&wm,&ts,&chart,&forest,fg,&regions);if(rc){ncc_e5b_trace_stage("regions",rc,&wl,&wm);goto cleanup;}rc=e5b_solve_forest(wr,&wl,&wm,&chart,&forest,fg,&regions,prec,im,LC,stride,stackstride,threshold,waves,&solution);if(rc){ncc_e5b_trace_stage("solve",rc,&wl,&wm);goto cleanup;}
#ifdef NCC_E17AZ_FRONTEND
 if(graph_mode&&it==1){rc=e16_graph_end(rt,&exec);if(rc)goto cleanup;rc=e16_graph_replay(rt,exec);if(rc)goto cleanup;}
 window_ready:;
#endif
 /* Reuse the exact E4 event extractor for the accepted CST only. No host
  * inspection. Region_commit5 exports the last file-scope event per name. */
 const I*sc=solution.count,*sr=solution.rows,*ss=solution.status;I one=1;fill(rt,r,B,1,0,top);fill(rt,r,B,1,0,bad);RUN(ncc_e5_partition_top,LC,B,&LC,&sc,&ss,&sr,&top);RUN(ncc_e4_scope_seed,LC,B,&LC,&one,&sc,&logical,&sr,&scratch,&bad);RUN(ncc_e4_scope_reduce,LC,B,&LC,&sc,&sr,&scratch,&bad);RUN(ncc_e4_scope_events,ES,B,&LC,&W,&one,&ES,&sc,&logical,&sr,&wt,&ws,&scratch,&events,&bad);for(I stage=2;stage<=ES;stage*=2)for(I span=stage/2;span;span/=2){RUN(ncc_e4_scope_sort,ES,B,&ES,&stage,&span,&events);}RUN(ncc_e5_partition_keys,W,B,&W,&ws,&keys);sort(rt,r,B,W,keys,sorted,order,tmp,ptmp);RUN(ncc_e5_partition_decide,B,1,&B,&NC,&LC,&it,&iterations,&plan,&ss,&sc,&top,&bad,&state,&commit,&reports);RUN(ncc_e5_partition_pack,LC,B,&NC,&LC,&plan,&state,&commit,&sc,&sr,&rows);RUN(ncc_e5_partition_export,W,B,&T,&W,&ES,&plan,&commit,&wt,&ws,&order,&events,&context);RUN(ncc_e5_partition_advance,B,1,&B,&plan,&commit,&sc,&top,&state);
 cleanup:;int x;
#ifdef NCC_E17AZ_FRONTEND
 if(graph_mode){x=e16_graph_abort(rt);if(!rc)rc=x;if(exec){if(!rc&&!r->error&&it+1<iterations)continue;x=e16_graph_destroy(rt,exec);exec=0;if(!rc)rc=x;}}
#endif
  if(solution.storage.allocation_count){x=e5b_solution_release(wr,&solution);if(!rc)rc=x;}if(regions.storage.allocation_count){x=e5_regions_release(wr,&regions);if(!rc)rc=x;}if(forest.storage.allocation_count){x=e4_forest_release(wr,&forest);if(!rc)rc=x;}if(chart.storage.allocation_count){x=e3_chart_release(wr,&chart);if(!rc)rc=x;}if(ts.storage.allocation_count){x=e3_token_structure_release(wr,&ts);if(!rc)rc=x;}if(rc)r->error=rc;
 memset(&ts,0,sizeof ts);memset(&chart,0,sizeof chart);memset(&forest,0,sizeof forest);memset(&regions,0,sizeof regions);memset(&solution,0,sizeof solution);
 }
 RUN(ncc_e5_partition_finish,B,1,&B,&tc,&state,&count,&status);RUN(ncc_e5_partition_mask,NC,B,&NC,&count,&rows);out->workspace_blocks=pool.n;out->workspace_bytes=pool.bytes;out->workspace_reuses=pool.reuses;out->window_launches=pool.launches;rc=e5_pool_close(&pool);if(!r->error&&rc)r->error=rc;rc=e5_cuts_release(rt,&cuts);if(!r->error&&rc)r->error=rc;if(r->error){rc=r->error;e2_release(rt,r);return rc;}return 0;}
