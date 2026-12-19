#include "resident.h"
#include "compiler/middleend/dependencies_ssa_packed_packed_bits/dependencies.h"
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
struct E17AUResident {const E2Runtime *rt; E2FinalSSA final; StatusPacketView *view; E2I *safe_counts; int finalized;};
static ResidentTensorLeaf leaf(const char*path,const void*data,uintptr_t dev,unsigned dtype,unsigned rank,size_t a,size_t b){size_t w=dtype==E17AP_I64?8:1;return(ResidentTensorLeaf){path,(void*)data,data,w*(rank?a:1)*(rank==2?b:1),dev,dtype,rank,1,{a,b}};}
#define I1(k,p,a) leaf(k,p,dev,E17AP_I64,1,a,0)
#define I2(k,p,a,b) leaf(k,p,dev,E17AP_I64,2,a,b)
#define U1(k,p,a) leaf(k,p,dev,E17AP_U8,1,a,0)
#define IS(k,p) leaf(k,p,dev,E17AP_I64,0,0,0)
static const E2I* offset(const E2I*p,size_t i){return(const E2I*)((uintptr_t)p+i*sizeof(E2I));}
int e17au_finalize_packet(const E2Runtime*rt,uintptr_t dev,const E2Plan*p,const unsigned*status,const StatusPacketMap*symbols,const StatusPacketMap*types,int rr,int ur,int lr,int packed,E17AUResident**out){
 if(!out)return 1;*out=NULL;if(!rt||!p||!p->counts||!status||!symbols||p->B!=1||(packed!=0&&packed!=1)||!rt->alloc||!rt->release||!rt->launch||!rt->copy||!rt->sync)return 1;
 E17AUResident*r=calloc(1,sizeof(*r));if(!r)return 2;r->rt=rt;int rc=rt->alloc(rt->user,(void**)&r->safe_counts,6*sizeof(E2I));if(rc||!r->safe_counts){free(r);return rc?rc:2;}
 const E2I*counts=p->counts;void*args[]={&status,&counts,&r->safe_counts};rc=rt->launch(rt->user,"ncc_e17au_gate",6,1,args);if(rc){e17au_release(r);return rc;}E2Plan safe=*p;safe.counts=r->safe_counts;
 rc=(packed?e15_plan_run_packed:e2_plan_run)(rt,&safe,rr,ur,lr,&r->final);if(rc){e17au_release(r);return rc;}r->finalized=1;
 const E2FinalSSA*f=&r->final;const E2SSA*z=&f->ssa;size_t C=z->C,K=z->K,E=z->E,P=z->P,G=z->G,A=p->A,F=z->F,V=p->V;
 ResidentTensorLeaf pl[]={I2("/blocks",p->blocks,K,4),I1("/origins",p->origins,F),I1("/vp",p->vp,F+1),I1("/vt",p->vt,V),IS("/nf",offset(p->counts,1)),IS("/nv",offset(p->counts,2))};
 ResidentTensorLeaf sl[]={I2("/rows",z->rows,C,7),I2("/args",z->args,C,32),U1("/live",z->live,C),I2("/targets",z->targets,C,2),I1("/mem",z->mem,C),I1("/rep",f->rep,C),I1("/call",z->call,C),U1("/active",f->active,C),I2("/phi",z->phi,P,3),I2("/edges",z->edges,G,2),I1("/lp",f->lp,K+1),I1("/order",z->order,E),U1("/reach",f->reach,K),U1("/accepted",f->accepted,A),IS("/n",offset(z->counts,0)),IS("/nl",offset(z->counts,1)),IS("/nb",offset(z->counts,2)),IS("/ne",offset(z->counts,3)),IS("/nphi",offset(z->counts,4)),IS("/nedge",offset(z->counts,5)),IS("/nu",offset(z->counts,6))};
 StatusPacketMap pm={sizeof(pl)/sizeof(*pl),pl},sm={sizeof(sl)/sizeof(*sl),sl};rc=e17aq_describe_native(rt,dev,&pm,&sm,NULL,symbols,types,&r->view,status,z->producer);if(rc){e17au_release(r);return rc;}*out=r;return 0;
}
const ResidentTensorPacket*e17au_packet(const E17AUResident*r){return r?e17aq_packet(r->view):NULL;}
int e17au_release(E17AUResident*r){if(!r)return 0;int rc=r->rt->sync(r->rt->user);int e=destroy_status_packet_view(r->view);if(!rc)rc=e;if(r->finalized){e=e2_plan_release(r->rt,&r->final);if(!rc)rc=e;}if(r->safe_counts){e=r->rt->release(r->rt->user,r->safe_counts);if(!rc)rc=e;}free(r);return rc;}

const E2FinalSSA*e17au_final(const E17AUResident*r){return r&&r->finalized?&r->final:NULL;}
