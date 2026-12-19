#include "runtime.h"
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "spec.h"
typedef E2I I;
typedef unsigned U;
static void fixed_dump(const E2Runtime*t,const char*dir,const char*name,const void*p,size_t n){
    if(!t||!t->read_bytes||!dir||!*dir||!p||!n)return;
    char path[1024];
    if(snprintf(path,sizeof path,"%s\\%s.bin",dir,name)<0||strlen(path)>=sizeof path)return;
    void*b=malloc(n);
    if(!b)return;
    if(!t->read_bytes(t->user,b,p,n)){
        FILE*f=fopen(path,"wb");
        if(f){
            fwrite(b,1,n,f);
            fclose(f);
        }}
    free(b);
}
static const ResidentTensorLeaf*leaf(const ResidentTensorPacket*p,const char*s){
    for(size_t j=0;j<p->leaf_count;j++)if(!strcmp(p->leaves[j].path,s))return p->leaves+j;
    return 0;
}
static int usable(const ResidentTensorLeaf*l,const ResidentTensorPacket*p,unsigned dtype,unsigned rank,size_t B,size_t a,size_t b,size_t*stride){
    if(!l||!l->data||!l->storage_base||!l->contiguous||l->device!=p->device||l->dtype!=dtype||l->rank!=rank||l->dim[0]!=B||(rank>1&&l->dim[1]<a)||(rank>2&&l->dim[2]!=b))return 0;
    size_t z=dtype==E17AP_I64?8:dtype==E17AP_U32?4:1;
    for(unsigned j=1;j<rank;j++){
        if(l->dim[j]>SIZE_MAX/z)return 0;
        z*=l->dim[j];
    }
    uintptr_t x=(uintptr_t)l->data,s=(uintptr_t)l->storage_base;
    if(x<s||B>SIZE_MAX/z||x-s>l->storage_bytes||B*z>l->storage_bytes-(x-s))return 0;
    *stride=z;
    return z<=INT32_MAX;
}
int rewrite_fixed_loop_packet(const E2Runtime*t,ResidentTensorPacket*p,const unsigned char*asset,size_t len,I*good,I*bindings,I*pred){
    if(!t||!t->alloc||!t->release||!t->launch||!t->sync||!p||!p->version||!p->layout||strcmp(p->version,E17AP_VERSION)||strcmp(p->layout,E17AP_LAYOUT)||!asset||len!=BU_BYTES||!good||!bindings||!pred)return 1;
    const ResidentTensorLeaf*l=leaf(p,"/rows"),*st=leaf(p,"/producer_status"),*fields[BU_FIELDS];
    if(!l||!l->rank||!l->dim[0]||l->dim[0]>256)return 1;
    I B=l->dim[0];
    size_t stride[BU_FIELDS],sz;
    int shape=usable(st,p,E17AP_U32,1,B,0,0,&sz);
    for(int i=0;i<BU_FIELDS;i++){
        const struct BUField*s=bu_spec+i;
        fields[i]=leaf(p,s->path);
        shape&=usable(fields[i],p,s->dtype,s->rank,B,s->a,s->b,&stride[i]);
    }
    shape&=fields[BU_ID_ARGS]&&fields[BU_ID_ARGS]->dim[1]==l->dim[1];
    int rc=0;
    void*alloc[12];
    int nalloc=0;
    I*bad=0;
    I*legal=0,*rows=0,*args=0;
    float*x=0,*y=0,*z=0,*logits=0;
#define ALLOC(p,n) do{if(!rc){rc=t->alloc(t->user,(void**)&(p),(n));if(!rc&&!(p))rc=1;if(p)alloc[nalloc++]=(p);}}while(0)
#define RUN(name,L,N,...) do{void*_launch_args[]={__VA_ARGS__};if(!rc)rc=t->launch(t->user,#name,(unsigned)(L),(unsigned)(N),_launch_args);}while(0)
#define PTR(off) ((const float*)(asset+(off)))
#define DENSE(R,N,M,in,W,D,out) do{I rr=R,nn=N,mm=M;const float*w=PTR(W),*b=PTR(D);const float*v=(in);float*o=(out);RUN(ncc_e8_dense,mm,rr,&rr,&nn,&mm,&v,&w,&b,&o);}while(0)
#define GELU(R,N,in,out) do{I rr=R,nn=N;float*v=(in),*o=(out);RUN(ncc_e8_gelu,nn,rr,&rr,&nn,&v,&o);}while(0)
#define POS(R,N,M,K,in,P,out) do{I rr=R,nn=N,mm=M,kk=K;const float*v=in,*pp=PTR(P);float*o=out;RUN(ncc_bu_pos,nn+mm,rr,&rr,&nn,&mm,&kk,&v,&pp,&o);}while(0)
    ALLOC(bad,B*8);
    ALLOC(legal,4*8);
    if(!shape){
        I bytes=B*8;/* explicit zero kernel, no device read */RUN(ncc_bu_zero,B,1,&B,&good);
        goto end;
    }
    ALLOC(rows,170*7*8);
    ALLOC(args,170*32*8);
    ALLOC(x,2560*128*4);
    ALLOC(y,2560*128*4);
    ALLOC(z,160*192*4);
    ALLOC(logits,2560*153*4);
    const void*sp=st->data;
    RUN(ncc_bu_init,B,1,&B,&sp,&bad);
    for(int i=0;i<BU_FIELDS;i++){
        I s=stride[i],n=bu_spec[i].bytes;
        const void*v=fields[i]->data,*ref=asset+bu_spec[i].off;
        RUN(ncc_bu_match,(n+15)/16,B,&B,&s,&n,&v,&ref,&bad);
    }
    DENSE(4,12,128,PTR(BU_FEATURES),BU_ENC_0_WEIGHT,BU_ENC_0_BIAS,x);
    GELU(4,128,x,y);
    DENSE(4,128,96,y,BU_ENC_2_WEIGHT,BU_ENC_2_BIAS,x);
    {I rr=4,nn=96;
        const float*w=PTR(BU_ENC_3_WEIGHT),*b=PTR(BU_ENC_3_BIAS);
        RUN(ncc_e8_norm,nn,rr,&rr,&nn,&x,&w,&b,&y);
    }
    POS(160,96,96,40,y,BU_POS,z);
    DENSE(160,192,96,z,BU_H_0_WEIGHT,BU_H_0_BIAS,x);
    GELU(160,96,x,y);
    DENSE(160,96,96,y,BU_H_2_WEIGHT,BU_H_2_BIAS,z);
    POS(2560,96,32,16,z,BU_TPOS,x);
    DENSE(2560,128,96,x,BU_OUT_0_WEIGHT,BU_OUT_0_BIAS,y);
    GELU(2560,96,y,x);
    DENSE(2560,96,153,x,BU_OUT_2_WEIGHT,BU_OUT_2_BIAS,logits);
    RUN(ncc_bu_argmax,2560,1,&logits,&pred);
    RUN(ncc_bu_decode,4,1,&asset,&pred,&legal,&bindings,&rows,&args);
    RUN(ncc_bu_gate,B,1,&B,&legal,&bad,&good);
    for(int i=0;i<BU_FIELDS;i++)if(bu_spec[i].patchn){
        I s=stride[i],n=bu_spec[i].patchn;
        const void*patch=asset+bu_spec[i].patch;
        void*v=fields[i]->data;
        RUN(ncc_bu_patch,n,B,&B,&s,&n,&patch,&good,&v);
    }
    I C=l->dim[1];
    const void*dy=asset+BU_DYNAMIC;
    void*rp=fields[BU_ID_ROWS]->data,*ap=fields[BU_ID_ARGS]->data;
    RUN(ncc_bu_dynamic,170,B,&B,&C,&dy,&good,&rows,&args,&rp,&ap);
    if(getenv("NCC_FIXED_DUMP_DIR")&&t->read_bytes){
        fixed_dump(t,getenv("NCC_FIXED_DUMP_DIR"),"rows",l->data,(size_t)C*7*8);
        const ResidentTensorLeaf*aa=leaf(p,"/args"),*ll=leaf(p,"/live");
        if(aa)fixed_dump(t,getenv("NCC_FIXED_DUMP_DIR"),"args",aa->data,(size_t)C*32*8);
        if(ll)fixed_dump(t,getenv("NCC_FIXED_DUMP_DIR"),"live",ll->data,(size_t)C);
    }
    end: {int e=t->sync(t->user);
        if(!rc)rc=e;
        if(!rc&&getenv("NCC_DIAGNOSTIC_STAGES")&&t->read_capacity){
            I hb=0,hl[4]={0,0,0,0};
            int q=t->read_capacity(t->user,&hb,bad);
            if(!q)for(int j=0;j<4;j++)q=t->read_capacity(t->user,&hl[j],legal+j);
            if(q)rc=q;
else fprintf(stderr,"fixed-loop gate: shape=%d bad=%lld legal=%lld,%lld,%lld,%lld\n",
                shape,(long long)hb,(long long)hl[0],(long long)hl[1],(long long)hl[2],
                (long long)hl[3]);
        }while(nalloc){
            e=t->release(t->user,alloc[--nalloc]);
            if(!rc)rc=e;
        }
        return rc;
    }
}
