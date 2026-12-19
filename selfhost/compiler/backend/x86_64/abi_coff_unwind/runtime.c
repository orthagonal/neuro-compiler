#include "coff.h"
#include <string.h>
#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
typedef E2I I;typedef unsigned U;typedef unsigned char B;
static void *take(const E2Runtime*r,E2Object*o,size_t n,size_t width){E2Result*s=&o->storage;void*p=0;if(s->error)return 0;if(!n)n=1;if(n>SIZE_MAX/width||s->allocation_count>=128||n*width>SIZE_MAX-s->allocated){s->error=1;return 0;}int rc=r->alloc(r->user,&p,n*width);if(rc||!p){s->error=rc?rc:1;return 0;}s->allocated+=n*width;s->allocations[s->allocation_count++]=p;return p;}
static void call(const E2Runtime*r,E2Object*o,const char*name,I n,I b,void**a){if(o->storage.error||!n)return;if(n>INT_MAX||b>65535){o->storage.error=1;return;}o->storage.error=r->launch(r->user,name,(unsigned)n,(unsigned)b,a);o->storage.launches++;}
#define A(T,n) ((T*)take(r,o,(size_t)(n),sizeof(T)))
#define RUN(name,n,...) do{void*args[]={__VA_ARGS__};call(r,o,#name,n,b,args);}while(0)
#define MAX(a,b) ((a)>(b)?(a):(b))
int e17ax_coff_run(const E2Runtime*r,const E17AXInput*x,I cap,E2Object*o){
 if(!r||!r->alloc||!r->release||!r->sync||!r->launch||!x||!o||cap<184||cap>32000000){fprintf(stderr,"COFF writer host argument/capacity rejection: cap=%lld (allowed 184..32000000)\n",(long long)cap);return 1;}
 I stride=x->unwind_stride?x->unwind_stride:20;if(stride!=20&&stride!=64){fprintf(stderr,"COFF writer unwind stride rejected: %lld\n",(long long)stride);return 1;}I b=x->B,F=x->F,S=x->S,L=x->L,M=x->M,R=x->R,TC=x->TC,DC=x->DC;
 if(b<1||b>65535||F<0||F>21845||S<1||S>1000000||L<2||L>4096||M<0||M>1000000||R<0||R>1000000||TC<0||TC>32000000||DC<0||DC>32000000||b*MAX(MAX(MAX(MAX(cap,TC),DC),S*L),MAX(M,R))>64000000){fprintf(stderr,"COFF writer host dimensions rejected: B=%lld F=%lld S=%lld L=%lld M=%lld R=%lld TC=%lld DC=%lld cap=%lld\n",b,F,S,L,M,R,TC,DC,cap);return 1;}
 if(!x->text_size||!x->data_size||!x->data_alignment||!x->nf||!x->fnbase||!x->fnsize||!x->namelen||!x->meta||!x->head||!x->symmap||!x->ntext||!x->ndata||!x->unwind||!x->names||!x->valid||!x->status||(TC&&!x->text)||(DC&&!x->data)||(M&&!x->text_reloc)||(R&&!x->data_reloc)){fprintf(stderr,"COFF writer pointer contract rejected: ts=%d ds=%d align=%d nf=%d fb=%d fs=%d nameslen=%d meta=%d head=%d map=%d nt=%d nd=%d uw=%d names=%d valid=%d status=%d text=%d data=%d treloc=%d dreloc=%d\n",!!x->text_size,!!x->data_size,!!x->data_alignment,!!x->nf,!!x->fnbase,!!x->fnsize,!!x->namelen,!!x->meta,!!x->head,!!x->symmap,!!x->ntext,!!x->ndata,!!x->unwind,!!x->names,!!x->valid,!!x->status,!!x->text,!!x->data,!!x->text_reloc,!!x->data_reloc);return 1;}
 memset(o,0,sizeof(*o));o->B=b;o->capacity=cap;
 U*err=o->status=A(U,b);I*ns=A(I,b),*p=A(I,b*S),*q=A(I,b*S);U*seen=A(U,b*S),*tc=A(U,b*TC),*dc=A(U,b*DC);B*out=o->bytes=A(B,b*cap),*valid=o->valid=A(B,b);I*layout=o->sections=A(I,b*16),*count=o->count=A(I,b);
 const I *ts=x->text_size,*ds=x->data_size,*align=x->data_alignment,*nf=x->nf,*fb=x->fnbase,*fs=x->fnsize,*nl=x->namelen,*meta=x->meta,*head=x->head,*map=x->symmap,*tr=x->text_reloc,*dr=x->data_reloc,*nt=x->ntext,*nd=x->ndata;const B*text=x->text,*data=x->data,*uw=x->unwind,*names=x->names,*v=x->valid;const U*status=x->status;
 I n=MAX(MAX(TC,DC),MAX(MAX(S,F),MAX(M,R)));RUN(ncc_ax_init,MAX(cap,n),&TC,&DC,&S,&cap,&status,&err,&ns,&p,&seen,&tc,&dc,&out);
 RUN(ncc_ax_count,S,&S,&L,&head,&nl,&ns,&p,&err);
 for(I step=1;step<S;step*=2){RUN(ncc_ax_scan,S,&S,&step,&p,&q);I*t=p;p=q;q=t;}
 RUN(ncc_ax_validate,n,&F,&S,&L,&M,&R,&TC,&DC,&ts,&ds,&align,&nf,&fb,&fs,&meta,&head,&map,&tr,&dr,&nt,&nd,&text,&data,&v,&ns,&seen,&tc,&dc,&err);
  if(getenv("NCC_AX_DIAG")&&r->read_bytes&&!r->sync(r->user)){U ev=0,sv=0;B vv=0;r->read_bytes(r->user,&ev,err,4);r->read_bytes(r->user,&sv,status,4);r->read_bytes(r->user,&vv,v,1);fprintf(stderr,"AX diag err=0x%x input_status=0x%x input_valid=%u\\n",ev,sv,vv);}
 if(stride==64){RUN(ncc_bs_coff_layout,1,&S,&cap,&ts,&ds,&nf,&nt,&nd,&ns,&p,&err,&layout,&count,&valid);}else{RUN(ncc_ax_layout,1,&S,&cap,&ts,&ds,&nf,&nt,&nd,&ns,&p,&err,&layout,&count,&valid);}
 if(stride==64){RUN(ncc_bs_coff_emit,MAX(n,4),&F,&S,&L,&M,&R,&TC,&DC,&cap,&align,&nf,&fb,&fs,&uw,&names,&nl,&meta,&head,&map,&tr,&dr,&nt,&nd,&text,&data,&ns,&p,&layout,&valid,&out);}else{RUN(ncc_ax_emit,MAX(n,4),&F,&S,&L,&M,&R,&TC,&DC,&cap,&align,&nf,&fb,&fs,&uw,&names,&nl,&meta,&head,&map,&tr,&dr,&nt,&nd,&text,&data,&ns,&p,&layout,&valid,&out);}
 if(o->storage.error){int e=o->storage.error;fprintf(stderr,"COFF writer allocation/launch rejected: rc=%d launches=%u allocated=%zu\n",e,o->storage.launches,o->storage.allocated);e2_object_release(r,o);return e;}return 0;
}
