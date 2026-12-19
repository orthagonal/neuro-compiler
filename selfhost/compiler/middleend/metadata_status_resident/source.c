#include <string.h>
#include "source.h"
#include <stdlib.h>
#include <stdint.h>
struct E17AUSource {const E2Runtime *rt;PlannedSourceCompilation comp;E2Plan plan;E2SymbolInput sy;CompilationCapacity cap;E17AUResident *resident;E2Result meta;TypeAnalysis base_types;FunctionPointerAnalysis base_fp;FunctionSignatureAnalysis base_sig;int prepared,base_ready;};
static void* reserve(E17AUSource*x,size_t n){void*p=NULL;if(x->meta.error)return NULL;int rc=x->rt->alloc(x->rt->user,&p,n);if(rc||!p){x->meta.error=rc?rc:2;return NULL;}x->meta.allocations[x->meta.allocation_count++]=p;return p;}
static const void* advance(const void*p,size_t bytes){return(const void*)((uintptr_t)p+bytes);}
static ResidentTensorLeaf leaf(const char*path,const void*p,uintptr_t dev,unsigned dt,unsigned rank,size_t a,size_t b,size_t c){size_t w=dt==E17AP_I64?8:1;return(ResidentTensorLeaf){path,(void*)p,p,w*a*(rank>1?b:1)*(rank>2?c:1),dev,dt,rank,1,{a,b,c}};}
#define SC(k,p) leaf(k,p,dev,E17AP_I64,1,1,0,0)
#define I1(k,p,n) leaf(k,p,dev,E17AP_I64,2,1,n,0)
#define I2(k,p,n,w) leaf(k,p,dev,E17AP_I64,3,1,n,w)
#define U1(k,p,n) leaf(k,p,dev,E17AP_U8,2,1,n,0)
#define B1(k,p,n) leaf(k,p,dev,E17AP_BOOL,2,1,n,0)
int e17au_compile_prepared_source_resident(const E2Runtime*rt,uintptr_t dev,const FrontendInput*i,const CompilationCapacity*cap,const E2I*pow,int rr,int ur,int lr,int packed,PlannedSourceCompilation*prepared,E17AUSource**out){
 if(!out)return 1;*out=NULL;if(!rt||!rt->alloc||!rt->release||!rt->copy||!rt->launch||!rt->sync||!i||!cap||!pow||i->B!=1||i->T<1||i->T>4000000||i->N<1)return 1;
 E17AUSource*x=calloc(1,sizeof(*x));if(!x)return 2;x->rt=rt;x->cap=*cap;int rc;
 if(prepared){if(prepared->completed!=6){free(x);return 1;}x->comp=*prepared;memset(prepared,0,sizeof *prepared);rc=finish_source_plan(rt,i,cap,&x->comp,&x->plan,&x->sy);}else rc=prepare_planned_source(rt,i,cap,pow,&x->comp,&x->plan,&x->sy);
 if(rc){if(x->comp.completed)e17ad_release(rt,&x->comp);free(x);return rc;}x->prepared=1;
 PlannedSourceCompilation*c=&x->comp;FrontendResult*f=&c->front;SemanticAnalysis*a=&c->analysis;E2Plan*p=&x->plan;StaticDataAnalysis*st=&c->static_data;E2I N=f->ast.N,T=i->T;E2I*spans=reserve(x,(size_t)T*2*8),*values=reserve(x,(size_t)N*6*8),*offset=reserve(x,(size_t)N*8),*length=reserve(x,(size_t)N*8),*shortfp=reserve(x,256*6*8);unsigned char*flags=reserve(x,(size_t)N*7),*valid=reserve(x,(size_t)N);if(x->meta.error){rc=x->meta.error;goto fail;}
 /* Original E37 source metadata uses entry.analyze types, before the
  * layout pass opts into direct array element types. Reuse the existing
  * native type and signature algorithms with the element opt-in disabled. */
 E2I*no_element=reserve(x,(size_t)N*8);if(x->meta.error){rc=x->meta.error;goto fail;}E2I zero=0;void*fill[]={&N,&zero,&no_element};rc=rt->launch(rt->user,"ncc_e2_fill",(unsigned)N,1,fill);if(rc)goto fail;
 StructureAnalysisInput v={i->B,N,f->partition.NC,T,f->ast.count,f->partition.count,f->lex.count,f->ast.nodes,f->ast.desc,f->partition.rows,f->meta.terms,f->meta.spell};
 rc=analyze_types_for_target(rt,&v,&f->structure,no_element,i->target_long_bytes,&x->base_types);if(rc)goto fail;x->base_ready=1;
 rc=analyze_function_pointers(rt,&v,&f->structure,&x->base_types,&x->base_fp);if(rc)goto fail;x->base_ready=2;
 TypeAnalysis base=x->base_types;base.types=x->base_fp.types;base.refs=x->base_fp.refs;rc=resolve_array_typedefs(rt,&v,&f->structure,&a->arrays,x->base_fp.types,x->base_fp.refs,0);if(rc)goto fail;rc=analyze_function_signatures_with_arrays(rt,&v,&f->structure,&base,1,32,&x->base_sig,a->arrays.count);if(rc)goto fail;x->base_ready=3;
 const E2I*lex=f->lex.rows,*sig=x->base_sig.rows,*ord=f->structure.ordinary,*types=x->base_fp.types,*strings=a->strings.rows,*fp=a->fp.table;const unsigned*status=c->plan.status;E2I lanes=N>T?N:T;if(lanes<256)lanes=256;void*args[]={&N,&T,&status,&lex,&sig,&ord,&types,&strings,&fp,&spans,&flags,&values,&valid,&offset,&length,&shortfp};rc=rt->launch(rt->user,"ncc_e17au_metadata",(unsigned)lanes,1,args);if(rc)goto fail;
 ResidentTensorLeaf symbols[]={I2("/ast_nodes",f->ast.nodes,N,9),SC("/ast_count",f->ast.count),I1("/terms",f->meta.terms,T),I1("/spelling",f->meta.spell,T),SC("/token_count",f->lex.count),U1("/source",i->source,i->N),I2("/spans",spans,T,2),I2("/globals",st->globals,N,5),I2("/relocs",advance(st->counts,3*8),N,2),U1("/data",st->data,e17ad_static_capacity(i->N)),SC("/ng",st->counts),SC("/nd",advance(st->counts,8)),SC("/nr",advance(st->counts,16)),B1("/string_literals/valid",valid,N),I1("/string_literals/offset",offset,N),I1("/string_literals/length",length,N),U1("/string_literals/data",a->strings.data,a->strings.P),SC("/string_literals/count",a->strings.count),B1("/signature_index/declaration",flags,N),B1("/signature_index/definition",advance(flags,N),N),B1("/signature_index/valid",advance(flags,2*N),N),B1("/signature_index/static",advance(flags,3*N),N),B1("/signature_index/extern",advance(flags,4*N),N),B1("/signature_index/variadic",advance(flags,5*N),N),B1("/signature_index/parameter",advance(flags,6*N),N),I1("/signature_index/parameter_order",x->base_sig.parameter_order,N),I1("/signature_index/parameter_ptr",x->base_sig.parameter_ptr,N+1),I1("/signature_index/parameter_rank",values,N),I1("/signature_index/parameter_count",advance(values,N*8),N),I1("/signature_index/definition_target",advance(values,2*N*8),N),I1("/signature_index/spelling",advance(values,3*N*8),N),I1("/signature_index/type",advance(values,4*N*8),N),I1("/signature_index/qualifier",advance(values,5*N*8),N),SC("/signature_index/ast_count",f->ast.count)};
 ResidentTensorLeaf ty[]={I1("/vp",p->vp,p->F+1),I1("/vt",p->vt,p->V),SC("/nv",advance(p->counts,16)),I2("/array_type_table",a->arrays.table,1024,2),SC("/array_type_count",a->arrays.count),I2("/function_pointer_table",shortfp,256,6),SC("/function_pointer_count",a->fp.count),I2("/function_pointer_full_table",a->fp.table,256,34),I2("/function_pointer_qualifiers",a->fp.qualifiers,256,32),I1("/function_pointer_variadic",a->fp.variadic,256)};
 StatusPacketMap sm={sizeof(symbols)/sizeof(*symbols),symbols},tm={sizeof(ty)/sizeof(*ty),ty};rc=e17au_finalize_packet(rt,dev,p,status,&sm,&tm,rr,ur,lr,packed,&x->resident);if(rc)goto fail;*out=x;return 0;
 fail:e17au_source_release(x);return rc;
}
int e17au_compile_source_resident(const E2Runtime*rt,uintptr_t dev,const FrontendInput*i,const CompilationCapacity*cap,const E2I*pow,int rr,int ur,int lr,int packed,E17AUSource**out){return e17au_compile_prepared_source_resident(rt,dev,i,cap,pow,rr,ur,lr,packed,NULL,out);}
const ResidentTensorPacket*e17au_source_packet(const E17AUSource*x){return x?e17au_packet(x->resident):NULL;}
const PlannedSourceCompilation*e17au_source_compilation(const E17AUSource*x){return x?&x->comp:NULL;}
const E2Plan*e17au_source_plan(const E17AUSource*x){return x?&x->plan:NULL;}
int e17au_source_release(E17AUSource*x){if(!x)return 0;int rc=x->rt->sync(x->rt->user),r=e17au_release(x->resident);if(!rc)rc=r;while(x->meta.allocation_count){r=x->rt->release(x->rt->user,x->meta.allocations[--x->meta.allocation_count]);if(!rc)rc=r;}if(x->base_ready>=3){r=release_function_signatures(x->rt,&x->base_sig);if(!rc)rc=r;}if(x->base_ready>=2){r=release_function_pointer_analysis(x->rt,&x->base_fp);if(!rc)rc=r;}if(x->base_ready>=1){r=release_type_analysis(x->rt,&x->base_types);if(!rc)rc=r;}if(x->prepared){r=e17ad_release(x->rt,&x->comp);if(!rc)rc=r;}free(x);return rc;}

const E2FinalSSA*e17au_source_final(const E17AUSource*x){return x?e17au_final(x->resident):NULL;}
const E2SymbolInput*e17au_source_symbols(const E17AUSource*x){return x?&x->sy:NULL;}
const CompilationCapacity*e17au_source_capacity(const E17AUSource*x){return x?&x->cap:NULL;}
