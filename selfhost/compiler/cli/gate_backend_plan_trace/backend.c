#include "backend.h"
#include <stdlib.h>
#include <string.h>
struct E17AWObjects {const E2Runtime*rt;size_t ready;E2Compilation*unit;};
int e17aw_release(E17AWObjects*x){if(!x)return 0;int rc=0;while(x->ready){int r=e2_compile_release(x->rt,&x->unit[--x->ready]);if(!rc)rc=r;}free(x->unit);free(x);return rc;}
const E2Compilation*e17aw_unit(const E17AWObjects*x,size_t j){return x&&j<x->ready?x->unit+j:NULL;}
int e17aw_lower_batch(const E17AVBatch*b,const E2Runtime*region,const E2Runtime*r19,const BackendOptimizationAssets*a,const ControlFlowRewriteAssets*cfg,const E17AWJob*jobs,size_t count,E17AWObjects**out){
 if(!out)return 1;
 *out=NULL;
 const E2Runtime*rt=e17av_batch_runtime(b);
 if(!rt||!region||!r19||!a||!jobs||!count||count!=e17av_batch_count(b)||count>SIZE_MAX/sizeof(E2Compilation))return 1;
 for(size_t j=0;j<count;j++)if(!jobs[j].candidates||!jobs[j].inline_work||(cfg&&!jobs[j].history)||jobs[j].tile<1||jobs[j].tiles<1)return 1;
 E17AWObjects*x=calloc(1,sizeof(*x));if(!x)return 2;
 x->rt=rt;x->unit=calloc(count,sizeof(*x->unit));if(!x->unit){free(x);return 2;}
 int rc=0;
 for(size_t j=0;j<count;j++){
  const E17AUSource*s=e17av_batch_source(b,j);const CompilationCapacity*c=e17au_source_capacity(s);const ResidentTensorPacket*p=e17au_source_packet(s);const unsigned*status=NULL;
  if(!p||!c){rc=1;goto fail;}
  for(size_t k=0;k<p->leaf_count;k++)if(!strcmp(p->leaves[k].path,"/producer_status")){status=p->leaves[k].data;break;}
  const E17AWJob*w=jobs+j;
  rc=e17aw_lower_final(rt,region,r19,e17au_source_final(s),status,e17au_source_symbols(s),c->N,c->M,c->TEXT,c->OBJ,a,cfg,w->history,w->candidates,w->inline_work,w->tile,w->tiles,x->unit+j);
  if(rc)goto fail;
  x->ready++;
 }
 *out=x;return 0;
 fail:e17aw_release(x);return rc;
}
