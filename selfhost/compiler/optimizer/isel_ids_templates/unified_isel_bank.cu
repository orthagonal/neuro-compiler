#include <cuda_runtime.h>
#include "compiler/shared/device_abi/pipeline.h"
#include "b3/ops.h"
#include "unified_isel_rules.h"

static __device__ int ncc_uisel_width(long long type) {
    return type==6||type==7?32:type==8||type==9?64:0;
}

static __device__ int ncc_uisel_walk(const NccUnifiedIselPattern *p,
    const NccUnifiedIselNode *nodes,int C,const long long *rows,
    const long long *args,long long fn,long long block,int pi,int ri,int *map) {
    if(pi<0||pi>=p->n||ri<0||ri>=C)return 0;
    if(map[pi]>=0)return map[pi]==ri;
    const NccUnifiedIselNode *n=nodes+p->node+pi;
    const long long *r=rows+7*ri;
    if(ncc_uisel_width(r[1])!=n->type||r[2]!=block||r[3]!=fn)return 0;
    if(n->attr==1){if(r[0]!=OP_arg||r[5]!=n->value)return 0;}
    else if(n->attr==2){unsigned long long mask=n->type==32?0xffffffffULL:~0ULL;
        if(r[0]!=OP_const||(((unsigned long long)r[5]&mask)!=((unsigned long long)n->value&mask)))return 0;}
    else if(r[0]!=n->op)return 0;
    int arity=0;for(int k=0;k<32;k++)arity+=args[32*ri+k]>=0;
    if(arity!=n->arity)return 0;
    map[pi]=ri;
    if(!n->arity)return 1;
    if(n->arity==1)return ncc_uisel_walk(p,nodes,C,rows,args,fn,block,n->a,(int)args[32*ri],map);
    int saved[64];for(int i=0;i<p->n;i++)saved[i]=map[i];
    if(ncc_uisel_walk(p,nodes,C,rows,args,fn,block,n->a,(int)args[32*ri],map)
       &&ncc_uisel_walk(p,nodes,C,rows,args,fn,block,n->b,(int)args[32*ri+1],map))return 1;
    for(int i=0;i<p->n;i++)map[i]=saved[i];
    if(n->op==OP_add||n->op==OP_mul||n->op==OP_and||n->op==OP_or||n->op==OP_xor){
        if(ncc_uisel_walk(p,nodes,C,rows,args,fn,block,n->a,(int)args[32*ri+1],map)
           &&ncc_uisel_walk(p,nodes,C,rows,args,fn,block,n->b,(int)args[32*ri],map))return 1;
    }
    for(int i=0;i<p->n;i++)map[i]=saved[i];return 0;
}
static __device__ int ncc_uisel_match(const NccUnifiedIselPattern *p,
    const NccUnifiedIselNode *nodes,int root,int C,const long long *rows,
    const long long *args) {
    int map[64];if(p->n<1||p->n>64||p->root<0||p->root>=p->n)return 0;
    for(int i=0;i<p->n;i++)map[i]=-1;
    long long fn=rows[7*root+3],block=rows[7*root+2];
    if(!ncc_uisel_walk(p,nodes,C,rows,args,fn,block,p->root,root,map))return 0;
    for(int i=0;i<p->n;i++)if(map[i]<0)return 0;
    return 1;
}

__global__ static void ncc_uisel_select(int C,const long long *rows,
    const long long *args,const unsigned char *live,int *template_masks) {
    int q=(int)blockIdx.x*blockDim.x+threadIdx.x;if(q>=C)return;
    template_masks[q]=0;if(!live[q])return;
    int mask=0;
    for(int i=0;i<NCC_UNIFIED_ISEL_PATTERN_COUNT;i++){
        const NccUnifiedIselPattern *p=ncc_unified_isel_patterns+i;
        const NccUnifiedIselNode *root=ncc_unified_isel_nodes+p->node+p->root;
        if(rows[7*q]!=root->op||ncc_uisel_width(rows[7*q+1])!=root->type)continue;
        if(ncc_uisel_match(p,ncc_unified_isel_nodes,q,C,rows,args))mask|=p->template_mask;
    }
    template_masks[q]=mask;
}

extern "C" int ncc_unified_isel_select(const E2SSA *s,int *template_masks) {
    if(!s||s->B!=1||s->C<1||s->C>1000000||!s->rows||!s->args||!s->live||!template_masks)return 1;
    unsigned grid=(unsigned)((s->C+127)/128);
    ncc_uisel_select<<<grid,128>>>((int)s->C,(const long long*)s->rows,
        (const long long*)s->args,(const unsigned char*)s->live,template_masks);
    cudaError_t err=cudaGetLastError();if(err!=cudaSuccess)return (int)err;
    err=cudaDeviceSynchronize();return err==cudaSuccess?0:(int)err;
}

__global__ static void ncc_uisel_pick(int O,int C,const float *score,long long *best,
    const long long *headers,const int *template_masks) {
    int q=(int)blockIdx.x*blockDim.x+threadIdx.x;if(q>=2*O)return;
    int mir=q/2;long long ssa=mir<O?headers[16*mir+11]:-1;
    int mask=ssa>=0&&ssa<C?template_masks[ssa]:0,chosen=-1;float value=1.0e30f;
    for(int k=0;k<24;k++)if((mask&(1<<k))&&score[(size_t)q*24+k]<1.0e9f&&score[(size_t)q*24+k]<value){
        value=score[(size_t)q*24+k];chosen=k;
    }
    best[q]=chosen;
}

extern "C" int ncc_unified_isel_pick(int O,int C,const float *score,long long *best,
    const long long *headers,const int *template_masks) {
    if(O<1||C<1||!score||!best||!headers||!template_masks)return 1;
    ncc_uisel_pick<<<(unsigned)((2*O+127)/128),128>>>(O,C,score,best,headers,template_masks);
    cudaError_t err=cudaGetLastError();if(err!=cudaSuccess)return (int)err;
    err=cudaDeviceSynchronize();return err==cudaSuccess?0:(int)err;
}

extern "C" const long long *ncc_unified_isel_templates_host(void) {
    return &ncc_unified_isel_templates[0][0];
}

extern "C" int ncc_unified_isel_upload_templates(long long *device_templates) {
    if(!device_templates)return 1;
    cudaError_t err=cudaMemcpy(device_templates,ncc_unified_isel_templates,
        (size_t)24*15*sizeof(long long),cudaMemcpyHostToDevice);
    if(err!=cudaSuccess)return (int)err;
    err=cudaDeviceSynchronize();return err==cudaSuccess?0:(int)err;
}
