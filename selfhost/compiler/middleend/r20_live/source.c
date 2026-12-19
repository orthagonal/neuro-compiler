#include "stage.h"
#include "compiler/middleend/metadata_status_resident/source.h"
/* Borrow live semantic tensors from the same source transaction. */
int r20_live_source(const E2Runtime *rt,const E17AUSource *source,E2FinalSSA *final,E2I *added){
 if(!source||!final||!added)return 1;
 const PlannedSourceCompilation *c=e17au_source_compilation(source);
 const E2FinalSSA *f=e17au_source_final(source);
 const E2Plan *p=e17au_source_plan(source);
 const E2SymbolInput *sy=e17au_source_symbols(source);
 if(!c||!f||!p||!sy||c->completed!=7||p->B!=1||final->ssa.B!=1||p->F!=final->ssa.F||p->K!=final->ssa.K||p->origins!=sy->origins||!sy->has_names)return 1;
 R20ISemantic v={c->front.ast.N,c->front.ast.count,c->front.ast.nodes,c->front.structure.decl,c->analysis.sig.rows,c->analysis.fp.types,c->analysis.sig.parameter_order,c->analysis.sig.parameter_ptr,c->expressions.info,c->expressions.rows,c->front.structure.reference,p->origins,sy->fn_bind,p->counts,c->plan.status,c->analysis.sig.status};
 return r20_live_cuda(rt,final,v,added);
}
