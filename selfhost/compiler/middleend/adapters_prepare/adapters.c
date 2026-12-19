#include "adapters.h"
#include <limits.h>
#include <string.h>
static int fit(size_t n){return n&&n<=UINT_MAX-127u;}
static int check(const ResidentTensorLeaf*l,uintptr_t dev,unsigned dt,unsigned rank,size_t a,size_t b){
 if(l->device!=dev||l->dtype!=dt||l->rank!=rank||!l->contiguous||(rank&&l->dim[0]!=a)||(rank==2&&l->dim[1]!=b))return 0;
 size_t w=dt==E17AP_I64?8:1,n=w;for(unsigned i=0;i<rank;i++){if(l->dim[i]>SIZE_MAX/n)return 0;n*=l->dim[i];}
 uintptr_t p=(uintptr_t)l->data,s=(uintptr_t)l->storage_base;return p&&s&&p>=s&&n<=l->storage_bytes&&p-s<=l->storage_bytes-n&&p%w==0&&n-1<=UINTPTR_MAX-p;
}
static int scalar(const ResidentTensorLeaf*l,uintptr_t d){return check(l,d,E17AP_I64,0,0,0)||check(l,d,E17AP_I64,1,1,0);}
static int fill_status(const E2Runtime*r,unsigned*status){E2I one=1;unsigned z=0;void*a[]={&one,&z,&status};return r->launch(r->user,"ncc_e2_fill_u",1,1,a);}
#define CALL(k,n,...) do{void*argv[]={__VA_ARGS__};int rc=r->launch(r->user,k,(unsigned)(n),1,argv);if(rc)return rc;}while(0)
int prepare_analysis_envelope(const E2Runtime*r,uintptr_t dev,const PreparationEnvelope*in,size_t ac,size_t cc,E2I*def,unsigned*status,PreparationEnvelope*out){
 if(!r||!r->launch||!in||!out||!status||!ac||!cc)return 1;
 const ResidentTensorLeaf*l=in->field;size_t A=l[AR_NODES].dim[0],C=l[AR_CST].dim[0],T=l[AR_TERMS].dim[0],S=l[AR_SOURCE].dim[0];
 if(!fit(A)||!fit(C)||!fit(T)||!S||S>LLONG_MAX)return 1;
 if(!check(l+AR_NODES,dev,E17AP_I64,2,A,9)||!check(l+AR_CST,dev,E17AP_I64,2,C,6)||!check(l+AR_DESC,dev,E17AP_I64,2,A,4)||!check(l+AR_VALID,dev,l[AR_VALID].dtype,1,A,0)||(l[AR_VALID].dtype!=E17AP_BOOL&&l[AR_VALID].dtype!=E17AP_U8)||!check(l+AR_STRUCTURAL,dev,l[AR_STRUCTURAL].dtype,1,A,0)||(l[AR_STRUCTURAL].dtype!=E17AP_BOOL&&l[AR_STRUCTURAL].dtype!=E17AP_U8)||!check(l+AR_NODEPTR,dev,E17AP_I64,1,2,0)||!scalar(l+AR_CC,dev)||!check(l+AR_TERMS,dev,E17AP_I64,1,T,0)||!check(l+AR_SPELL,dev,E17AP_I64,1,T,0)||!check(l+AR_SOURCE,dev,E17AP_U8,1,S,0)||!check(l+AR_SPANS,dev,E17AP_I64,2,T,2))return 1;
 if(l[AR_TC].data?!scalar(l+AR_TC,dev):!def)return 1;
 PreparationEnvelope v=*in;ac=ac<A?ac:A;cc=cc<C?cc:C;
 v.field[AR_CST].dim[0]=cc;for(unsigned i=AR_NODES;i<=AR_STRUCTURAL;i++)v.field[i].dim[0]=ac;
 v.field[AR_CC].rank=0;v.field[AR_TC].rank=0;
 E2I a=ac,c=cc,t=T,s=S,one=1;const void*np=l[AR_NODEPTR].data,*cp=l[AR_CC].data,*tp=l[AR_TC].data,*nodes=l[AR_NODES].data,*valid=l[AR_VALID].data,*desc=l[AR_DESC].data,*cst=l[AR_CST].data,*spell=l[AR_SPELL].data,*spans=l[AR_SPANS].data;
 int rc=fill_status(r,status);if(rc)return rc;
 if(!tp){CALL("ncc_e2_fill",1,&one,&t,&def);tp=def;v.field[AR_TC]=(ResidentTensorLeaf){"/token_count",def,def,sizeof(*def),dev,E17AP_I64,0,1,{0}};}
 size_t width=ac>cc?ac:cc;if(T>width)width=T;
 CALL("ncc_e17ar_envelope",width,&a,&c,&t,&s,&np,&cp,&tp,&nodes,&valid,&desc,&cst,&spell,&spans,&status);
 *out=v;return 0;
}
int build_dependency_closure(const E2Runtime*r,E2I N,E2I E,const E2I*seed,const E2I*src,const E2I*dst,const E2I*gate,int rounds,DependencyClosure*w,const E2I**out){
 if(!out)return 1;
 *out=NULL;
 if(!r||!r->launch||!w||!w->status||N<1||E<0||N>UINT_MAX-127u||E>UINT_MAX-127u||!seed||(E&&(!src||!dst||!gate))||rounds<1)return 1;
 E2I*buf[]={w->degree,w->sole,w->parent[0],w->parent[1],w->seed[0],w->seed[1]};
 /* Reject overlapping scratch/input ranges using only address metadata. */
 const void*ptr[]={seed,src,dst,gate,w->status,buf[0],buf[1],buf[2],buf[3],buf[4],buf[5]};size_t n=(size_t)N*8,e=(size_t)E*8;size_t bytes[]={n,e,e,e,4,n,n,n,n,n,n};
 for(unsigned i=4;i<11;i++){uintptr_t a=(uintptr_t)ptr[i];if(!a||a%(i==4?4:8)||bytes[i]-1>UINTPTR_MAX-a)return 1;for(unsigned j=0;j<i;j++)if(bytes[j]){uintptr_t b=(uintptr_t)ptr[j];if(a<=b?b-a<bytes[i]:a-b<bytes[j])return 1;}}
 int rc=fill_status(r,w->status);if(rc)return rc;E2I*d=w->degree,*sole=w->sole,*p=w->parent[0],*pn=w->parent[1],*s=w->seed[0],*sn=w->seed[1];
 CALL("ncc_e17ar_seed",N,&N,&seed,&d,&sole,&s,&w->status);
 if(E){CALL("ncc_e17ar_degree",E,&N,&E,&src,&dst,&gate,&d,&sole,&w->status);}
 CALL("ncc_e17ar_parent",N,&N,&d,&sole,&p);
 for(E2I k=N;k;k>>=1){CALL("ncc_e17ar_double",N,&N,&p,&s,&pn,&sn);E2I*x=p;p=pn;pn=x;x=s;s=sn;sn=x;}
 for(int i=0;i<rounds;i++){CALL("ncc_e17ar_snapshot",N,&N,&s,&sn);if(E){CALL("ncc_e17ar_join",E,&N,&E,&src,&dst,&gate,&d,&s,&sn);}CALL("ncc_e17ar_gather",N,&N,&p,&sn,&s);}
 if(E){CALL("ncc_e17ar_residual",E,&N,&E,&src,&dst,&gate,&s,&w->status);}
 *out=s;return 0;
}
