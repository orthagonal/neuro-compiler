/* Direct C17 adaptation of native_e2/reference_e37/resident_batch.py.
 * Host loops inspect only shape/type/path/capacity metadata. Device fill and
 * ordered D2D copies perform all tensor writes. IDs/counts are not decoded. */
#include "arena.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
struct DeviceBatchArena {const E2Runtime*rt;uintptr_t stream;size_t batch,bytes;int valid;ResidentTensorPacket packet;ResidentTensorLeaf*leaf;};
static size_t width(unsigned t){switch(t){case E17AP_I8:case E17AP_U8:case E17AP_BOOL:return 1;case E17AP_I16:case E17AP_U16:case E17AP_F16:case E17AP_BF16:return 2;case E17AP_I32:case E17AP_U32:case E17AP_F32:return 4;case E17AP_I64:case E17AP_U64:case E17AP_F64:case E17AP_C64:return 8;case E17AP_C128:return 16;default:return 0;}}
static int mul(size_t a,size_t b,size_t*r){if(a&&b>SIZE_MAX/a)return 1;*r=a*b;return 0;}
static int bytes(const ResidentTensorLeaf*l,size_t*out){size_t n=width(l->dtype);if(!n||!l->rank||l->rank>E17AP_MAX_RANK)return 1;for(unsigned j=0;j<l->rank;j++)if(mul(n,l->dim[j],&n))return 1;*out=n;return 0;}
static int valid_path(const char*p){if(!p||*p!='/')return 0;for(;*p;p++)if(*p=='~'){++p;if(*p!='0'&&*p!='1')return 0;}return 1;}
static int conflict(const char*a,const char*b){size_t x=strlen(a),y=strlen(b),n=x<y?x:y;return !memcmp(a,b,n)&&(x==y||(x<y?b[x]=='/':a[y]=='/'));}
static const ResidentTensorLeaf* find(const ResidentTensorPacket*p,const char*name){for(size_t j=0;j<p->leaf_count;j++)if(!strcmp(p->leaves[j].path,name))return p->leaves+j;return NULL;}
static int range(const ResidentTensorLeaf*l,size_t n){if(!n)return 1;if(!l->data||!l->storage_base)return 0;uintptr_t d=(uintptr_t)l->data,s=(uintptr_t)l->storage_base;return d>=s&&n<=l->storage_bytes&&d-s<=l->storage_bytes-n&&n-1<=UINTPTR_MAX-d;}
static int req(const ResidentTensorPacket*p,const char*key,unsigned type,unsigned rank,size_t n,size_t last){const ResidentTensorLeaf*l=find(p,key);return l&&l->dtype==type&&l->rank==rank&&(rank<2||l->dim[1]==n)&&(rank<3||l->dim[2]==last);}
static int validate(const ResidentTensorPacket*p){
 if(!p||!p->version||!p->layout||strcmp(p->version,E17AP_VERSION)||strcmp(p->layout,E17AP_LAYOUT)||!p->leaf_count||!p->leaves)return 1;
 for(size_t i=0;i<p->leaf_count;i++){const ResidentTensorLeaf*l=p->leaves+i;size_t n;if(!valid_path(l->path)||!l->contiguous||l->device!=p->device||bytes(l,&n)||l->dim[0]!=1||!range(l,n))return 1;for(size_t j=0;j<i;j++)if(conflict(l->path,p->leaves[j].path))return 1;}
 const ResidentTensorLeaf*r=find(p,"/rows");if(!r||r->rank!=3||r->dtype!=E17AP_I64||r->dim[2]!=7)return 1;size_t c=r->dim[1];
 if(!req(p,"/args",E17AP_I64,3,c,32)||!req(p,"/live",E17AP_U8,2,c,0)||!req(p,"/producer_status",E17AP_U32,1,0,0)||!req(p,"/metadata/targets",E17AP_I64,3,c,2)||!req(p,"/metadata/active",E17AP_U8,2,c,0))return 1;
 static const char*const counts[]={"/counts/n","/counts/nl","/counts/nb","/counts/ne","/counts/nphi","/counts/nedge","/counts/nu","/counts/nf"};
 for(size_t j=0;j<sizeof(counts)/sizeof(*counts);j++)if(!req(p,counts[j],E17AP_I64,1,0,0))return 1;
 return !(req(p,"/metadata/mem",E17AP_I64,2,c,0)&&req(p,"/metadata/rep",E17AP_I64,2,c,0)&&req(p,"/metadata/call",E17AP_I64,2,c,0));
}
static int compatible(const ResidentTensorLeaf*a,const ResidentTensorLeaf*b,int load){if(a->device!=b->device||a->dtype!=b->dtype||a->rank!=b->rank)return 0;for(unsigned d=2;d<a->rank;d++)if(a->dim[d]!=b->dim[d])return 0;return !load||a->rank<2||b->dim[1]<=a->dim[1];}
static char*dupstr(const char*s){size_t n=strlen(s);if(n==SIZE_MAX)return NULL;char*p=malloc(n+1);if(p)memcpy(p,s,n+1);return p;}
int destroy_resident_batch_arena(DeviceBatchArena*a){if(!a)return 0;int err=0;if(a->leaf)for(size_t i=0;i<a->packet.leaf_count;i++){ResidentTensorLeaf*l=a->leaf+i;if(l->data){int r=a->rt->release(a->rt->user,l->data);if(!err)err=r;}free((void*)l->path);}free(a->leaf);free(a);return err;}
int create_resident_batch_arena(const E2Runtime*rt,uintptr_t stream,const ResidentTensorPacket*t,size_t n,size_t batch,DeviceBatchArena**out){
 if(!out)return 1;
 *out=NULL;if(!rt||!rt->alloc||!rt->release||!rt->copy||!rt->launch||!t||!n)return 1;if(!batch)batch=n;
 for(size_t j=0;j<n;j++)if(validate(t+j)||t[j].device!=t[0].device||t[j].leaf_count!=t[0].leaf_count)return 1;
 /* All template schemas and byte-capacity products validated before allocation. */
 for(size_t i=0;i<t[0].leaf_count;i++){const ResidentTensorLeaf*l=t[0].leaves+i;for(size_t j=1;j<n;j++){const ResidentTensorLeaf*x=find(t+j,l->path);if(!x||!compatible(l,x,0))return 1;}}
 DeviceBatchArena*a=calloc(1,sizeof(*a));if(!a)return 2;a->rt=rt;a->stream=stream;a->batch=batch;a->packet=(ResidentTensorPacket){E17AP_VERSION,E17AP_LAYOUT,t[0].device,t[0].leaf_count,NULL};
 if(a->packet.leaf_count>SIZE_MAX/sizeof(*a->leaf))goto invalid;
 a->leaf=calloc(a->packet.leaf_count,sizeof(*a->leaf));if(!a->leaf)goto nomem;a->packet.leaves=a->leaf;
 for(size_t i=0;i<a->packet.leaf_count;i++){const ResidentTensorLeaf*l=t[0].leaves+i;ResidentTensorLeaf*x=a->leaf+i;*x=*l;x->data=NULL;x->storage_base=NULL;x->storage_bytes=0;x->path=dupstr(l->path);if(!x->path)goto nomem;x->dim[0]=batch;if(x->rank>1)for(size_t j=1;j<n;j++){size_t c=find(t+j,l->path)->dim[1];if(c>x->dim[1])x->dim[1]=c;}size_t z;if(bytes(x,&z)||z>SIZE_MAX-a->bytes)goto invalid;x->storage_bytes=z;a->bytes+=z;}
 for(size_t i=0;i<a->packet.leaf_count;i++){ResidentTensorLeaf*l=a->leaf+i;if(l->storage_bytes){int rc=rt->alloc(rt->user,&l->data,l->storage_bytes);if(rc||!l->data){destroy_resident_batch_arena(a);return rc?rc:2;}l->storage_base=l->data;}}
 *out=a;return 0;
 invalid:destroy_resident_batch_arena(a);return 1;
 nomem:destroy_resident_batch_arena(a);return 2;
}
static int overlap(const void*a,size_t x,const void*b,size_t y){if(!x||!y)return 0;uintptr_t p=(uintptr_t)a,q=(uintptr_t)b;return p<=q?q-p<x:p-q<y;}
/* Split only by byte capacity, not tensor values. Existing byte-fill kernel
 * applies signed-index poison or zero padding at device bandwidth. */
static int fill(const E2Runtime*rt,void*p,size_t n,unsigned char v){const size_t chunk=1u<<26;for(size_t j=0;j<n;){E2I k=(E2I)(n-j>chunk?chunk:n-j);void*d=(void*)((uintptr_t)p+j);void*argv[]={&k,&v,&d};int rc=rt->launch(rt->user,"ncc_e2_fill_bytes",(unsigned)k,1,argv);if(rc)return rc;j+=(size_t)k;}return 0;}
int load_resident_batch_arena(DeviceBatchArena*a,uintptr_t stream,const ResidentTensorPacket*p,size_t n,const ResidentTensorPacket**out){
 if(!out)return 1;
 *out=NULL;if(!a||!p||n!=a->batch||stream!=a->stream)return 1;
 /* Validate every leaf before modifying the previously loaded descriptor. */
 for(size_t j=0;j<n;j++){if(validate(p+j)||p[j].device!=a->packet.device||p[j].leaf_count!=a->packet.leaf_count)return 1;for(size_t i=0;i<a->packet.leaf_count;i++){const ResidentTensorLeaf*d=a->leaf+i,*s=find(p+j,d->path);size_t z;if(!s||!compatible(d,s,1)||bytes(s,&z))return 1;if(z)for(size_t k=0;k<a->packet.leaf_count;k++){const ResidentTensorLeaf*v=a->leaf+k;if(v->data&&(s->storage_base==v->storage_base||overlap(s->data,z,v->data,v->storage_bytes)))return 1;}}}
 a->valid=0;const E2Runtime*rt=a->rt;for(size_t i=0;i<a->packet.leaf_count;i++){ResidentTensorLeaf*d=a->leaf+i;size_t total=d->storage_bytes,stride=total/a->batch;int rc=fill(rt,d->data,total,d->dtype>=E17AP_I8&&d->dtype<=E17AP_I64?255:0);if(rc)return rc;for(size_t j=0;j<n;j++){const ResidentTensorLeaf*s=find(p+j,d->path);size_t z;if(bytes(s,&z))return 1;if(z){void*dest=(void*)((uintptr_t)d->data+j*stride);rc=rt->copy(rt->user,dest,s->data,z);if(rc)return rc;}}}
 a->valid=1;*out=&a->packet;return 0;
}
size_t resident_batch_arena_bytes(const DeviceBatchArena*a){return a?a->bytes:0;}
const ResidentTensorPacket*resident_batch_arena_view(const DeviceBatchArena*a){return a&&a->valid?&a->packet:NULL;}
