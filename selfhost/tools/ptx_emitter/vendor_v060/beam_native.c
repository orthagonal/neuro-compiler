#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include "beam_checked.h"
#include "beam_tables.h"
#include "frontend.h"
#include "live_norm.h"
#include "live_search.h"
#ifdef NCC_ACCEL
#include "accel.h"
#endif
#define D 128
#define MAXW 512
/* Grammar file offsets are not naturally aligned. memcpy avoids unaligned
 * typed loads and aliasing UB. The exported format is little endian. */
static int get(const unsigned char *g,int off,int index){int64_t x;memcpy(&x,g+off+(size_t)index*8,8);return (int)x;}
static int initial(const unsigned char *g,int a){return get(g,BO_initial,a);}
static int first(const unsigned char *g,int st,int t){return g[BO_first+st*BT+t];}
static int nullable(const unsigned char *g,int st){return g[BO_nullable+st];}
static int minimum(const unsigned char *g,int st){return get(g,BO_minimum,st);}
static int remap(const unsigned char *g,int a){return get(g,BO_remap,a);}
typedef struct {int action,state,last,opened,own,left,chosen;} Frame;
typedef struct {float score;int pos,dep,prev;Frame frame[D];} Beam;
typedef struct {float score;int parent,action,next,prec;} Candidate;
typedef struct {int parent,action,pos;} Event;
static void insert(Candidate *a,int *n,int width,const Candidate *c){
    int i=*n;if(i==width){if(c->score<=a[i-1].score)return;i--;}
    else (*n)++;
    while(i>0&&c->score>a[i-1].score){memcpy(&a[i],&a[i-1],sizeof(Candidate));i--;}
    memcpy(&a[i],c,sizeof(Candidate));
}
static int term(int l){int t=l-BG;return t<0?0:t>=BT?BT-1:t;}
/* C17 initializer and argument grammar requires assignment-expression,
 * not a bare comma-expression. Parenthesized expressions remain legal.
 * Frozen A22 DFA states and action IDs, checked by the focused audit. */
static int comma_allowed(int st,int a){return !((st==147&&a==36)||((st==56||st==60)&&a==277));}
/* Per-search lazily populated frozen DFA next-action rows, ascending order.
 * No grammar acceptance or ranking change. CPU sparse mask; not GPU top-k. */
#if BG != 478
#error Grammar action ABI changed
#endif
static int sparse_next[BN][479];
static unsigned char sparse_valid[BN];
static int sparse_enabled;
static void sparse_reset(void){
    sparse_enabled=!getenv("NCC_DISABLE_SPARSE_GRAMMAR");
    memset(sparse_valid,0,sizeof sparse_valid);
}
static int next_action(const unsigned char *g,int d,int st,int a){
    if(!sparse_enabled||a>=BG)return a;
    if(!d)return a<=BR?BR:BG;
    if(a<=1)return a;
    if(!sparse_valid[st]){
        int next=BG;sparse_next[st][BG]=BG;
        for(int k=BG-1;k>=2;k--){if(get(g,BO_transition,st*BW+k)>=0)next=k;sparse_next[st][k]=next;}
        sparse_valid[st]=1;
    }
    return sparse_next[st][a];
}
static int permit(const unsigned char *g,const Beam *b,int a,int nxt,int lx,int qlx,int len,int step,const int64_t *counts,const int64_t *spine,int chart_only){
    int d=b->dep,pos=b->pos;int st=d?b->frame[d-1].state:0;
    if(!d){if(a!=BR||step)return 0;}else if(a==0){if(nxt<0||pos>=len||lx<0)return 0;}else if(a==1){if(!g[BO_accept+st]||(d==1&&pos!=len))return 0;}else if(a==BR||nxt<0)return 0;
    /* Mode 3 relaxes only search heuristics; accepted trees still undergo
     * independent precedence and scope replay. */
    if(d&&!comma_allowed(st,a))return 0;
    if(chart_only>=3)return 1;
    if(!chart_only){
    int t=term(lx),qt=term(qlx),cur=lx>=BG&&pos<len,following=qlx>=BG&&pos+1<len;
    int outer=0,onext=0,onull=1,omin=0;
    for(int i=0;i<d-1;i++)omin+=minimum(g,b->frame[i].state);
    for(int i=d-2;i>=0;i--){int s=b->frame[i].state;outer|=first(g,s,t);onext|=first(g,s,qt);if(!nullable(g,s)){onull=0;break;}}
    int ook=(outer&&cur)||(onull&&pos==len),nok=(onext&&following)||(onull&&pos+1==len);
    int ns=nxt<0?0:nxt;
    if(a>=2){int child=initial(g,a);if(!((first(g,child,t)&&cur)||nullable(g,child)))return 0;
        int cont=(first(g,ns,t)&&cur)||(nullable(g,ns)&&ook);
        int can=(first(g,child,t)&&cur)||(nullable(g,child)&&cont);
        int need=minimum(g,child)+minimum(g,ns)+omin;
        if(!d&&a==BR){can=(first(g,BS,t)&&cur)||(nullable(g,BS)&&pos==len);need=minimum(g,BS);}
        if(!can||need>len-pos)return 0;
        int cls=b_op[a];if(cls){int used=0;for(int i=0;i<d;i++)if(b->frame[i].opened==pos&&b_op[b->frame[i].action]==cls)used++;if(counts[pos*9+cls]<=used)return 0;}
    }else if(a==0){if(!((first(g,ns,qt)&&following)||(nullable(g,ns)&&nok))||minimum(g,ns)+omin>len-pos-1)return 0;}
    else if(!ook)return 0;
    int req=(int)spine[pos];if(req>=0){int have=0;for(int i=0;i<d;i++)if(b->frame[i].opened==pos&&b_open[b->frame[i].action])have++;if((a==0&&have!=req)||(a>=2&&b_open[a]&&have>=req))return 0;}
    }
    if(d){const Frame *f=&b->frame[d-1];int cp=f->own,lp=f->left,sp=lx<0?0:b_prec[lx];
        if(a==0&&b_bin[f->action]&&!cp&&sp>0&&lp>0&&(lp<sp||(lp==sp&&sp<=3&&sp>=2)))return 0;
        if(a==1&&d>1){const Frame *p=&b->frame[d-2];int pp=p->own;
            int bad=cp>0&&pp>0&&(cp<pp||(cp==pp&&(((pp==1||pp>=4)&&b_right[f->action])||((pp==2||pp==3)&&b_left[f->action]))));
            if(b_bin[p->action]&&!(pp==3&&b_true[f->action])&&bad)return 0;
        }
    }
    return 1;
}
static void advance(const unsigned char *g,Beam *b,const Candidate *c,int tk,int lx){
    int d=b->dep,a=c->action;b->score=c->score;b->prev=a;
    if(d){Frame *f=&b->frame[d-1];if(a==0){if(b_bin[f->action]&&!f->own)f->own=b_prec[lx<0?0:lx];f->state=c->next;f->last=BG+tk;}
        else if(a>=2){f->state=c->next;f->last=a;}
        else if(d>1&&b_left[f->action])b->frame[d-2].left=f->own;}
    if(a>=2){Frame f={a,initial(g,a),BSTART,b->pos,0,0,c->prec};memcpy(&b->frame[d],&f,sizeof(Frame));b->dep++;}
    else if(a==1)b->dep--;else b->pos++;
}
/* Bounded suffix recognition over the frozen grammar. Each row is a bitset
 * of end positions reachable from a DFA state and a given token position.
 * Monotone fixed point handles nullable and left-recursive grammar edges.
 * This table is a feasibility mask, not a tree generator. Neural scoring,
 * traceback, independent grammar replay and scope validation remain required. */
#define CHART_MAX 512
#define PCHART_MAX 1536
#define CHART_WORDS 25
#define CHART_TYPEDEF_ACTION 181
typedef struct {int n,w;uint64_t *bits;} Chart;
/* Precedence chart uses compact expanded DFA states. Each binary expression
 * frame commits to its root operator class on OPEN; this is latent search
 * state, not an emitted action. The neural scores still rank all legal trees. */
#define PC 14
#define PS 5278
#if PS != BN*PC
#error frozen chart state capacity mismatch
#endif
typedef struct {int n,w,ns;int map[BN][PC],state[PS],prec[PS];uint64_t *bits;} PChart;
typedef struct {int child,next;} PEdge;
static uint64_t *prow(const PChart *c,int p,int s){return c->bits+((size_t)p*c->ns+s)*c->w;}
static int classes(int st){
 /* Frozen grammar state ranges, checked against all binary action initials
  * by pchart_init. No learned score or CST action ID changes. */
 if(st>=24&&st<=27)return 1<<2;
 if(st>=33&&st<=36)return ((1<<14)-1)&~15;
 if(st>=74&&st<=77)return 1<<1;
 if(st>=88&&st<=93)return 1<<3;
 return 1;
}
static int relation(int parent,int child,int a){
 if(!parent||!child||(parent==3&&b_true[a]))return 1;
 if(child<parent)return 0;if(child>parent)return 1;
 return (parent==2||parent==3)?!b_left[a]:!b_right[a];
}
static int lexical_ok(const unsigned char *scope,int pos,int n,int st){
 if(!scope||pos>=n)return 1;
 /* State initials of TypedefName and IdentifierExpression. Scope mask is
  * conservative: only definite impossibilities are pruned. */
 if(st==358)return scope[pos]&1;
 if(st==209)return scope[pos]&2;
 return 1;
}

typedef struct {int child,next;} Edge;
static uint64_t *crow(const Chart *c,int p,int st){return c->bits+((size_t)p*BN+st)*c->w;}
static int bit(const uint64_t *a,int p){return (int)((a[p/64]>>(p%64))&1);}
static void setbit(uint64_t *a,int p){a[p/64]|=UINT64_C(1)<<(p%64);}
static int join(uint64_t *a,const uint64_t *b,int w){int changed=0;for(int i=0;i<w;i++){uint64_t z=a[i]|b[i];changed|=z!=a[i];a[i]=z;}return changed;}
static int intersects(const uint64_t *a,const uint64_t *b,int w){for(int i=0;i<w;i++)if(a[i]&b[i])return 1;return 0;}
static unsigned lowbit(uint64_t b){unsigned k=0;if(!(b&0xffffffffUL)){b>>=32;k+=32;}if(!(b&0xffffUL)){b>>=16;k+=16;}if(!(b&0xffUL)){b>>=8;k+=8;}if(!(b&15UL)){b>>=4;k+=4;}if(!(b&3UL)){b>>=2;k+=2;}return k+(!(b&1UL));}
#ifdef NCC_ACCEL
static int gpu_chart_enabled(void){return getenv("NCC_GPU_CHART")&&ncc_accel_backend()==2;}
static void gpu_chart_check(const uint64_t *actual,const uint64_t *shadow,size_t size){
 if(shadow&&memcmp(actual,shadow,size)){fprintf(stderr,"GPU chart fixed point mismatch\n");exit(70);}
 if(shadow&&getenv("NCC_LIVE_DIAG"))fprintf(stderr,"live chart shadow exact bytes=%lu\n",(unsigned long)size);
}
#endif
static int pchart_init(PChart *c,const unsigned char *g,const int64_t *lex,int n,const unsigned char *scope){
 if(n<1||n>PCHART_MAX)return 0;c->n=n;c->w=(n+64)/64;
 for(int st=0;st<BN;st++)for(int p=0;p<PC;p++){
  c->map[st][p]=-1;if(!(classes(st)&(1<<p)))continue;
  int z=c->ns++;c->map[st][p]=z;c->state[z]=st;c->prec[z]=p;
 }
 for(int a=2;a<BG;a++)if(b_bin[a]!=(classes(initial(g,a))!=1))return 0;
 if(initial(g,181)!=358||initial(g,77)!=209)return 0;
 c->bits=calloc((size_t)(n+1)*c->ns*c->w,sizeof(uint64_t));if(!c->bits)return 0;
 int *ptr=calloc((size_t)c->ns+1,sizeof(int));PEdge *e=malloc((size_t)c->ns*BG*PC*sizeof(PEdge));int ne=0,ok=0;
 if(!ptr||!e)goto done;
 for(int z=0;z<c->ns;z++){
  int st=c->state[z],p=c->prec[z];ptr[z]=ne;
  for(int a=2;a<BG;a++){
   int nx=get(g,BO_transition,st*BW+a);if(nx<0||!comma_allowed(st,a))continue;
   int next=c->map[nx][p],child=initial(g,a);if(next<0)goto done;
   for(int cp=0;cp<PC;cp++){int cs=c->map[child][cp];if(cs<0||!relation(p,cp,a))continue;
    int dup=0;for(int j=ptr[z];j<ne;j++)if(e[j].child==cs&&e[j].next==next){dup=1;break;}if(!dup){e[ne].child=cs;e[ne++].next=next;}
   }
  }
 }ptr[c->ns]=ne;
#ifdef NCC_ACCEL
 uint64_t *shadow=NULL;size_t size=(size_t)(n+1)*c->ns*c->w*8;
 if(gpu_chart_enabled()){
  int *accept=malloc((size_t)c->ns*4),*next=malloc((size_t)(n+1)*c->ns*4);
  if(getenv("NCC_GPU_CHART_SHADOW"))shadow=malloc(size);
  if(!accept||!next||(getenv("NCC_GPU_CHART_SHADOW")&&!shadow)){fprintf(stderr,"GPU chart allocation failed\n");exit(70);}
  for(int z=0;z<c->ns;z++)accept[z]=g[BO_accept+c->state[z]];
  for(int pos=0;pos<=n;pos++)for(int z=0;z<c->ns;z++){
   int st=c->state[z],p=c->prec[z],nz=-1;
   if(pos<n&&lex[pos]>=BG&&lex[pos]<BW&&lexical_ok(scope,pos,n,st)){
    int lx=(int)lex[pos],nx=get(g,BO_transition,st*BW+lx);if(nx>=0&&(!p||!b_prec[lx]||b_prec[lx]==p)){nz=c->map[nx][p];if(nz<0){fprintf(stderr,"GPU chart map mismatch\n");exit(70);}}
   }next[pos*c->ns+z]=nz;
  }
  int rc=ncc_live_chart_build(ptr,e,ne,accept,next,n,c->ns,c->w,shadow?shadow:c->bits);free(accept);free(next);
  if(rc){fprintf(stderr,"GPU chart construction failed\n");exit(70);}
  if(!shadow){ok=bit(prow(c,0,c->map[initial(g,BR)][0]),n);goto done;}
 }
#endif
 for(int pos=n;pos>=0;pos--){
  for(int z=0;z<c->ns;z++){
   int st=c->state[z],p=c->prec[z];uint64_t *v=prow(c,pos,z);
   if(g[BO_accept+st])setbit(v,pos);
   if(pos<n&&lex[pos]>=BG&&lex[pos]<BW&&lexical_ok(scope,pos,n,st)){
    int lx=(int)lex[pos],nx=get(g,BO_transition,st*BW+lx);
    if(nx>=0&&(!p||!b_prec[lx]||b_prec[lx]==p)){int nz=c->map[nx][p];if(nz<0)goto done;join(v,prow(c,pos+1,nz),c->w);}
   }
  }
  int changed=1;while(changed){changed=0;for(int z=0;z<c->ns;z++){
   uint64_t *v=prow(c,pos,z);for(int i=ptr[z];i<ptr[z+1];i++){
    const uint64_t *child=prow(c,pos,e[i].child);
    for(int j=pos/64;j<c->w;j++){uint64_t b=child[j];while(b){unsigned k=lowbit(b);b&=b-1;int q=j*64+(int)k;if(q>=pos&&q<=n)changed|=join(v,prow(c,q,e[i].next),c->w);}}
   }
  }}
 }
#ifdef NCC_ACCEL
 gpu_chart_check(c->bits,shadow,size);if(shadow)ncc_live_chart_discard();free(shadow);
#endif
 ok=bit(prow(c,0,c->map[initial(g,BR)][0]),n);
 done:free(ptr);free(e);return ok;
}
static int pviable(const PChart *c,const unsigned char *g,const Beam *b,int a,int nx,int cp,const uint64_t *tail,const unsigned char *scope){
 int pos=b->pos,d=b->dep;
 if(!d)return a==BR&&bit(prow(c,pos,c->map[initial(g,BR)][0]),c->n);
 tail+=(size_t)(d-1)*CHART_WORDS;
 if(a==1)return bit(tail,pos);
 int pp=b->frame[d-1].chosen,nz=c->map[nx][pp];if(nz<0)return 0;
 if(a==0)return pos<c->n&&lexical_ok(scope,pos,c->n,b->frame[d-1].state)&&intersects(prow(c,pos+1,nz),tail,c->w);
 int cs=c->map[initial(g,a)][cp];if(cs<0||!relation(pp,cp,a)||!lexical_ok(scope,pos,c->n,initial(g,a)))return 0;
 const uint64_t *v=prow(c,pos,cs);for(int q=pos;q<=c->n;q++)if(bit(v,q)&&intersects(prow(c,q,nz),tail,c->w))return 1;
 return 0;
}
static void ptail_push(const PChart *c,const Beam *b,const Candidate *v,uint64_t *tail){
 int d=b->dep;if(v->action<2||!d)return;
 uint64_t *out=tail+(size_t)d*CHART_WORDS;const uint64_t *outer=out-CHART_WORDS;int nz=c->map[v->next][b->frame[d-1].chosen];
 memset(out,0,CHART_WORDS*sizeof(uint64_t));for(int p=b->pos;p<=c->n;p++)if(intersects(prow(c,p,nz),outer,c->w))setbit(out,p);
}
static int chart_init(Chart *c,const unsigned char *g,const int64_t *lex,int n){
 if(n<1||n>CHART_MAX)return 0;c->n=n;c->w=(n+64)/64;c->bits=calloc((size_t)(n+1)*BN*c->w,sizeof(uint64_t));if(!c->bits)return 0;
 Edge e[2048];int ptr[378],ne=0;for(int s=0;s<BN;s++){ptr[s]=ne;for(int a=2;a<BG;a++){int nx=get(g,BO_transition,s*BW+a);if(nx<0||!comma_allowed(s,a))continue;if(ne>=2048){free(c->bits);c->bits=NULL;return 0;}e[ne].child=initial(g,a);e[ne++].next=nx;}}ptr[BN]=ne;
#ifdef NCC_ACCEL
 uint64_t *shadow=NULL;size_t size=(size_t)(n+1)*BN*c->w*8;
 if(gpu_chart_enabled()){
  int *accept=malloc(BN*4),*next=malloc((size_t)(n+1)*BN*4);
  if(getenv("NCC_GPU_CHART_SHADOW"))shadow=malloc(size);
  if(!accept||!next||(getenv("NCC_GPU_CHART_SHADOW")&&!shadow)){fprintf(stderr,"GPU chart allocation failed\n");exit(70);}
  for(int z=0;z<BN;z++)accept[z]=g[BO_accept+z];
  for(int p=0;p<=n;p++)for(int z=0;z<BN;z++)next[p*BN+z]=p<n&&lex[p]>=BG&&lex[p]<BW?get(g,BO_transition,z*BW+(int)lex[p]):-1;
  int rc=ncc_live_chart_build(ptr,e,ne,accept,next,n,BN,c->w,shadow?shadow:c->bits);free(accept);free(next);
  if(rc){fprintf(stderr,"GPU chart construction failed\n");exit(70);}
  if(!shadow)return bit(crow(c,0,initial(g,BR)),n);
 }
#endif
 for(int p=n;p>=0;p--){
  for(int s=0;s<BN;s++){uint64_t *v=crow(c,p,s);if(g[BO_accept+s])setbit(v,p);if(p<n&&lex[p]>=BG&&lex[p]<BW){int nx=get(g,BO_transition,s*BW+(int)lex[p]);if(nx>=0)join(v,crow(c,p+1,nx),c->w);}}
  int changed=1;while(changed){changed=0;for(int s=0;s<BN;s++){
   uint64_t *v=crow(c,p,s);for(int i=ptr[s];i<ptr[s+1];i++){
    const uint64_t *child=crow(c,p,e[i].child);for(int j=p/64;j<c->w;j++){uint64_t b=child[j];if(!b)continue;for(int k=0;k<64;k++){if(!(b&(UINT64_C(1)<<k)))continue;int q=j*64+k;if(q>=p&&q<=n)changed|=join(v,crow(c,q,e[i].next),c->w);}}
   }
  }}
 }
#ifdef NCC_ACCEL
 gpu_chart_check(c->bits,shadow,size);if(shadow)ncc_live_chart_discard();free(shadow);
#endif
 return bit(crow(c,0,initial(g,BR)),n);
}
#ifdef NCC_CHART_TEST
/* Test-only extraction of the entire feasibility tensor. No parse emission. */
int ncc_chart_probe(const unsigned char *g,const int64_t *lex,int n,uint64_t *out,size_t cap){
    Chart c={0,0,NULL};
    if(!g||!lex||!out||n<1||n>CHART_MAX)return -1;
    int recognized=chart_init(&c,g,lex,n);
    size_t count=(size_t)(n+1)*BN*c.w;
    if(!c.bits||count>cap){free(c.bits);return -1;}
    memcpy(out,c.bits,count*sizeof(uint64_t));free(c.bits);return recognized;
}
#endif
static int viable(const Chart *c,const unsigned char *g,const Beam *b,int a,int nx,const uint64_t *tail){
 int p=b->pos,d=b->dep;
 if(!d)return a==BR&&bit(crow(c,p,initial(g,BR)),c->n);
 tail+=(size_t)(d-1)*CHART_WORDS;
 if(a==1)return bit(tail,p);
 if(a==0)return p<c->n&&intersects(crow(c,p+1,nx),tail,c->w);
 const uint64_t *v=crow(c,p,initial(g,a));for(int q=p;q<=c->n;q++)if(bit(v,q)&&intersects(crow(c,q,nx),tail,c->w))return 1;
 return 0;
}
static void tail_push(const Chart *c,const Beam *b,const Candidate *v,uint64_t *tail){
 int d=b->dep;if(v->action<2||!d)return;
 uint64_t *out=tail+(size_t)d*CHART_WORDS;const uint64_t *outer=out-CHART_WORDS;
 memset(out,0,CHART_WORDS*sizeof(uint64_t));for(int p=b->pos;p<=c->n;p++)if(intersects(crow(c,p,v->next),outer,c->w))setbit(out,p);
}

#ifdef NCC_ACCEL
static float *batch_features;
static float *batch_scores;
static int64_t *batch_ctx;
static int *batch_idx;
static int batch_enabled;
/* Per-search direct-mapped exact transition cache. Token features and weights
 * are invariant within one beam_impl invocation. Full keys prevent hash aliasing. */
#define CACHE_N 8192
static int *cache_pos;
static int64_t *cache_ctx;
static float *cache_scores;
static float *live_scores;
static int *miss_pos;
static int cache_enabled;
static unsigned cache_slot(int pos,const int64_t *ctx){
    unsigned h=(unsigned)pos;
    for(int i=0;i<4;i++)h=h*16777619u+(unsigned)ctx[i];
    return h&(CACHE_N-1);
}
static int cache_match(int pos,const int64_t *ctx,int saved,const int64_t *key){
    if(pos!=saved)return 0;
    for(int k=0;k<4;k++)if(ctx[k]!=key[k])return 0;
    return 1;
}
static int cache_setup(void){
    if(!cache_pos)cache_pos=malloc(CACHE_N*sizeof(int));
    if(!cache_ctx)cache_ctx=malloc(CACHE_N*4*sizeof(int64_t));
    if(!cache_scores)cache_scores=malloc(CACHE_N*BK*sizeof(float));
    if(!live_scores)live_scores=malloc(MAXW*BK*sizeof(float));
    if(!miss_pos)miss_pos=malloc(MAXW*sizeof(int));
    if(!cache_pos||!cache_ctx||!cache_scores||!live_scores||!miss_pos)return 1;
    return 0;
}
static int cache_reset(void){
    cache_enabled=0;
    if(!ncc_accel_backend()||getenv("NCC_DISABLE_TRANSITION_CACHE"))return 0;
    if(cache_setup())return 1;
    for(int i=0;i<CACHE_N;i++)cache_pos[i]=-1;
    cache_enabled=1;return 0;
}
static void cache_fill(int nb){
    for(int i=0;i<nb;i++){
        unsigned slot=cache_slot(miss_pos[i],batch_ctx+i*4);
        cache_pos[slot]=miss_pos[i];
        memcpy(cache_ctx+slot*4,batch_ctx+i*4,4*sizeof(int64_t));
        memcpy(cache_scores+slot*BK,batch_scores+i*BK,BK*sizeof(float));
    }
}
static int cache_lookup(int pos,const int64_t *ctx,int j){
    unsigned slot=cache_slot(pos,ctx);
    if(!cache_match(pos,ctx,cache_pos[slot],cache_ctx+slot*4))return 0;
    memcpy(live_scores+j*BK,cache_scores+slot*BK,BK*sizeof(float));return 1;
}
static int cache_pending(int pos,const int64_t *ctx,int nb){
    for(int i=0;i<nb;i++)if(cache_match(pos,ctx,miss_pos[i],batch_ctx+i*4))return i;
    return -1;
}
static void batch_context(const unsigned char *g,Beam *v,int64_t *ctx){
    int d=v->dep;
    int p=BSTART,l=BSTART;
    if(d){p=v->frame[d-1].action;l=v->frame[d-1].last;}
    ctx[0]=remap(g,p);ctx[1]=remap(g,l);ctx[2]=remap(g,v->prev);ctx[3]=d;
}
static int batch_setup(void){
    if(!batch_features)batch_features=malloc((size_t)MAXW*96*sizeof(float));
    if(!batch_scores)batch_scores=malloc((size_t)MAXW*BK*sizeof(float));
    if(!batch_ctx)batch_ctx=malloc((size_t)MAXW*4*sizeof(int64_t));
    if(!batch_idx)batch_idx=malloc((size_t)MAXW*sizeof(int));
    if(!batch_features||!batch_scores||!batch_ctx||!batch_idx)return 1;
    return 0;
}
static void meta_context(const NccLiveMeta *m,int64_t *ctx){for(int i=0;i<4;i++)ctx[i]=m->ctx[i];}
static int batch_prepare(const float *weights,const unsigned char *g,const float *features,Beam *b,const NccLiveMeta *meta,int live,float best){
    batch_enabled=ncc_accel_backend()!=0;
    if(!batch_enabled)return 0;
    if(batch_setup())return 1;
    int nb=0;
    for(int j=0;j<live;j++){
        Beam *v=meta?NULL:b+j;batch_idx[j]=-1;
        int pos=meta?meta[j].pos:v->pos,dep=meta?meta[j].dep:v->dep;float score=meta?meta[j].score:v->score;
        if(score<=best||dep>=D)continue;
        int64_t ctx[4];if(meta)meta_context(meta+j,ctx);else batch_context(g,v,ctx);
        if(cache_enabled){
            if(cache_lookup(pos,ctx,j)){batch_idx[j]=-2;continue;}
            int prev=cache_pending(pos,ctx,nb);
            if(prev>=0){batch_idx[j]=prev;continue;}
            miss_pos[nb]=pos;
        }
        batch_idx[j]=nb;
        memcpy(batch_features+nb*96,features+pos*96,96*sizeof(float));
        memcpy(batch_ctx+nb*4,ctx,4*sizeof(int64_t));nb++;
    }
    if(!nb)return 0;
    int rc=ncc_transition(weights,batch_features,batch_ctx,nb,batch_scores);
    if(!rc&&cache_enabled)cache_fill(nb);
    return rc;
}
static int batch_read(int j,const float *weights,const float *features,const int64_t *ctx,float *z){
    if(!batch_enabled)return ncc_transition(weights,features,ctx,1,z);
    int i=batch_idx[j];if(i==-2){memcpy(z,live_scores+j*BK,BK*sizeof(float));return 0;}if(i<0)return -3;
    memcpy(z,batch_scores+i*BK,BK*sizeof(float));return 0;
}
#else
#define cache_reset() 0
#define batch_prepare(w,g,f,b,m,l,best) 0
#define batch_read(j,w,f,c,z) ncc_transition(w,f,c,1,z)
#endif

/* CPU legacy normalization is retained verbatim; no GPU expf/logf drift. */
static void normalize_scores(float *z){if(getenv("NCC_DETERMINISTIC_NORM")){if(live_norm_row(z,BK)){fprintf(stderr,"invalid deterministic logits\n");exit(70);}return;}float max=z[0];for(int k=1;k<BK;k++)if(z[k]>max)max=z[k];float sum=0;for(int k=0;k<BK;k++)sum+=expf(z[k]-max);float logsum=logf(sum);for(int k=0;k<BK;k++)z[k]=(z[k]-max)-logsum;}
static float candidate_score(const unsigned char *g,const Beam *v,const float *z,int a,int tk,int step,float penalty,int p,int l){
    float log;if(a<BK)log=z[a];else{log=-INFINITY;for(int k=0;k<14;k++){int s=get(g,BO_siblings,a*14+k);if(z[s]>log)log=z[s];}log-=penalty;}
    int sym=a==0?BK+tk:a==1?BK+111:remap(g,a);
    if(!(a==BR&&!v->dep&&!step)&&!g[BO_empirical+(p*BEMP+l)*BEMP+sym])log-=0.5f;
    return log+v->score;
}
#ifdef NCC_ACCEL
_Static_assert(sizeof(Beam)==NCC_LIVE_BEAM_BYTES && sizeof(Candidate)==NCC_LIVE_CAND_BYTES,"live packet ABI");
static int live_prepare(const float *weights,const unsigned char *g,const float *features,Beam *b,const NccLiveMeta *meta,int live,float best,float *z,int *active){
    for(int j=0;j<live;j++){
        Beam *v=meta?NULL:b+j;float *r=z+j*BK;int pos=meta?meta[j].pos:v->pos,dep=meta?meta[j].dep:v->dep;float score=meta?meta[j].score:v->score;active[j]=score>best&&dep<D;
        if(!active[j]){memset(r,0,BK*sizeof(float));continue;}
        int64_t ctx[4];if(meta)meta_context(meta+j,ctx);else batch_context(g,v,ctx);
        if(batch_read(j,weights,features+pos*96,ctx,r))return 1;
        if(getenv("NCC_DETERMINISTIC_NORM")){for(int k=0;k<BK;k++)if(!(r[k]<=3.402823466e38f&&r[k]>=-3.402823466e38f))return 1;}
        else {normalize_scores(r);for(int k=0;k<BK;k++)if(!(r[k]<=3.402823466e38f&&r[k]>=-3.402823466e38f))return 1;}
    }
    return 0;
}
/* Shadow checks all permitted/scored actions, including those the legacy
 * sparse iterator would omit. Local top-k uses identical stable insertion. */
static int live_cpu_chart_mask(const unsigned char *g,const Beam *v,int a,int nx,int lx,int len,int chart,const Chart *c,const PChart *pc,const uint64_t *tail,const unsigned char *scope){
    int d=v->dep,pos=v->pos;
    if(chart!=4){if(a==CHART_TYPEDEF_ACTION&&scope&&(pos>=len||!scope[pos]))return 0;return viable(c,g,v,a,nx,tail);}
    if(a==0&&d){int pp=v->frame[d-1].chosen;if(pp&&b_prec[lx]&&b_prec[lx]!=pp)return 0;}
    int mask=a>=2?classes(initial(g,a)):1,out=0;
    for(int cp=0;cp<PC;cp++)if((mask&(1<<cp))&&pviable(pc,g,v,a,nx,cp,tail,scope))out|=1<<cp;
    return out;
}
static int live_shadow_row(const unsigned char *g,const Beam *v,const float *z,const int64_t *tokens,const int64_t *lex,const int64_t *counts,const int64_t *spine,int len,int step,int chart,float penalty,int parent,int width,const Candidate *got,int gn,Candidate *scratch,int chart_device,const Chart *cchart,const PChart *pc,const uint64_t *tail,const unsigned char *scope){
    int d=v->dep,pos=v->pos,st=d?v->frame[d-1].state:0,tk=(int)tokens[pos],lx=(int)lex[pos],qlx=(int)lex[pos<len?pos+1:len];
    int p=remap(g,d?v->frame[d-1].action:BSTART),l=remap(g,d?v->frame[d-1].last:BSTART),n=0;
    for(int a=0;a<BG;a++){
        int nx=get(g,BO_transition,st*BW+(a==0?(lx<0?0:lx):a));
        int ok=permit(g,v,a,nx,lx,qlx,len,step,counts,spine,chart);
        if(chart&&!chart_device&&!ok){if(got[a].action!=-1)return 1;continue;}if(!ok)continue;
        Candidate c={candidate_score(g,v,z,a,tk,step,penalty,p,l),parent,a,nx,0};
        if(chart_device){int mask=live_cpu_chart_mask(g,v,a,nx,lx,len,chart,cchart,pc,tail,scope);for(int cp=0;cp<PC;cp++)if(mask&(1<<cp)){c.prec=cp;insert(scratch,&n,width,&c);}}
        else if(chart){if(memcmp(&c,got+a,sizeof c))return 1;}else insert(scratch,&n,width,&c);
    }
    if((!chart||chart_device)&&(n!=gn||memcmp(scratch,got,(size_t)n*sizeof(Candidate))))return 1;return 0;
}
#endif
/* Device traceback is used for real acceptance, not just a replay test.
 * The final independently validated AST is unchanged. Shadow compares every
 * returned action and position with the legacy host lineage. */
static int search_trace(const Event *history,int width,int step,int parent,int len,int device,int shadow,int64_t *actions,int64_t *positions){
#ifdef NCC_ACCEL
    if(device&&ncc_live_trace(step,parent,actions,positions))return 1;
#else
    (void)device;(void)shadow;
#endif
    if(!device||shadow){
        int j=parent;
        for(int i=step-1;i>=0;i--){const Event *e=history+i*width+j;
            if(device){if(actions[i]!=e->action||positions[i]!=e->pos)return 1;}
            else {actions[i]=e->action;positions[i]=e->pos;}j=e->parent;
        }
    }
    actions[step]=1;positions[step]=len;return 0;
}
/* One parent-local candidate row; preserve insertion and terminal order. */
static int beam_local(const float *weights,const unsigned char *g,const float *features,const int64_t *tokens,const int64_t *lex,const int64_t *counts,const int64_t *spine,int len,int width,float penalty,int use_chart,const unsigned char *typedef_allowed,Chart *chart,PChart *pc,uint64_t *tails,Beam *v,int d,int pos,int j,int step,int use_live,int chart_device,Candidate *live_rows,int *live_n,int live_stride,Candidate *local){
    int tk=(int)tokens[pos],lx=(int)lex[pos],qlx=(int)lex[pos<len?pos+1:len];
            int p=v&&d?v->frame[d-1].action:BSTART,l=v&&d?v->frame[d-1].last:BSTART,st=v&&d?v->frame[d-1].state:0;
            int64_t ctx[4]={remap(g,p),remap(g,l),remap(g,v?v->prev:BSTART),d};float z[BK];
            if(!use_live){if(batch_read(j,weights,features+pos*96,ctx,z)){return -1;}normalize_scores(z);}
            int ln=0;
            if(use_live&&(!use_chart||chart_device)){ln=live_n[j];if(ln<0||ln>live_stride){return -2;}memcpy(local,live_rows+j*live_stride,(size_t)ln*sizeof(Candidate));}
            else for(int a=0;a<BG;a=next_action(g,d,st,a+1)){
                int nx=get(g,BO_transition,st*BW+(a==0?(lx<0?0:lx):a));
                Candidate *device_c=use_live?live_rows+j*live_stride+a:NULL;
                if(use_live){if(device_c->action<0)continue;if(device_c->action!=a||device_c->next!=nx||device_c->parent!=j){return -2;}}
                else if(!permit(g,v,a,nx,lx,qlx,len,step,counts,spine,use_chart))continue;
                /* Action 181 is frozen grammar TypedefName. A conservative lexical
                 * mask forbids only names with no visible or possible local typedef. */
                if(use_chart&&use_chart!=4&&a==CHART_TYPEDEF_ACTION&&typedef_allowed&&(pos>=len||!typedef_allowed[pos]))continue;
                if(use_chart==4&&a==0&&d){int pp=v->frame[d-1].chosen;if(pp&&b_prec[lx]&&b_prec[lx]!=pp)continue;}
                if(use_chart&&use_chart!=4&&!viable(chart,g,v,a,nx,tails+(size_t)j*D*CHART_WORDS))continue;
                float score=use_live?device_c->score:candidate_score(g,v,z,a,tk,step,penalty,(int)ctx[0],(int)ctx[1]);
                if(use_chart==4){int mask=a>=2?classes(initial(g,a)):1;
                    for(int cp=0;cp<PC;cp++)if((mask&(1<<cp))&&pviable(pc,g,v,a,nx,cp,tails+(size_t)j*D*CHART_WORDS,typedef_allowed)){Candidate c={score,j,a,nx,cp};insert(local,&ln,width,&c);}}
                else {Candidate c={score,j,a,nx,0};insert(local,&ln,width,&c);}
            }
    return ln;
}
#ifdef NCC_ACCEL
static int beam_device_scores(const float *weights,const unsigned char *g,const float *features,const int64_t *tokens,const int64_t *lex,const int64_t *counts,const int64_t *spine,int len,int width,float penalty,int use_chart,const unsigned char *typedef_allowed,Chart *chart,PChart *pc,uint64_t *tails,Beam *b,NccLiveMeta *meta,int live,int step,float best,int resident_neural,int shadow,int chart_device,uint64_t *live_tops,float *live_z,int *active,Candidate *live_rows,int *live_n,float *shadow_z,Candidate *device_global,int *device_n,Candidate *local){
    int live_stride=chart_device&&use_chart==4?width:use_chart&&!chart_device?BG:(width<BG?width:BG);
            if(chart_device&&tails)for(int j=0;j<live;j++)memcpy(live_tops+j*CHART_WORDS,tails+((size_t)j*D+(b[j].dep?b[j].dep-1:0))*CHART_WORDS,CHART_WORDS*sizeof(uint64_t));
            if(((!resident_neural||shadow)&&live_prepare(weights,g,features,b,meta,live,best,live_z,active))||(resident_neural&&ncc_live_neural_step(live,best))||ncc_live_score(resident_neural?NULL:live_z,resident_neural?NULL:active,live,step,use_chart,penalty,live_rows,live_n,shadow_z,live_tops,device_global,device_n)){return 1;}
            if(shadow_z)for(int j=0;j<live;j++)if(active[j]){normalize_scores(live_z+j*BK);if(memcmp(live_z+j*BK,shadow_z+j*BK,BK*sizeof(float))){return 1;}}
            if(shadow)for(int j=0;j<live;j++)if(active[j]&&live_shadow_row(g,b+j,live_z+j*BK,tokens,lex,counts,spine,len,step,use_chart,penalty,j,width,live_rows+j*live_stride,use_chart&&!chart_device?0:live_n[j],local,chart_device,chart,pc,tails?tails+(size_t)j*D*CHART_WORDS:NULL,typedef_allowed)){return 1;}
    return 0;
}
#endif
static void beam_advance_rows(const unsigned char *g,const int64_t *tokens,const int64_t *lex,Beam *b,Beam *next,Candidate *global,int gn,uint64_t *tails,uint64_t *tails_next,PChart *pc,Chart *chart,Event *history,int step,int width){
        for(int j=0;j<gn;j++){Candidate *c=&global[j];memcpy(&next[j],&b[c->parent],sizeof(Beam));if(tails){uint64_t *dst=tails_next+(size_t)j*D*CHART_WORDS;memcpy(dst,tails+(size_t)c->parent*D*CHART_WORDS,(size_t)(next[j].dep?next[j].dep:1)*CHART_WORDS*sizeof(uint64_t));if(pc)ptail_push(pc,&next[j],c,dst);else tail_push(chart,&next[j],c,dst);}if(history){history[step*width+j].parent=c->parent;history[step*width+j].action=c->action;history[step*width+j].pos=next[j].pos;}advance(g,&next[j],c,(int)tokens[next[j].pos],(int)lex[next[j].pos]);}
}
#ifdef NCC_ACCEL
static int beam_check_meta(const unsigned char *g,Beam *b,NccLiveMeta *meta,int live,int step,int len,int shadow){
            if(step&&ncc_live_metadata(meta,live)){return 1;}
            for(int j=0;j<live;j++){
                if(meta[j].pos<0||meta[j].pos>len||meta[j].dep<0||meta[j].dep>D){return 1;}
                if(shadow){int64_t ctx[4];batch_context(g,b+j,ctx);if(meta[j].pos!=b[j].pos||meta[j].dep!=b[j].dep||meta[j].score!=b[j].score){return 1;}for(int k=0;k<4;k++)if(meta[j].ctx[k]!=ctx[k]){return 1;}}
            }
    return 0;
}
#endif
static int beam_accept_row(Candidate *local,int ln,int d,int pos,int len,int j,int step,Event *history,int width,int trace_device,int shadow,int64_t *actions,int64_t *positions,int64_t *rows,int cap,NccBeamAccept accept,void *opaque,Candidate *global,int *gn,float *best,int *beststep,int *bestparent,int *trace_calls){
            for(int k=0;k<ln;k++){Candidate *c=&local[k];if(c->action==1&&d==1&&pos==len){if(c->score>*best){
                if(accept){if(search_trace(history,width,step,j,len,trace_device,shadow,actions,positions)){return 1;}if(trace_device)(*trace_calls)++;int z=ncc_trace(actions,positions,step+1,len,rows,cap);if(z<1||!accept(rows,z,opaque))continue;}
                *best=c->score;*beststep=step;*bestparent=j;}}else insert(global,gn,width,c);}    return 0;
}
static int beam_impl(const float *weights,const unsigned char *g,const float *features,const int64_t *tokens,const int64_t *lex,const int64_t *counts,const int64_t *spine,int len,int width,float penalty,int64_t *rows,int cap,NccBeamAccept accept,void *opaque,int use_chart,const unsigned char *typedef_allowed){
    if(!weights||!g||!features||!tokens||!lex||!counts||!spine||!rows||len<1||len>4095||width<1||width>MAXW||cap<1)return -1;
    for(int i=0;i<=len;i++)if(tokens[i]<0||tokens[i]>=110||lex[i]<-1||lex[i]>=BW)return -1;
    int budget=12*(len+1)+64,rc=-2;
    int use_live=0,shadow=0,live_stride=0,live_steps=0,max_live=0,chart_device=0,trace_device=0,global_steps=0,global_fallbacks=0,trace_calls=0,compact=0,compact_steps=0,resident_tails=0,tail_steps=0,resident_neural=0;
    NccLiveMeta *meta=NULL;
    uint64_t *live_tops=NULL;
    float *live_z=NULL,*shadow_z=NULL;int *active=NULL,*live_n=NULL;Candidate *live_rows=NULL,*device_global=NULL;Beam *shadow_beams=NULL;
#ifdef NCC_ACCEL
    use_live=ncc_accel_backend()==2&&getenv("NCC_LIVE_SEARCH")!=NULL;
    shadow=use_live&&getenv("NCC_LIVE_SHADOW")!=NULL;
    chart_device=use_live&&use_chart&&getenv("NCC_LIVE_CHART")!=NULL;
    trace_device=use_live&&getenv("NCC_LIVE_TRACE")!=NULL;
    resident_tails=chart_device&&getenv("NCC_LIVE_TAILS")!=NULL;
    compact=trace_device&&(!use_chart||resident_tails)&&getenv("NCC_LIVE_GLOBAL")&&getenv("NCC_LIVE_COMPACT");
    resident_neural=use_live&&getenv("NCC_LIVE_NEURAL")!=NULL;
    if(resident_neural&&(!compact||!getenv("NCC_LIVE_PACKET")||!getenv("NCC_LUT_GELU_TABLE")||!getenv("NCC_DETERMINISTIC_NORM"))){fprintf(stderr,"resident neural requires compact packet and deterministic math\n");exit(70);}
#endif

    Chart chart={0,0,NULL};PChart *pc=NULL;uint64_t *tails=NULL,*tails_next=NULL;
    Beam *b=calloc((size_t)(compact&&!shadow?1:width),sizeof(Beam)),*next=compact&&!shadow?NULL:calloc((size_t)width,sizeof(Beam));Event *history=(!trace_device||shadow)?malloc((size_t)budget*width*sizeof(Event)):NULL;
    Candidate *local=malloc((size_t)width*sizeof(Candidate)),*global=malloc((size_t)width*sizeof(Candidate));
    int64_t *actions=malloc((size_t)budget*8),*positions=malloc((size_t)budget*8);
    if(!b||((!compact||shadow)&&!next)||((!trace_device||shadow)&&!history)||!local||!global||!actions||!positions)goto done;
    if(use_chart){
        if(use_chart==4){pc=calloc(1,sizeof(PChart));if(!pc||!pchart_init(pc,g,lex,len,typedef_allowed)){rc=-6;goto done;}}
        else if(!chart_init(&chart,g,lex,len)){if(getenv("NCC_SEARCH_DIAG"))fprintf(stderr,"chart no completion (%d tokens)\n",len);rc=-6;goto done;}
        if(!resident_tails||shadow){tails=calloc((size_t)width*D*CHART_WORDS,sizeof(uint64_t));tails_next=calloc((size_t)width*D*CHART_WORDS,sizeof(uint64_t));if(!tails||!tails_next)goto done;setbit(tails,len);}
    }
    b[0].prev=BSTART;
#ifdef NCC_ACCEL
    if(use_live){
        if(compact){meta=calloc((size_t)width,sizeof(NccLiveMeta));if(!meta){rc=-3;goto live_error;}meta[0].ctx[0]=remap(g,BSTART);meta[0].ctx[1]=remap(g,BSTART);meta[0].ctx[2]=remap(g,BSTART);}
        live_stride=chart_device&&use_chart==4?width:use_chart&&!chart_device?BG:(width<BG?width:BG);
        if(chart_device&&tails)live_tops=malloc((size_t)width*CHART_WORDS*sizeof(uint64_t));
        live_z=malloc((size_t)width*BK*sizeof(float));active=malloc((size_t)width*sizeof(int));live_n=malloc((size_t)width*sizeof(int));live_rows=malloc((size_t)width*live_stride*sizeof(Candidate));
        device_global=malloc((size_t)width*sizeof(Candidate));
        if(shadow){shadow_beams=malloc((size_t)width*sizeof(Beam));if(getenv("NCC_DETERMINISTIC_NORM"))shadow_z=malloc((size_t)width*BK*sizeof(float));}
        if(!live_z||!active||!live_n||!live_rows||!device_global||(chart_device&&tails&&!live_tops)||(shadow&&(!shadow_beams||(getenv("NCC_DETERMINISTIC_NORM")&&!shadow_z)))){rc=-3;goto live_error;}
        if(ncc_live_begin(g,tokens,lex,counts,spine,len,width,b,compact)){rc=-3;goto live_error;}
        if(resident_neural&&ncc_front_live_neural_begin(weights,features,len)){rc=-3;goto live_error;}
        if(chart_device&&ncc_live_chart_begin(pc?pc->bits:chart.bits,use_chart,pc?pc->ns:BN,pc?pc->w:chart.w,pc?&pc->map[0][0]:NULL,typedef_allowed,resident_tails)){rc=-3;goto live_error;}
        if(getenv("NCC_LIVE_DIAG"))fprintf(stderr,"live search chart=%d width=%d tokens=%d shadow=%d chart_device=%d\n",use_chart,width,len,shadow,chart_device);
    }
#endif
    int live=1,beststep=-1,bestparent=-1,furthest=0;float best=-INFINITY;
    int step=0,gn=0,device_n=-1;
    /* Flat step state machine keeps each fragment independently bounded. */
step_loop:;
    if(step>=budget||!live)goto step_done;
    gn=0;device_n=-1;
#ifdef NCC_ACCEL
        if(resident_neural&&compact&&!shadow&&getenv("NCC_LIVE_CHUNK")){
            int advanced=0,nlive=live,stop=0,far=0,peak=live;
            if(ncc_live_chunk_run(step,budget-step,live,best,penalty,&advanced,&nlive,&stop,&far,&peak)){rc=-3;goto live_error;}
            if(advanced){live_steps+=advanced;global_steps+=advanced;compact_steps+=advanced;if(resident_tails)tail_steps+=advanced;step+=advanced;live=nlive;}
            if(far>furthest)furthest=far;if(peak>max_live)max_live=peak;
            if(step>=budget)goto step_done;
            if(advanced&&!stop)goto step_loop;
            /* Terminal/empty step was not committed. Re-run it using the old
             * CPU completion callback and original within-step best updates. */
        }
        if(compact){if(beam_check_meta(g,b,meta,live,step,len,shadow)){rc=-3;goto live_error;}compact_steps++;}
#endif
        for(int j=0;j<live;j++){int pos=meta?meta[j].pos:b[j].pos;if(pos>furthest)furthest=pos;}
#ifdef NCC_ACCEL
        if((!resident_neural||shadow)&&batch_prepare(weights,g,features,b,meta,live,best)){rc=-3;if(use_live)goto live_error;goto done;}
        if(use_live){
            live_steps++;if(live>max_live)max_live=live;
            if(resident_tails)tail_steps++;
            if(beam_device_scores(weights,g,features,tokens,lex,counts,spine,len,width,penalty,use_chart,typedef_allowed,&chart,pc,tails,b,meta,live,step,best,resident_neural,shadow,chart_device,live_tops,live_z,active,live_rows,live_n,shadow_z,device_global,&device_n,local)){rc=-3;goto live_error;}
        }
#endif
        if(device_n>=0){global_steps++;if(!shadow){gn=device_n;if(!compact)memcpy(global,device_global,(size_t)gn*sizeof(Candidate));}}
        else if(use_live&&getenv("NCC_LIVE_GLOBAL"))global_fallbacks++;
        if(device_n<0||shadow)for(int j=0;j<live;j++){
            Beam *v=meta&&!shadow?NULL:&b[j];float prior=meta?meta[j].score:v->score;int d=meta?meta[j].dep:v->dep,pos=meta?meta[j].pos:v->pos;
            if(prior<=best||d>=D)continue;int ln=beam_local(weights,g,features,tokens,lex,counts,spine,len,width,penalty,use_chart,typedef_allowed,&chart,pc,tails,v,d,pos,j,step,use_live,chart_device,live_rows,live_n,live_stride,local);
            if(ln==-2){rc=-3;goto live_error;}if(ln<0){rc=-3;goto done;}
            if(beam_accept_row(local,ln,d,pos,len,j,step,history,width,trace_device,shadow,actions,positions,rows,cap,accept,opaque,global,&gn,&best,&beststep,&bestparent,&trace_calls)){rc=-3;goto live_error;}
        }
        if(device_n>=0&&shadow&&(gn!=device_n||memcmp(global,device_global,(size_t)gn*sizeof(Candidate)))){rc=-3;goto live_error;}
        if(!compact||shadow)beam_advance_rows(g,tokens,lex,b,next,global,gn,tails,tails_next,pc,&chart,history,step,width);
#ifdef NCC_ACCEL
        if(use_live&&gn){
            if(ncc_live_advance(global,gn,step,shadow_beams,device_n>=0)){rc=-3;goto live_error;}
            if(shadow&&memcmp(shadow_beams,next,(size_t)gn*sizeof(Beam))){rc=-3;goto live_error;}
        }
#endif
        if(!compact||shadow){Beam *tmp=b;b=next;next=tmp;}live=gn;if(tails){uint64_t *tmp2=tails;tails=tails_next;tails_next=tmp2;}
    step++;goto step_loop;
step_done:;
    rc=-4;if(beststep<0){if(getenv("NCC_SEARCH_DIAG"))fprintf(stderr,"beam width=%d chart=%d farthest=%d/%d\n",width,use_chart,furthest,len);goto done;}
    if(search_trace(history,width,beststep,bestparent,len,trace_device,shadow,actions,positions)){rc=-3;goto live_error;}if(trace_device)trace_calls++;
    rc=ncc_trace(actions,positions,beststep+1,len,rows,cap);if(rc>0&&(rows[0]!=BR||rows[1]!=0||rows[2]!=len))rc=-5;
    goto done;
live_error:
    fprintf(stderr,"NCC live GPU search failed or shadow mismatch\n");
    /* Fatal: do not silently retry a different beam mode after GPU error. */
    exit(70);
done:
#ifdef NCC_ACCEL
ncc_live_chart_discard();
if(use_live&&getenv("NCC_LIVE_PACKET")&&getenv("NCC_LIVE_DIAG"))fprintf(stderr,"live packet steps=%d\n",ncc_live_packet_steps());
if(use_live&&ncc_live_end()){fprintf(stderr,"NCC live GPU final synchronization failed\n");exit(70);}
if(resident_neural&&getenv("NCC_LIVE_DIAG")&&ncc_live_neural_report()){fprintf(stderr,"NCC live neural report failed\n");exit(70);}
if(use_live&&getenv("NCC_LIVE_DIAG"))ncc_live_report_io();
#endif
if(use_live&&getenv("NCC_LIVE_DIAG"))fprintf(stderr,"live done chart=%d width=%d steps=%d max_live=%d rc=%d\n",use_chart,width,live_steps,max_live,rc);
if(use_live&&getenv("NCC_LIVE_DIAG"))fprintf(stderr,"live resident global=%d fallback=%d traces=%d compact=%d tails=%d\n",global_steps,global_fallbacks,trace_calls,compact_steps,tail_steps);
free(meta);free(device_global);free(live_tops);free(live_z);free(shadow_z);free(active);free(live_n);free(live_rows);free(shadow_beams);
if(pc){free(pc->bits);free(pc);}free(chart.bits);free(tails);free(tails_next);free(b);free(next);free(history);free(local);free(global);free(actions);free(positions);return rc;
}

int ncc_beam_checked(const float *w,const unsigned char *g,const float *f,const int64_t *tokens,const int64_t *lex,const int64_t *counts,const int64_t *spine,int len,int width,float penalty,int64_t *rows,int cap,NccBeamAccept accept,void *opaque){sparse_reset();if(cache_reset())return -3;return beam_impl(w,g,f,tokens,lex,counts,spine,len,width,penalty,rows,cap,accept,opaque,0,NULL);}
int ncc_beam_chart_checked(const float *w,const unsigned char *g,const float *f,const int64_t *tokens,const int64_t *lex,const int64_t *counts,const int64_t *spine,int len,int width,float penalty,int64_t *rows,int cap,NccBeamAccept accept,void *opaque,const unsigned char *typedef_allowed,int relax){sparse_reset();if(cache_reset())return -3;return beam_impl(w,g,f,tokens,lex,counts,spine,len,width,penalty,rows,cap,accept,opaque,relax==2?4:relax?3:2,typedef_allowed);}

int ncc_beam(const float *w,const unsigned char *g,const float *f,const int64_t *tokens,const int64_t *lex,const int64_t *counts,const int64_t *spine,int len,int width,float penalty,int64_t *rows,int cap){return ncc_beam_checked(w,g,f,tokens,lex,counts,spine,len,width,penalty,rows,cap,NULL,NULL);}
