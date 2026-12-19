#include "runtime.h"
int e17bn_r6(const E2Runtime*t,const E2SSA*s,E2Result*r,const AllocationRefinementModel*m,E2I*stats){
 if(!t||!s||!r||!m||!stats||s->B!=1||s->F<1||s->F>8)return 1;
 E2I O=r->O,V=r->V,F=r->F,A=64*F;int rc=0;void*owned[16];int n=0;AllocationRefinementResult result={0};
 #define AL(name,count) E2I*name=0;do{if((rc=t->alloc(t->user,(void**)&name,(size_t)(count)*8))||!name){if(!rc)rc=1;goto done;}owned[n++]=name;}while(0)
 #define RUN(name,lanes,batch,...) do{void*args[]={__VA_ARGS__};if((rc=t->launch(t->user,#name,(unsigned)(lanes),(unsigned)(batch),args)))goto done;}while(0)
 AL(meta,F*3);AL(h,A*16);AL(o,A*14);AL(valid,A);AL(home,A);AL(begin,A);AL(end,A);AL(active,A);AL(width,A);AL(map,A);
 E2I two=2,zero=0;RUN(ncc_e2_fill,2,1,&two,&zero,&stats);
 RUN(ncc_bn_r6_meta,1,F,&O,&V,&F,&r->count,&r->headers,&r->operands,&r->owner,&r->bank,&r->width,&r->begin,&r->end,&s->producer,&r->mir_status,&r->ra_status,&meta);
 RUN(ncc_bn_r6_pack,64,F,&O,&V,&meta,&r->headers,&r->operands,&r->home,&r->begin,&r->end,&h,&o,&valid,&home,&begin,&end,&active,&width,&map);
 AllocationRefinementInput in={F,64,64,h,o,valid,home,begin,end,active,width};if((rc=refine_register_allocation(t,&in,m,4,8,1,&result)))goto done;
 RUN(ncc_bn_r6_commit,64,F,&V,&map,&result.home,&r->home,&stats);
 done:{int e=t->sync(t->user);if(!rc)rc=e;if(result.storage.allocation_count){e=release_rewrite_storage(t,&result.storage);if(!rc)rc=e;}while(n){e=t->release(t->user,owned[--n]);if(!rc)rc=e;}}return rc;
}
