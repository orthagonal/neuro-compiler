/* PE-only frozen placement weights; same bounded coarsening policy as the
 * standalone ELF experiment, with independent width-48 checkpoint. */
#include "../c17/inference.h"
#include "graph_seed.h"
#define PE_LEAF 24u
#define PE_MODEL_COUNT 33507u
static const char *pe_weights_path;
static size_t pe_candidates=1,pe_count;
static float *pe_params;
static Sec **pe_sections;
static int64_t *pe_order;
static uint64_t pe_mix(uint64_t x){x^=x>>30;x*=UINT64_C(0xbf58476d1ce4e5b9);x^=x>>27;x*=UINT64_C(0x94d049bb133111eb);return x^(x>>31);}
static void pe_propose(int64_t *dst,const int64_t *seed,size_t n,size_t lane){
 for(size_t i=0;i<n;i++)dst[i]=seed[i];if(n<2||lane==1)return;
 if(lane==2){for(size_t i=0;i<n;i++)dst[i]=seed[n-1-i];return;}
 uint64_t state=pe_mix(lane+UINT64_C(0x9e3779b97f4a7c15));
 size_t edits=1+(lane-3)%8;for(size_t j=0;j<edits;j++){state=pe_mix(state+1);size_t a=state%n;state=pe_mix(state+1);size_t b=state%n;
 if(lane&1){int64_t x=dst[a];dst[a]=dst[b];dst[b]=x;}else{if(a>b){size_t t=a;a=b;b=t;}while(a<b){int64_t t=dst[a];dst[a++]=dst[b];dst[b--]=t;}}}
}
static int pe_infer(const int64_t *sz,const int64_t *e,const float *w,size_t n,size_t k,int64_t *order){
 if(n<=PE_LEAF){float start[PE_LEAF],pair[PE_LEAF*PE_LEAF];unsigned char taken[PE_LEAF]={0};if(nl_graph_logits(sz,e,w,n,k,n,48,pe_params,PE_MODEL_COUNT,start,pair))die("native PE GNN inference",0);for(size_t j=0;j<n;j++){const float *row=j?pair+order[j-1]*n:start;size_t best=n;for(size_t x=0;x<n;x++)if(!taken[x]&&(best==n||row[x]>row[best]))best=x;order[j]=(int64_t)best;taken[best]=1;}return 1;}
 size_t g=(n+PE_LEAF-1)/PE_LEAF;size_t *count=mem(g+1,sizeof(size_t)),*first=mem(g+1,sizeof(size_t));int64_t *le=mem(k*2,8),*ce=mem(k*2,8),*cs=mem(g,8),*co=mem(g,8),*lo=mem(n,8);float *lw=mem(k,sizeof(float)),*cw=mem(k,sizeof(float));size_t cap=1;while(cap<2*k+1)cap*=2;size_t *table=mem(cap,sizeof(size_t));if(!count||!first||!le||!ce||!cs||!co||!lo||!lw||!cw||!table)die("placement hierarchy allocation",0);
 for(size_t j=0;j<n;j++)cs[j/PE_LEAF]+=(int64_t)align((uint64_t)sz[j],16);
 for(size_t j=0;j<k;j++){size_t a=(size_t)e[2*j]/PE_LEAF,b=(size_t)e[2*j+1]/PE_LEAF;if(a==b)count[a]++;}
 for(size_t j=0;j<g;j++)first[j+1]=first[j]+count[j];for(size_t j=0;j<g;j++)count[j]=first[j];
 size_t nk=0;for(size_t j=0;j<k;j++){size_t a=(size_t)e[2*j]/PE_LEAF,b=(size_t)e[2*j+1]/PE_LEAF;if(a==b){size_t q=count[a]++;le[2*q]=e[2*j]%PE_LEAF;le[2*q+1]=e[2*j+1]%PE_LEAF;lw[q]=w[j];}else{size_t h=(size_t)pe_mix((uint64_t)a*g+b)&(cap-1);while(table[h]&&(ce[2*(table[h]-1)]!=(int64_t)a||ce[2*(table[h]-1)+1]!=(int64_t)b))h=(h+1)&(cap-1);if(table[h])cw[table[h]-1]+=w[j];else{ce[2*nk]=(int64_t)a;ce[2*nk+1]=(int64_t)b;cw[nk]=w[j];table[h]=++nk;}}}
 for(size_t j=0;j<g;j++){size_t a=j*PE_LEAF,m=n-a<PE_LEAF?n-a:PE_LEAF;if(!pe_infer(sz+a,le+2*first[j],lw+first[j],m,first[j+1]-first[j],lo+a))return 0;}
 if(!pe_infer(cs,ce,cw,g,nk,co))return 0;size_t pos=0;for(size_t j=0;j<g;j++){size_t a=(size_t)co[j]*PE_LEAF,m=n-a<PE_LEAF?n-a:PE_LEAF;for(size_t t=0;t<m;t++)order[pos++]=(int64_t)a+lo[a+t];}free(count);free(first);free(le);free(ce);free(cs);free(co);free(lo);free(lw);free(cw);free(table);return 1;
}
static void pe_number(uint64_t x){char b[32];size_t n=0;do{b[n++]=(char)('0'+x%10);x/=10;}while(x);while(n)fputc(b[--n],stderr);}
static Sec *pe_def(Sym *y){if(y->storage==2){Global *g=global(y->name,0);if(!g||!g->sym)return 0;y=g->sym;}if(y->sec<=0)return 0;return objs[y->owner].s+y->sec;}
static void pe_plan(void){FILE *f=fopen(pe_weights_path,"rb");check(f!=0,"open PE model",pe_weights_path);unsigned char *raw=mem(PE_MODEL_COUNT,4);unsigned char extra;check(fread(raw,4,PE_MODEL_COUNT,f)==PE_MODEL_COUNT&&fread(&extra,1,1,f)==0&&!fclose(f),"PE model weight length",pe_weights_path);pe_params=mem(PE_MODEL_COUNT,4);for(size_t i=0;i<PE_MODEL_COUNT;i++){union {uint32_t u;float f;} x={.u=(uint32_t)rd(raw+4*i,4)};check((x.u&0x7f800000u)!=0x7f800000u,"nonfinite PE model",pe_weights_path);pe_params[i]=x.f;}free(raw);
 size_t n=0,k=0;for(size_t i=0;i<no;i++){Obj *o=objs+i;if(!o->selected)continue;for(size_t j=1;j<=o->ns;j++){Sec *s=o->s+j;if(s->keep&&s->group==TEXT&&s->size)s->node=++n;}}
 check(n!=0,"empty neural text",0);pe_count=n;pe_sections=mem(n,sizeof(Sec*));int64_t *sz=mem(n,8),*al=mem(n,8),*edge=mem(nr*2,8),*w=mem(nr,8),*ord=mem(8*n,8),*off=mem(8*n,8),*seed=mem(n,8);float *fw=mem(nr,4);unsigned char *seen=mem(n,1);
 for(size_t i=0;i<no;i++){Obj *o=objs+i;if(!o->selected)continue;for(size_t j=1;j<=o->ns;j++){Sec *s=o->s+j;if(!s->node)continue;size_t a=s->node-1;pe_sections[a]=s;sz[a]=s->size;al[a]=s->al;for(size_t l=0;l<s->nrel;l++){const unsigned char *q=o->p+s->rel+10*l;uint64_t t=rd(q+8,2);if(t<4||t>9)continue;Sec *d=pe_def(o->y+rd(q+4,4));if(d&&d->node&&d!=s){edge[2*k]=(int64_t)a;edge[2*k+1]=(int64_t)d->node-1;w[k]=1;fw[k++]=1.0f;}}}}
 if(n>1&&k)check(pe_infer(sz,edge,fw,n,k,seed),"PE GNN hierarchy",0);else for(size_t i=0;i<n;i++)seed[i]=(int64_t)i;
 int64_t *greedy=0;if(pe_candidates>=3){greedy=mem(2*n,8);size_t *head=mem(n,sizeof(size_t)),*dst=mem(2*k+1,sizeof(size_t)),*next=mem(2*k+1,sizeof(size_t)),*deg=mem(n,sizeof(size_t)),*heap=mem(n,sizeof(size_t)),*votes=mem(n,sizeof(size_t));graph_seed(edge,n,k,1,greedy,head,dst,next,deg,heap,votes,seen);graph_seed(edge,n,k,0,greedy+n,head,dst,next,deg,heap,votes,seen);free(head);free(dst);free(next);free(deg);free(heap);free(votes);}
 int64_t best=0,identity=0,cost[8];size_t winner=0;int64_t *bestord=mem(n,8);for(size_t first=0;first<=pe_candidates;){size_t b=pe_candidates+1-first;if(b>8)b=8;for(size_t j=0;j<b;j++){if(first+j==3||first+j==4){for(size_t i=0;i<n;i++)ord[j*n+i]=greedy[(first+j-3)*n+i];}else if(first+j)pe_propose(ord+j*n,seed,n,first+j);else for(size_t i=0;i<n;i++)ord[i]=(int64_t)i;}check(!nl_layout(sz,al,ord,off,seen,b,n,PAGE)&&!nl_score_scalar(off,edge,w,cost,b,n,k),"PE exact layout score",0);for(size_t j=0;j<b;j++){check(cost[j]>=0,"PE score overflow",0);if(!first&&!j)identity=best=cost[j];if(cost[j]<best){best=cost[j];winner=first+j;for(size_t i=0;i<n;i++)bestord[i]=ord[j*n+i];}}first+=b;}
 if(winner)pe_order=bestord;else free(bestord);fputs("pe_neural nodes=",stderr);pe_number(n);fputs(" edges=",stderr);pe_number(k);fputs(" identity_cost=",stderr);pe_number((uint64_t)identity);fputs(" selected_cost=",stderr);pe_number((uint64_t)best);fputs(" winner=",stderr);pe_number(winner);fputc(10,stderr);free(sz);free(al);free(edge);free(w);free(ord);free(off);free(seed);free(fw);free(seen);free(pe_params);free(greedy);
}
