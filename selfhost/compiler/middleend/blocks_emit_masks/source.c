#include "source.h"
#include <string.h>
#include <stdint.h>
typedef E2I I;
static void* reserve(const E2Runtime*rt,E2Result*r,size_t n,size_t s){void*p=0;if(r->error)return 0;if(!n||n>SIZE_MAX/s||r->allocation_count>=128){r->error=1;return 0;}int e=rt->alloc(rt->user,&p,n*s);if(e||!p){r->error=e?e:1;return 0;}r->allocations[r->allocation_count++]=p;r->allocated+=n*s;return p;}
#define PTR(T,n) ((T*)reserve(rt,r,(size_t)(n),sizeof(T)))
#define RUN(name,n,b,...) do{if(!r->error){void*argv[]={__VA_ARGS__};r->error=rt->launch(rt->user,#name,(unsigned)(n),(unsigned)(b),argv);r->launches++;}}while(0)
int release_source_compilation(const E2Runtime*rt,SourceCompilation*c){if(!rt||!c)return 1;int e=0,k;
#define DROP(n,call) if(c->completed>=n){k=(call);if(!e)e=k;}
 DROP(3,e2_compile_release(rt,&c->compiled));DROP(2,e2_release(rt,&c->symbols));DROP(1,release_expression_plan(rt,&c->plan));DROP(1,release_scalar_expressions(rt,&c->expressions));DROP(1,release_function_signatures(rt,&c->signatures));DROP(1,release_record_layout(rt,&c->layout));DROP(1,release_frontend_result(rt,&c->front));
#undef DROP
 memset(c,0,sizeof *c);return e;}
int prepare_source_compilation(const E2Runtime*rt,const FrontendInput*i,const CompilationCapacity*cap,SourceCompilation*c,E2Plan*out,E2SymbolInput*syout){if(!rt||!i||!cap||!c||!out||!syout||i->B!=1||cap->K<1||cap->F<1||cap->V<1||cap->E<1||cap->G<1||cap->LC<1||cap->P<1||cap->O<1||cap->N<1||cap->M<1||cap->TEXT<1||cap->OBJ<1||cap->L<8||cap->L>4096)return 1;memset(c,0,sizeof *c);int e=e17d_front_plan(rt,i,&c->front,&c->layout,&c->signatures,&c->expressions,&c->plan);if(e)return e;c->completed=1;
 E2Plan p=c->plan.plan;I K=cap->K,F=cap->F,V=cap->V,E=cap->E,G=cap->G,L=cap->L,T=i->T,S=i->N,N=c->front.ast.N,B=1;if(K>p.K||F>p.F||V>p.V||E>p.E||G>p.G||E>1000000||F>1000000||F*L>64000000){e=1;goto fail;}
 /* Prefix views are valid for B=1. All logical bounds are checked by a kernel;
  * the E2 finalizer checks LC, P, and dependency capacities separately. */
 E2Result*r=&c->symbols;c->completed=2;I *counts=PTR(I,6),*bind=PTR(I,F),*dc=PTR(I,3);unsigned char *names=PTR(unsigned char,F*L);const I*in=p.counts,*orig=p.origins,*desc=c->front.ast.desc,*lex=c->front.lex.rows;const unsigned char*src=i->source;RUN(ncc_e17d_capacity,1,B,&K,&F,&V,&E,&G,&in,&counts);RUN(ncc_e17d_names,F,B,&N,&T,&S,&F,&L,&counts,&orig,&desc,&lex,&src,&names,&bind,&dc);if(r->error){e=r->error;goto fail;}
 p.K=K;p.F=F;p.V=V;p.E=E;p.G=G;p.LC=cap->LC;p.P=cap->P;p.D=33*E;p.O=cap->O;p.counts=counts;
 E2SymbolInput sy={0,0,0,S,0,L,0,1,1,dc,0,orig,0,bind,0,src,src,names,0,0};
 *out=p;*syout=sy;return 0;
fail:release_source_compilation(rt,c);return e;}

int compile_prepared_source(const E2Runtime*rt,const FrontendInput*i,const CompilationCapacity*cap,const BackendOptimizationAssets*a,SourceCompilation*c){if(!a)return 1;E2Plan p;E2SymbolInput sy;int e=prepare_source_compilation(rt,i,cap,c,&p,&sy);if(e)return e;e=compile_plan_with_backend_rewrites(rt,&p,&sy,cap->N,cap->M,cap->TEXT,cap->OBJ,a,&c->compiled);if(e){release_source_compilation(rt,c);return e;}c->completed=3;return 0;}
