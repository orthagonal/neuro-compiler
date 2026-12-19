/* Shape-only adaptation of resident_ssa.py describe/source_symbols. No host
 * access to tensor contents. Host allocations own descriptors/path strings. */
#include "packet.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
struct StatusPacketView {const E2Runtime *rt;ResidentTensorPacket packet;ResidentTensorLeaf *leaves;size_t capacity;unsigned *status;};
static size_t width(unsigned t){switch(t){case E17AP_I8:case E17AP_U8:case E17AP_BOOL:return 1;case E17AP_I16:case E17AP_U16:case E17AP_F16:case E17AP_BF16:return 2;case E17AP_I32:case E17AP_U32:case E17AP_F32:return 4;case E17AP_I64:case E17AP_U64:case E17AP_F64:case E17AP_C64:return 8;case E17AP_C128:return 16;default:return 0;}}
static int pathok(const char*p){if(!p||*p!='/')return 0;for(;*p;p++)if(*p=='~'){++p;if(*p!='0'&&*p!='1')return 0;}return 1;}
static int conflict(const char*a,const char*b){size_t x=strlen(a),y=strlen(b),n=x<y?x:y;return !memcmp(a,b,n)&&(x==y||(x<y?b[x]=='/':a[y]=='/'));}
static int valid(const ResidentTensorLeaf*l,uintptr_t dev){size_t n=width(l->dtype);if(!n||!l->contiguous||l->device!=dev||l->rank>E17AP_MAX_RANK||!pathok(l->path))return 0;for(unsigned i=0;i<l->rank;i++){if(n&&l->dim[i]>SIZE_MAX/n)return 0;n*=l->dim[i];}if(!n)return 1;uintptr_t d=(uintptr_t)l->data,b=(uintptr_t)l->storage_base;return d&&b&&d>=b&&n<=l->storage_bytes&&d-b<=l->storage_bytes-n&&n-1<=UINTPTR_MAX-d&&d%width(l->dtype)==0;}
static int mapok(const StatusPacketMap*m,uintptr_t dev){if(!m||(m->count&&!m->leaves))return 0;for(size_t i=0;i<m->count;i++){if(!valid(m->leaves+i,dev))return 0;for(size_t j=0;j<i;j++)if(conflict(m->leaves[i].path,m->leaves[j].path))return 0;}return 1;}
static const ResidentTensorLeaf*find(const StatusPacketMap*m,const char*k){for(size_t i=0;i<m->count;i++)if(!strcmp(m->leaves[i].path,k))return m->leaves+i;return NULL;}
static int shape(const ResidentTensorLeaf*l,unsigned dtype,unsigned rank,size_t a,size_t b){return l&&l->dtype==dtype&&l->rank==rank&&(!rank||l->dim[0]==a)&&(rank<2||l->dim[1]==b);}
static int countshape(const ResidentTensorLeaf*l){return shape(l,E17AP_I64,0,0,0);}
static int add(StatusPacketView*v,const char*prefix,const char*key,const ResidentTensorLeaf*l,int batch){if(!l|| (batch&&l->rank>=E17AP_MAX_RANK))return 1;size_t a=strlen(prefix),b=strlen(key);if(a>SIZE_MAX-b-1)return 1;char*path=malloc(a+b+1);if(!path)return 2;memcpy(path,prefix,a);memcpy(path+a,key,b+1);for(size_t i=0;i<v->packet.leaf_count;i++)if(conflict(path,v->leaves[i].path)){free(path);return 1;}
 if(v->packet.leaf_count==v->capacity){size_t c=v->capacity?v->capacity*2:64;if(c<v->capacity||c>SIZE_MAX/sizeof(*v->leaves)){free(path);return 1;}ResidentTensorLeaf*p=realloc(v->leaves,c*sizeof(*p));if(!p){free(path);return 2;}v->capacity=c;v->leaves=p;v->packet.leaves=p;}
 ResidentTensorLeaf*x=v->leaves+v->packet.leaf_count++;*x=*l;x->path=path;if(batch){for(unsigned i=x->rank;i;i--)x->dim[i]=x->dim[i-1];x->dim[0]=1;x->rank++;}return 0;}
int destroy_status_packet_view(StatusPacketView*v){if(!v)return 0;int r=v->status?v->rt->release(v->rt->user,v->status):0;for(size_t i=0;i<v->packet.leaf_count;i++)free((void*)v->leaves[i].path);free(v->leaves);free(v);return r;}
const ResidentTensorPacket*e17aq_packet(const StatusPacketView*v){return v?&v->packet:NULL;}
#define ADD(prefix,key,leaf,batch) do{rc=add(v,prefix,key,leaf,batch);if(rc)goto fail;}while(0)
#define NEED(cond) do{if(!(cond)){rc=1;goto fail;}}while(0)
static int describe_internal(const E2Runtime*rt,uintptr_t dev,const StatusPacketMap*p,const StatusPacketMap*s,const StatusPacketMap*src,const StatusPacketMap*symbols,const StatusPacketMap*types,StatusPacketView**out,const unsigned*nplan,const unsigned*nssa){
 if(!out)return 1;
 *out=NULL;if(!rt||!rt->alloc||!rt->release||!rt->launch||!mapok(p,dev)||!mapok(s,dev)||(symbols?!mapok(symbols,dev):!mapok(src,dev))||(types&&!mapok(types,dev)))return 1;
 StatusPacketView*v=calloc(1,sizeof(*v));if(!v)return 2;v->rt=rt;v->packet=(ResidentTensorPacket){E17AP_VERSION,E17AP_LAYOUT,dev,0,NULL};int rc=0;
 const ResidentTensorLeaf *rows=find(s,"/rows"),*blocks=find(p,"/blocks"),*order=find(s,"/order"),*phi=find(s,"/phi"),*edges=find(s,"/edges"),*acc=find(s,"/accepted"),*orig=find(p,"/origins");
 NEED(rows&&blocks&&order&&phi&&edges&&acc&&orig);size_t C=rows->dim[0],K=blocks->dim[0],E=order->dim[0],P=phi->dim[0],G=edges->dim[0],A=acc->dim[0],F=orig->dim[0];NEED(C<=LLONG_MAX&&K<LLONG_MAX&&E<=LLONG_MAX&&P<=LLONG_MAX&&G<=LLONG_MAX&&A<=UINT_MAX-127u&&F<=LLONG_MAX);
 struct Spec{const char*k;unsigned dt,rank;size_t a,b;const StatusPacketMap*m;const char*prefix;};
 struct Spec spec[]={ {"/rows",E17AP_I64,2,C,7,s,""},{"/args",E17AP_I64,2,C,32,s,""},{"/live",E17AP_U8,1,C,0,s,""},{"/targets",E17AP_I64,2,C,2,s,"/metadata"},{"/mem",E17AP_I64,1,C,0,s,"/metadata"},{"/rep",E17AP_I64,1,C,0,s,"/metadata"},{"/call",E17AP_I64,1,C,0,s,"/metadata"},{"/active",E17AP_U8,1,C,0,s,"/metadata"},{"/phi",E17AP_I64,2,P,3,s,"/metadata"},{"/edges",E17AP_I64,2,G,2,s,"/metadata"},{"/lp",E17AP_I64,1,K+1,0,s,"/metadata"},{"/order",E17AP_I64,1,E,0,s,"/metadata"},{"/reach",E17AP_U8,1,K,0,s,"/metadata"},{"/accepted",E17AP_U8,1,A,0,s,"/metadata"},{"/blocks",E17AP_I64,2,K,4,p,"/metadata"},{"/origins",E17AP_I64,1,F,0,p,"/metadata"}};
 for(size_t i=0;i<sizeof(spec)/sizeof(*spec);i++){struct Spec*t=spec+i;const ResidentTensorLeaf*l=find(t->m,t->k);NEED(shape(l,t->dt,t->rank,t->a,t->b));ADD(t->prefix,t->k,l,1);}
 static const char*const keys[]={"/n","/nl","/nb","/ne","/nphi","/nedge","/nu","/nf"};const E2I*counts[8];for(unsigned i=0;i<8;i++){const ResidentTensorLeaf*l=find(i==7?p:s,keys[i]);NEED(countshape(l));counts[i]=l->data;ADD("/counts",keys[i],l,1);}
 const ResidentTensorLeaf*pc=find(p,"/complete"),*sc=find(s,"/complete");NEED((nplan&&nssa)||(pc&&sc&&(pc->dtype==E17AP_BOOL||pc->dtype==E17AP_U8)&&(sc->dtype==E17AP_BOOL||sc->dtype==E17AP_U8)&&(!pc->rank||(pc->rank==1&&pc->dim[0]==1))&&(!sc->rank||(sc->rank==1&&sc->dim[0]==1))));
 if(symbols){for(size_t i=0;i<symbols->count;i++)ADD("/metadata/symbols",symbols->leaves[i].path,symbols->leaves+i,0);}else{
 const char*sk[]={"/ast_nodes","/ast_count","/terms","/spelling","/token_count","/source","/spans"};for(unsigned i=0;i<7;i++){const ResidentTensorLeaf*l=find(src,sk[i]);NEED(l);if(i==1||i==4)NEED(!l->rank||(l->rank==1&&l->dim[0]==1));ADD("/metadata/symbols",sk[i],l,(i!=1&&i!=4)||!l->rank);}
 const char*pk[]={"/globals","/relocs","/data","/ng","/nd","/nr"};for(unsigned i=0;i<6;i++){const ResidentTensorLeaf*l=find(p,pk[i]);ResidentTensorLeaf empty={pk[i],NULL,NULL,0,dev,i==2?E17AP_U8:E17AP_I64,i==2?1u:2u,1,{0,i==0?5u:2u}};if(i<3&&!l)l=&empty;if(l){if(i>=3){NEED(!l->rank||(l->rank==1&&l->dim[0]==1));}ADD("/metadata/symbols",pk[i],l,i<3||!l->rank);}}
 for(size_t i=0;i<p->count;i++){const ResidentTensorLeaf*l=p->leaves+i;if(!strncmp(l->path,"/string_literals/",17)||!strncmp(l->path,"/signature_index/",17))ADD("/metadata/symbols",l->path,l,1);}}
 if(types){for(size_t i=0;i<types->count;i++)ADD("/metadata/types",types->leaves[i].path,types->leaves+i,0);}else{const char*tk[]={"/vp","/vt","/nv","/array_type_table","/array_type_count","/function_pointer_table","/function_pointer_count","/function_pointer_full_table","/function_pointer_qualifiers","/function_pointer_variadic"};int array=find(p,tk[3])!=NULL,fp=find(p,tk[5])!=NULL;for(unsigned i=0;i<10;i++){if((i==4&&!array)||(i>=6&&!fp))continue;const ResidentTensorLeaf*l=find(p,tk[i]);if(i<2||(i==4&&array)||(i==6&&fp))NEED(l);if(l){int scalar=i==2||i==4||i==6;if(scalar)NEED(!l->rank||(l->rank==1&&l->dim[0]==1));ADD("/metadata/types",tk[i],l,!scalar||!l->rank);}}}
 rc=rt->alloc(rt->user,(void**)&v->status,sizeof(unsigned));if(rc||!v->status){if(!rc)rc=2;goto fail;}ResidentTensorLeaf st={"/producer_status",v->status,v->status,sizeof(unsigned),dev,E17AP_U32,0,1,{0}};ADD("","/producer_status",&st,1);
 E2I one=1,c=C,k=K,e=E,pp=P,g=G,a=A,f=F;unsigned zero=0;void*init[]={&one,&zero,&v->status};rc=rt->launch(rt->user,"ncc_e2_fill_u",1,1,init);if(rc)goto fail;
 const void*pcp=nplan?(const void*)nplan:pc->data,*scp=nssa?(const void*)nssa:sc->data,*ap=acc->data;void*args[]={&c,&k,&e,&pp,&g,&a,&f,&counts[0],&counts[1],&counts[2],&counts[3],&counts[4],&counts[5],&counts[6],&counts[7],&pcp,&scp,&ap,&v->status};rc=rt->launch(rt->user,nplan?"ncc_e17au_status":"ncc_e17aq_status",(unsigned)(A?A:1),1,args);if(rc)goto fail;
 *out=v;return 0;
 fail:destroy_status_packet_view(v);return rc;
}

int create_status_packet_view(const E2Runtime*rt,uintptr_t dev,const StatusPacketMap*p,const StatusPacketMap*s,const StatusPacketMap*src,const StatusPacketMap*symbols,const StatusPacketMap*types,StatusPacketView**out){return describe_internal(rt,dev,p,s,src,symbols,types,out,NULL,NULL);}
int e17aq_describe_native(const E2Runtime*rt,uintptr_t dev,const StatusPacketMap*p,const StatusPacketMap*s,const StatusPacketMap*src,const StatusPacketMap*symbols,const StatusPacketMap*types,StatusPacketView**out,const unsigned*nplan,const unsigned*nssa){if(!nplan||!nssa){if(out)*out=NULL;return 1;}return describe_internal(rt,dev,p,s,src,symbols,types,out,nplan,nssa);}
