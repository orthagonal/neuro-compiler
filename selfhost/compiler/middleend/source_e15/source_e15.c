#include "source_e15.h"
int e17aj_compile_source_e15(const E2Runtime*rt,const E2Runtime*region,const E2Runtime*r19,const FrontendInput*i,const CompilationCapacity*cap,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,E2I*hist,RegionalCandidates*cand,InlineTileWorkspace*work,int tile,E2I tiles,const E2I*pow,PlannedSourceCompilation*c){
 if(!rt||!a||!region||!r19||!cand||!work||!cap||!c||!pow)return 1;
 E2Plan p;E2SymbolInput sy;int e=prepare_planned_source(rt,i,cap,pow,c,&p,&sy);if(e)return e;
 e=compile_plan_with_control_flow_rewrites(rt,region,r19,&p,&sy,cap->N,cap->M,cap->TEXT,cap->OBJ,a,cfg,hist,cand,work,tile,tiles,&c->compiled);
 if(e){e17ad_release(rt,c);return e;}c->completed=8;return 0;
}

int e17at_compile_source_packed(const E2Runtime*rt,const E2Runtime*region,const E2Runtime*r19,const FrontendInput*i,const CompilationCapacity*cap,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,E2I*hist,RegionalCandidates*cand,InlineTileWorkspace*work,int tile,E2I tiles,const E2I*pow,PlannedSourceCompilation*c){
 if(!rt||!a||!region||!r19||!cand||!work||!cap||!c||!pow)return 1;
 E2Plan p;E2SymbolInput sy;int e=prepare_planned_source(rt,i,cap,pow,c,&p,&sy);if(e)return e;
 e=compile_packed_plan_with_control_flow_rewrites(rt,region,r19,&p,&sy,cap->N,cap->M,cap->TEXT,cap->OBJ,a,cfg,hist,cand,work,tile,tiles,&c->compiled);
 if(e){e17ad_release(rt,c);return e;}c->completed=8;return 0;
}
