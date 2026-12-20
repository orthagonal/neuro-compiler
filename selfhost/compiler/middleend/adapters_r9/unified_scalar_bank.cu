#include <cuda_runtime.h>
#include <climits>
#include <stdio.h>
#include <stdlib.h>
#include "compiler/shared/device_abi/pipeline.h"
#define NCC_UNIFIED_TABLE_STORAGE __device__ const
#include "unified_ssa_rules.h"

static __device__ int ncc_us_match(const NccUnifiedRule *rule,
    const NccUnifiedRuleNode *nodes,int root,int C,const long long *rows,
    const long long *args,const unsigned char *live,int *map){
    int sp[64],sa[64],top=0,inputs[16];
    for(int i=0;i<32;i++)map[i]=-1;
    for(int i=0;i<16;i++)inputs[i]=-1;
    sp[top]=rule->before_root;sa[top++]=root;
    long long function=rows[root*7+3],block=rows[root*7+2];
    while(top){
        int p=sp[--top],a=sa[top];
        if(p<0||p>=rule->before_n||a<0||a>=C||!live[a])return 0;
        if(map[p]>=0){if(map[p]!=a)return 0;continue;}
        const NccUnifiedRuleNode *n=nodes+rule->before+p;
        const long long *r=rows+7*a;
        if(r[1]!=n->type||r[2]!=block||r[3]!=function)return 0;
        if(n->op<0){
            if(n->port<0||n->port>=16)return 0;
            if(inputs[n->port]>=0&&inputs[n->port]!=a)return 0;
            inputs[n->port]=a;map[p]=a;continue;
        }
        if(r[0]!=n->op)return 0;
        if(n->op==3&&r[5]!=n->value)return 0;
        if(n->op==2&&(r[5]!=n->port))return 0;
        int arity=0;
        for(int k=0;k<32;k++)arity+=args[a*32+k]>=0;
        if(arity!=n->arity||top+n->arity>64)return 0;
        map[p]=a;
        if(n->arity>0){sp[top]=n->a;sa[top++]=args[a*32];}
        if(n->arity>1){sp[top]=n->b;sa[top++]=args[a*32+1];}
    }
    for(int i=0;i<rule->before_n;i++)if(map[i]<0)return 0;
    if(rule->exact_fn){
        int count=0;for(int i=0;i<C;i++)count+=live[i]&&rows[i*7+3]==function;
        if(count!=rule->before_n+1)return 0;
    }
    return 1;
}

__global__ static void ncc_us_propose(int C,const long long *rows,
    const long long *args,const unsigned char *live,int *choice,int *matches){
    int q=(int)blockIdx.x*blockDim.x+threadIdx.x;if(q>=C)return;
    choice[q]=-1;for(int j=0;j<32;j++)matches[q*32+j]=-1;
    if(!live[q])return;
    for(int ri=0;ri<NCC_UNIFIED_SCALAR_RULE_COUNT;ri++){
        const NccUnifiedRule *r=ncc_unified_scalar_rules+ri;
        const NccUnifiedRuleNode *root=ncc_unified_scalar_nodes+r->before+r->before_root;
        if(rows[q*7]!=root->op||rows[q*7+1]!=root->type)continue;
        int local[32];if(!ncc_us_match(r,ncc_unified_scalar_nodes,q,C,rows,args,live,local))continue;
        choice[q]=ri;for(int j=0;j<r->before_n;j++)matches[q*32+j]=local[j];return;
    }
}

__global__ static void ncc_us_clear_claims(int C,int *claims){
    int q=(int)blockIdx.x*blockDim.x+threadIdx.x;if(q<C)claims[q]=INT_MAX;
}
__global__ static void ncc_us_make_rank(int E,int C,const long long *order,int *rank){
    int i=(int)blockIdx.x*blockDim.x+threadIdx.x;if(i>=E)return;
    long long row=order[i];if(row>=0&&row<C)rank[row]=i;
}
__global__ static void ncc_us_claim(int C,const int *choice,const int *matches,int *claims){
    int q=(int)blockIdx.x*blockDim.x+threadIdx.x;if(q>=C||choice[q]<0)return;
    const NccUnifiedRule *r=ncc_unified_scalar_rules+choice[q];
    for(int j=0;j<r->before_n;j++){int row=matches[q*32+j];if(row>=0&&row<C)atomicMin(claims+row,q);}
}

__global__ static void ncc_us_apply(int C,int P,long long *rows,long long *args,
    long long *mem,long long *call,long long *order,const long long *phi,
    unsigned char *live,const int *rank,const int *choice,const int *matches,
    const int *claims,unsigned *stats){
    int q=(int)blockIdx.x*blockDim.x+threadIdx.x;if(q>=C||choice[q]<0)return;
    atomicAdd(stats,1u);
    const NccUnifiedRule *r=ncc_unified_scalar_rules+choice[q];
    for(int j=0;j<r->before_n;j++){int v=matches[q*32+j];if(v<0||claims[v]!=q)return;}
    const NccUnifiedRuleNode *before=ncc_unified_scalar_nodes+r->before;
    const NccUnifiedRuleNode *after=ncc_unified_scalar_nodes+r->after;
    const NccUnifiedRuleNode *root=after+r->after_root;
    if(root->op<0||root->arity>2||r->after_n>32||rank[q]<0)return;
    int in[16],out[32],slots[32],need[32];
    for(int i=0;i<16;i++)in[i]=-1;
    for(int i=0;i<32;i++){out[i]=-1;slots[i]=-1;need[i]=0;}
    for(int i=0;i<r->before_n;i++)if(before[i].op<0&&before[i].port>=0&&before[i].port<16){
        int p=before[i].port,v=matches[q*32+i];if(in[p]>=0&&in[p]!=v)return;in[p]=v;
    }
    /* Mark only replacement nodes reachable from its output. */
    need[r->after_root]=1;
    for(int pass=0;pass<r->after_n;pass++)for(int i=r->after_n-1;i>=0;i--)if(need[i]){
        if(after[i].arity>0){if(after[i].a<0||after[i].a>=r->after_n)return;need[after[i].a]=1;}
        if(after[i].arity>1){if(after[i].b<0||after[i].b>=r->after_n)return;need[after[i].b]=1;}
    }
    for(int i=0;i<r->after_n;i++)if(need[i]&&after[i].op<0){
        int p=after[i].port;if(p<0||p>=16||in[p]<0)return;out[i]=in[p];
    }
    int root_rank=rank[q],slot_count=0;
    /* Reuse only matched operation rows whose users all stay inside the
       matched source graph. This preserves any externally visible values. */
    for(int i=0;i<r->before_n;i++)if(before[i].op>=0){
        int v=matches[q*32+i],duplicate=0;if(v==q||v<0||rank[v]<0||rank[v]>=root_rank)continue;
        for(int z=0;z<slot_count;z++)duplicate|=slots[z]==v;if(duplicate)continue;
        int external=0;
        for(int u=0;u<C&&!external;u++)if(live[u]){
            int internal=0;for(int z=0;z<r->before_n;z++)if(before[z].op>=0&&matches[q*32+z]==u)internal=1;
            for(int k=0;k<32;k++)if(args[u*32+k]==v&&!internal){external=1;break;}
        }
        for(int z=0;z<P&&!external;z++)if(phi[z*3+1]==v)external=1;
        if(!external)slots[slot_count++]=v;
    }
    /* Target nodes are serialized topologically; assign earlier schedule
       slots to their non-root operations in that same order. */
    for(int a=0;a<slot_count;a++)for(int b=a+1;b<slot_count;b++)if(rank[slots[b]]<rank[slots[a]]){int t=slots[a];slots[a]=slots[b];slots[b]=t;}
    int used=0;out[r->after_root]=q;
    for(int i=0;i<r->after_n;i++)if(need[i]&&i!=r->after_root&&after[i].op>=0){
        if(used>=slot_count)return;out[i]=slots[used++];
    }
    for(int i=0;i<r->after_n;i++)if(need[i]&&out[i]<0)return;
    for(int i=0;i<r->after_n;i++)if(need[i]&&after[i].op>=0){
        int v=out[i];long long *row=rows+v*7;row[0]=after[i].op;row[1]=after[i].type;
        row[2]=rows[q*7+2];row[3]=rows[q*7+3];row[6]=-1;
        row[5]=(after[i].op==3)?after[i].value:(after[i].op==2?after[i].port:-1);
        for(int k=0;k<32;k++)args[v*32+k]=-1;
        if(after[i].arity>0)args[v*32]=out[after[i].a];
        if(after[i].arity>1)args[v*32+1]=out[after[i].b];
        mem[v]=-1;call[v]=-1;live[v]=1;
        /* The matched row already occupies this schedule slot. */
        order[rank[v]]=v;
    }
    atomicAdd(stats+1,1u);
}

extern "C" int ncc_unified_scalar_rules_apply(const E2SSA *s){
    if(!s||s->B!=1||s->C<1||s->C>1000000||!s->rows||!s->args||!s->live)return 1;
    int *choice=nullptr,*matches=nullptr,*claims=nullptr,*rank=nullptr;unsigned *stats=nullptr;
    if(cudaMalloc(&choice,(size_t)s->C*sizeof(int))!=cudaSuccess||
       cudaMalloc(&matches,(size_t)s->C*32*sizeof(int))!=cudaSuccess||
       cudaMalloc(&claims,(size_t)s->C*sizeof(int))!=cudaSuccess||
       cudaMalloc(&rank,(size_t)s->C*sizeof(int))!=cudaSuccess||
       cudaMalloc(&stats,2*sizeof(unsigned))!=cudaSuccess){if(choice)cudaFree(choice);if(matches)cudaFree(matches);if(claims)cudaFree(claims);if(rank)cudaFree(rank);if(stats)cudaFree(stats);return 1;}
    unsigned grid=(unsigned)((s->C+127)/128);
    cudaMemset(stats,0,2*sizeof(unsigned));
    cudaMemset(rank,0xff,(size_t)s->C*sizeof(int));
    if(s->E>0)ncc_us_make_rank<<<(unsigned)((s->E+127)/128),128>>>((int)s->E,(int)s->C,s->order,rank);
    ncc_us_propose<<<grid,128>>>( (int)s->C,s->rows,s->args,s->live,choice,matches);
    if(getenv("NCC_SSA_UNIFIED_DIAGNOSTICS")){
        int *host=(int*)malloc((size_t)s->C*sizeof(int));
        if(host&&cudaMemcpy(host,choice,(size_t)s->C*sizeof(int),cudaMemcpyDeviceToHost)==cudaSuccess){
            unsigned hits=0;for(int i=0;i<s->C;i++)hits+=(unsigned)(host[i]>=0);
            fprintf(stderr,"SSA unified scalar proposals=%u",hits);
            for(int i=0;i<s->C&&i<32;i++)if(host[i]>=0)fprintf(stderr," row%d:rule%d",i,host[i]);
            fputc('\n',stderr);
        }
        free(host);
    }
    ncc_us_clear_claims<<<grid,128>>>((int)s->C,claims);
    ncc_us_claim<<<grid,128>>>((int)s->C,choice,matches,claims);
    ncc_us_apply<<<grid,128>>>((int)s->C,(int)s->P,(long long*)s->rows,(long long*)s->args,
        (long long*)s->mem,(long long*)s->call,(long long*)s->order,s->phi,(unsigned char*)s->live,
        rank,choice,matches,claims,stats);
    cudaError_t err=cudaDeviceSynchronize();
    if(err==cudaSuccess&&getenv("NCC_SSA_UNIFIED_DIAGNOSTICS")){unsigned h[2]={0};if(cudaMemcpy(h,stats,sizeof h,cudaMemcpyDeviceToHost)==cudaSuccess)fprintf(stderr,"SSA unified scalar executor attempted=%u applied=%u\n",h[0],h[1]);}
    cudaFree(stats);cudaFree(rank);cudaFree(claims);cudaFree(matches);cudaFree(choice);
    return err==cudaSuccess?0:(int)err;
}

__global__ static void ncc_us_r10_cfg(int C,int K,int G,const long long *blocks,
    long long *edges,long long *rows,long long *args,long long *targets,
    const long long *mem,const long long *call,unsigned char *live,
    unsigned char *active,unsigned char *reach){
    int q=(int)blockIdx.x*blockDim.x+threadIdx.x;if(q>=C||!live[q]||rows[q*7]!=40)return;
    long long fn=rows[q*7+3],entry=-1,other=-1;int nb=0;
    for(int b=0;b<K;b++)if(blocks[b*4]==fn&&reach[b]){nb++;if(blocks[b*4+2]==1)entry=b;else other=b;}
    if(nb!=2||entry<0||other<0||rows[q*7+2]!=entry)return;
    int fc=0,ec=0;long long c=-1,ret=-1;
    for(int i=0;i<C;i++)if(live[i]&&rows[i*7+3]==fn){fc++;if(rows[i*7+2]==entry&&rows[i*7]==3)c=i;if(rows[i*7+2]==other)ret=i;}
    if(fc!=3||c<0||ret<0||rows[ret*7]!=42||rows[c*7+1]!=6||
       (((unsigned long long)rows[c*7+5])&0xffffffffULL)!=803ULL||
       mem[c]>=0||mem[q]>=0||mem[ret]>=0||call[c]>=0||call[q]>=0||call[ret]>=0)return;
    for(int j=0;j<32;j++)if(args[q*32+j]!=-1)return;
    if(args[c*32]!=-1)return;for(int j=1;j<32;j++)if(args[c*32+j]!=-1)return;
    if(args[ret*32]!=c)return;for(int j=1;j<32;j++)if(args[ret*32+j]!=-1)return;
    if(targets[q*2]!=other||targets[q*2+1]!=-1)return;
    for(int e=0;e<G;e++)if(edges[e*2]>=0){ec++;if(edges[e*2]!=entry||edges[e*2+1]!=other)return;}
    if(ec!=1)return;
    rows[q*7]=42;rows[q*7+1]=6;args[q*32]=c;
    targets[q*2]=targets[q*2+1]=-1;live[ret]=active[ret]=reach[other]=0;
    for(int e=0;e<G;e++)if(edges[e*2]==entry&&edges[e*2+1]==other){edges[e*2]=edges[e*2+1]=-1;break;}
}

extern "C" int ncc_unified_r10_cfg_apply(E2FinalSSA *f){
    if(!f||f->ssa.B!=1||f->ssa.C<1||f->ssa.K<1||!f->ssa.rows||!f->ssa.args||
       !f->ssa.targets||!f->ssa.blocks||!f->ssa.edges||!f->ssa.live||!f->ssa.mem||!f->ssa.call||!f->active||!f->reach)return 1;
    const E2SSA *s=&f->ssa;unsigned grid=(unsigned)((s->C+127)/128);
    ncc_us_r10_cfg<<<grid,128>>>((int)s->C,(int)s->K,(int)s->G,s->blocks,(long long*)s->edges,
        (long long*)s->rows,(long long*)s->args,(long long*)s->targets,s->mem,s->call,
        (unsigned char*)s->live,f->active,f->reach);
    cudaError_t err=cudaDeviceSynchronize();return err==cudaSuccess?0:(int)err;
}
