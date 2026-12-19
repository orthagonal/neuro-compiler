#include "runtime.h"
#include "compiler/middleend/graph_bdd/runtime.h"
#include <limits.h>
#include <stdint.h>
int e12_prepare_tiles_target(const E2Runtime*a,const E2Runtime*reg,const E2Runtime*r19,E2I Q,const RegionalCandidates*c,int tile,E2I tiles,InlineTileWorkspace*i,const GraphRewriteAssets*k5,int win){
 if(!a||!a->alloc||!a->release||!a->sync||!reg||!r19||!c||!i||Q<1||Q>INT_MAX||tile<1||tile>512||c->C<3||c->C>32||tiles<0||tiles>(Q+tile-1)/tile||(E2I)tile*c->C*c->C*18>8000000)return 1;
 int C=c->C;PackedMachineGraph x={.B=tile,.C=C};MachineGraphCode r={0};unsigned*eligible=0;E2I*slot=0;int rc=clear_inline_tile_workspace(a,Q,i);void **buf[]={(void**)&x.op,(void**)&x.width,(void**)&x.value,(void**)&x.refs,(void**)&x.count,(void**)&r.bytes,(void**)&r.length,(void**)&r.recipe,(void**)&r.kind,(void**)&eligible,(void**)&slot};size_t sz[]={4UL*tile*C,4UL*tile*C,8UL*tile*C,8UL*tile*C,4UL*tile,64UL*tile*C,4UL*tile,4UL*tile,4UL*tile,4UL*tile,8UL*tile};
 for(int j=0;j<11&&!rc;j++)rc=a->alloc(a->user,buf[j],sz[j]);
 for(E2I t=0;t<tiles&&!rc;t++){rc=gather_regional_candidates(reg,Q,c,t*tile,&x,eligible,slot);if(!rc)rc=k5?optimize_packed_machine_graph_for_target(a,r19,&x,eligible,k5,&r,win):(win?e10_optimize_win64(r19,&x,&r):e10_optimize(r19,&x,&r));if(!rc)rc=scatter_inline_tiles(a,Q,C,tile,eligible,slot,&r,i);}
 int e=a->sync(a->user);if(!rc)rc=e;for(int j=0;j<11;j++)if(*buf[j]){e=a->release(a->user,*buf[j]);if(!rc)rc=e;}return rc;
}

int e12_prepare_tiles(const E2Runtime*a,const E2Runtime*reg,const E2Runtime*r19,E2I Q,const RegionalCandidates*c,int tile,E2I tiles,InlineTileWorkspace*i){return e12_prepare_tiles_k5(a,reg,r19,Q,c,tile,tiles,i,0);}

int e12_prepare_tiles_k5(const E2Runtime*a,const E2Runtime*b,const E2Runtime*c,E2I Q,const RegionalCandidates*d,int tile,E2I tiles,InlineTileWorkspace*i,const GraphRewriteAssets*k5){return e12_prepare_tiles_target(a,b,c,Q,d,tile,tiles,i,k5,0);}
