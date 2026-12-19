#include "source.h"
#include <string.h>
#include <stdint.h>
typedef E2I I;
static void* reserve(const E2Runtime*rt,E2Result*r,size_t n,size_t s){void*p=0;if(r->error)return 0;if(!n||n>SIZE_MAX/s||r->allocation_count>=128){r->error=1;return 0;}int e=rt->alloc(rt->user,&p,n*s);if(e||!p){r->error=e?e:1;return 0;}r->allocations[r->allocation_count++]=p;r->allocated+=n*s;return p;}
#define PTR(T,n) ((T*)reserve(rt,r,(size_t)(n),sizeof(T)))
#define RUN(name,n,b,...) do{if(!r->error){void*argv[]={__VA_ARGS__};r->error=rt->launch(rt->user,#name,(unsigned)(n),(unsigned)(b),argv);r->launches++;}}while(0)
int release_initializer_compilation(const E2Runtime*rt,InitializerCompilation*c){if(!rt||!c)return 1;int e=0,k;
#define DROP(n,call) if(c->completed>=n){k=(call);if(!e)e=k;}
 DROP(3,e2_compile_release(rt,&c->compiled));DROP(2,e2_release(rt,&c->symbols));DROP(1,release_static_data_analysis(rt,&c->static_data));DROP(1,release_expression_plan(rt,&c->plan));DROP(1,e17e_expressions_release(rt,&c->expressions));DROP(1,release_member_analysis(rt,&c->members));DROP(1,release_function_signatures(rt,&c->signatures));DROP(1,release_record_layout(rt,&c->layout));DROP(1,release_frontend_result(rt,&c->front));
#undef DROP
 memset(c,0,sizeof *c);return e;}
int prepare_initializer_compilation(const E2Runtime*rt,const FrontendInput*i,const CompilationCapacity*cap,InitializerCompilation*c,E2Plan*out,E2SymbolInput*syout){if(!rt||!i||!cap||!c||!out||!syout||i->B!=1||cap->K<1||cap->F<1||cap->V<1||cap->E<1||cap->G<1||cap->LC<1||cap->P<1||cap->O<1||cap->N<1||cap->M<1||cap->TEXT<1||cap->OBJ<1||cap->L<8||cap->L>4096)return 1;memset(c,0,sizeof *c);int e=e17v_front_plan(rt,i,&c->front,&c->layout,&c->signatures,&c->members,&c->expressions,&c->static_data,4096,&c->plan);if(e)return e;c->completed=1;
 E2Plan p=c->plan.plan;I K=cap->K,F=cap->F,V=cap->V,E=cap->E,G=cap->G,L=cap->L,T=i->T,S=i->N,N=c->front.ast.N,B=1;if(K>p.K||F>p.F||V>p.V||E>p.E||G>p.G||E>1000000||F>1000000||F*L>64000000){e=1;goto fail;}
 /* Prefix views are valid for B=1. All logical bounds are checked by a kernel;
  * the E2 finalizer checks LC, P, and dependency capacities separately. */
 E2Result*r=&c->symbols;c->completed=2;I *counts=PTR(I,6),*bind=PTR(I,F),*dc=PTR(I,3),*ids=PTR(I,N),*local=PTR(I,N);unsigned char *names=PTR(unsigned char,F*L),*origin_names=PTR(unsigned char,N*L);const I*in=p.counts,*orig=p.origins,*desc=c->front.ast.desc,*lex=c->front.lex.rows;const unsigned char*src=i->source;RUN(ncc_e17d_capacity,1,B,&K,&F,&V,&E,&G,&in,&counts);const I*sig=c->signatures.rows;RUN(ncc_e17n_names,F,B,&N,&T,&S,&F,&L,&sig,&counts,&orig,&desc,&lex,&src,&names,&bind,&dc);const I*glob=c->static_data.rows,*globals=c->static_data.globals,*sc=c->static_data.counts;I zero=0;RUN(ncc_e2_fill,N,B,&N,&zero,&local);RUN(ncc_e17s_static_names,N,B,&N,&globals,&sc,&local);RUN(ncc_e17s_origin_names,N,B,&N,&T,&S,&L,&sig,&glob,&local,&desc,&lex,&src,&ids,&origin_names);RUN(ncc_e17s_data_counts,1,B,&sc,&dc);if(r->error){e=r->error;goto fail;}
 p.K=K;p.F=F;p.V=V;p.E=E;p.G=G;p.LC=cap->LC;p.P=cap->P;p.D=33*E;p.O=cap->O;p.counts=counts;
 E2SymbolInput sy={N,0,0,S,N,L,4096,4096,1,dc,globals,orig,0,bind,ids,src,src,names,origin_names,c->static_data.data};
 *out=p;*syout=sy;return 0;
fail:release_initializer_compilation(rt,c);return e;}

int compile_with_initializers(const E2Runtime*rt,const FrontendInput*i,const CompilationCapacity*cap,const BackendOptimizationAssets*a,InitializerCompilation*c){if(!a)return 1;E2Plan p;E2SymbolInput sy;int e=prepare_initializer_compilation(rt,i,cap,c,&p,&sy);if(e)return e;e=compile_plan_with_backend_rewrites(rt,&p,&sy,cap->N,cap->M,cap->TEXT,cap->OBJ,a,&c->compiled);if(e){release_initializer_compilation(rt,c);return e;}c->completed=3;return 0;}
