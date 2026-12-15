#include "source_e15.h"
int e17aj_compile_source_e15(const E2Runtime*rt,const E2Runtime*region,const E2Runtime*r19,const E17Input*i,const E17DCapacity*cap,const E6Assets*a,const E15Assets*cfg,E2I*hist,E11Candidates*cand,E12Inline*work,int tile,E2I tiles,const E2I*pow,E17ADCompilation*c){
 if(!rt||!a||!region||!r19||!cand||!work||!cap||!c||!pow)return 1;
 E2Plan p;E2SymbolInput sy;int e=e17ad_prepare_source(rt,i,cap,pow,c,&p,&sy);if(e)return e;
 e=e15_compile_plan(rt,region,r19,&p,&sy,cap->N,cap->M,cap->TEXT,cap->OBJ,a,cfg,hist,cand,work,tile,tiles,&c->compiled);
 if(e){e17ad_release(rt,c);return e;}c->completed=8;return 0;
}

int e17at_compile_source_packed(const E2Runtime*rt,const E2Runtime*region,const E2Runtime*r19,const E17Input*i,const E17DCapacity*cap,const E6Assets*a,const E15Assets*cfg,E2I*hist,E11Candidates*cand,E12Inline*work,int tile,E2I tiles,const E2I*pow,E17ADCompilation*c){
 if(!rt||!a||!region||!r19||!cand||!work||!cap||!c||!pow)return 1;
 E2Plan p;E2SymbolInput sy;int e=e17ad_prepare_source(rt,i,cap,pow,c,&p,&sy);if(e)return e;
 e=e15_compile_plan_packed(rt,region,r19,&p,&sy,cap->N,cap->M,cap->TEXT,cap->OBJ,a,cfg,hist,cand,work,tile,tiles,&c->compiled);
 if(e){e17ad_release(rt,c);return e;}c->completed=8;return 0;
}
