/* Standalone hosted native source-to-AST driver. Input is preprocessed ASCII,
 * matching the Stage-0 A22 interface. No Python or PyTorch at runtime. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#ifdef NCC_FUNCTION_WORKERS
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#ifdef __linux__
#include <sys/prctl.h>
#include <signal.h>
#endif
#endif
#include "frontend.h"
#include "beam_checked.h"
#include "lexer_native.h"
#include "prepare_native.h"
#include "scope_native.h"
#include "lower_native.h"
#include "pack_native.h"
#include "schema_native.h"
#include "assets/weights.h"
#include "front_limits.h"
#ifdef NCC_ACCEL
#include "live_search.h"
#include "live_chunk.h"
#include "accel.h"
#endif
#define MAXTOK NCC_CONTEXT_TOKENS
#define GRAMMAR_BYTES 28306997
#define MAXSRC 1048576
static int read_exact(const char *path,void *dst,size_t n){FILE *f=fopen(path,"rb");if(!f)return 0;int ok=fread(dst,1,n,f)==n&&fgetc(f)==EOF&&!ferror(f);fclose(f);return ok;}
static int64_t *ints(size_t n){return calloc(n,sizeof(int64_t));}
static unsigned char *bytes(size_t n){return calloc(n,1);}
static int write_array(FILE *f,const void *x,size_t size,size_t n){return fwrite(x,size,n,f)==n;}
typedef struct {const unsigned char *g,*td,*imports;const int64_t *lex,*spell,*prec;int n;int64_t *x;unsigned char *bad;int rejected;} Completion;
static int completion(const int64_t *r,int z,void *opaque){Completion *v=opaque;if(ncc_cst_check(v->g,v->lex,v->n,r,z)||ncc_convert_trace(r,z,v->x)){v->rejected++;return 0;}memset(v->bad,0,(size_t)z*3);if(ncc_scope(v->x,z,v->n,v->spell,v->prec,v->td,v->imports,v->bad)!=1){if(getenv("NCC_SEARCH_DIAG")&&v->rejected<3){for(int i=0;i<z;i++)if(v->bad[3*i]||v->bad[3*i+1]||v->bad[3*i+2])fprintf(stderr,"completion invalid node=%d kind=%lld span=%lld..%lld bad=%d%d%d\n",i,(long long)v->x[6*i],(long long)v->x[6*i+1],(long long)v->x[6*i+2],v->bad[3*i],v->bad[3*i+1],v->bad[3*i+2]);}v->rejected++;return 0;}return 1;}
static int search(const float *w,const unsigned char *g,const int64_t *ids,const int64_t *lex,const int64_t *features,const int64_t *spell,const unsigned char *flags,const unsigned char *types,const unsigned char *imports,int n,int unsafe,int64_t *x,int cap,unsigned char *context,int context_n,int64_t *action_out,int retry){
 int rc=-1,t=n+1;int64_t *m=ints((size_t)t*21),*trace=ints((size_t)cap*5);float *enc=malloc((size_t)t*96*sizeof(float));unsigned char *bt=bytes(t),*td=bytes(t),*bad=bytes((size_t)cap*3),*sm=bytes(t);if(!m||!trace||!enc||!bt||!td||!bad||!sm)goto done;
 int64_t *mi=m,*ml=mi+t,*mf=ml+t,*raw=mf+8*t,*counts=raw+t,*spine=counts+9*t,len=n,*prec=ints(t);if(!prec)goto done;
 memcpy(mi,ids,(size_t)n*8);memcpy(ml,lex,(size_t)n*8);ml[n]=-1;memcpy(mf,features,(size_t)n*8*8);memcpy(bt,types,(size_t)n);
 for(int i=0;i<n;i++){raw[i]=mf[8*i];prec[i]=mf[8*i+7];td[i]=flags[13*i+7];}
 if(ncc_bounds(mf,bt,n,unsafe,1,counts,spine)!=1||ncc_encode(w,mi,raw,&len,1,t,enc)){free(prec);goto done;}
 static const int widths[]={4,8,32,64,128,64,128,256,128,256,512};static const float penalties[]={2,2,2,2,0,0,2,0,0,2,0};
 int beam_fail=0,grammar_fail=0,scope_fail=0;Completion c={g,td,imports,ml,spell,prec,n,x,bad,0};
 /* Exact suffix feasibility is a bounded retry, not the default parser.
  * Disable for controlled comparisons against SelfBuild2. */
 const char *chart_env=getenv("NCC_SB3_CHART");int chart=(retry||context)&&n<=1536&&!(chart_env&&chart_env[0]=='0');
 int local_typedef=0;for(int k=0;k<n;k++)local_typedef|=td[k]!=0;
 const unsigned char *allowed=local_typedef?NULL:imports;
 /* Prefix lexical proof only: a spelling cannot have a local typedef
  * before an occurrence following a typedef keyword. Imported names can
  * be shadowed only after a preceding occurrence. Full scope replay remains. */
 for(int i=0;i<n;i++){
  int prior=0,possible_td=0,earlier_td=0;
  for(int j=0;j<i;j++){earlier_td|=td[j]!=0;if(spell[j]==spell[i]){prior=1;possible_td|=earlier_td;}}
  sm[i]=(imports[i]||possible_td?1:0)|(!imports[i]||prior?2:0);
 }
 /* Explicit research control: force one chart/width on the first attempt.
  * Normal compilation is unchanged. Failure is returned, never hidden by retry. */
 const char *forced=getenv("NCC_LIVE_TEST_CHART"),*wide=getenv("NCC_LIVE_TEST_WIDTH");
 int force=forced?forced[0]-'0':-1;
 if(force==2||force==3||force==4){if(n>1536||(force!=4&&n>512)){free(prec);goto done;}chart=1;}
 int testwidth=wide&&!strcmp(wide,"512")?512:wide&&!strcmp(wide,"128")?128:wide&&!strcmp(wide,"32")?32:wide&&!strcmp(wide,"16")?16:wide&&!strcmp(wide,"8")?8:wide&&!strcmp(wide,"4")?4:0;
 int jstart=force==4?3:force==2?6:force==3?9:0;
 for(int j=jstart;j<(retry?11:8)+(chart?7:0);j++){
  int use_chart=chart&&j>=3&&j<10;int k=j-(chart&&j>=10?7:0);if(use_chart&&j>5&&n>512)continue;
  if(!use_chart&&k==8)for(int l=0;l<t;l++)spine[l]=-1;
  int z;
  if(use_chart){int width=(j==3||j==6)?8:(j==4||j==7)?32:128;if(testwidth)width=testwidth;int prec_mode=j<=5;z=ncc_beam_chart_checked(w,g,enc,mi,ml,counts,spine,n,width,0,trace,cap,completion,&c,prec_mode?sm:allowed,prec_mode?2:j==9);}
  else {int width=testwidth?testwidth:widths[k];z=k>=8?ncc_beam_checked(w,g,enc,mi,ml,counts,spine,n,width,penalties[k],trace,cap,completion,&c):ncc_beam(w,g,enc,mi,ml,counts,spine,n,width,penalties[k],trace,cap);}
  if(z<1){beam_fail++;if(forced||wide)break;continue;}
  if(ncc_cst_check(g,ml,n,trace,z)||ncc_convert_trace(trace,z,x)){grammar_fail++;if(forced||wide)break;continue;}
  if(ncc_scope_context(x,z,n,spell,prec,td,imports,bad,context,context_n)==1){if(action_out)memcpy(action_out,trace,(size_t)z*5*8);rc=z;break;}
  scope_fail++;if(forced||wide)break;
 }
 if(rc<0&&getenv("NCC_PARTITION_TRACE"))fprintf(stderr,"search %d tokens: beam=%d grammar=%d scope=%d invalid completions=%d\n",n,beam_fail,grammar_fail,scope_fail,c.rejected);
 free(prec);
 done:free(m);free(trace);free(enc);free(bt);free(td);free(bad);free(sm);return rc;
}
/* Discover the same conservative raw-brace partitions as A19. If any
 * partition fails, discard them all and retry the whole translation unit. */
static int discover(const int64_t *feat,const unsigned char *part,int n,int *ends){
 int depth=0,start=0,k=0,bad=0;for(int i=0;i<n;i++){
  int raw=(int)feat[8*i];if(part[2*i+1])bad=1;
  if(raw>0)depth++;else if(raw<0)depth--;
  if(depth<0)return 0;
  if(raw==1&&depth==1&&(i==0||feat[8*(i-1)]!=-2||!part[2*start]))bad=1;
  if(raw==-1&&depth==0){ends[k++]=i+1;start=i+1;}
 }return !bad&&!depth&&k>=2&&start==n?k:0;
}
/* A conservative lexical partitioner. Only cut at complete file-scope
 * declarations or function bodies. Braces in records and initializers do
 * not terminate declarations. Old-style definitions with declaration lists
 * may require the legacy whole-file path; no heuristic AST is emitted. */
static int declaration_ends(const int64_t *f,int n,int *ends,int *stack){
 int depth=0,k=0,start=0,body=0,assigned=0;
 for(int i=0;i<n;i++){
  int c=(int)f[8*i+1];
  if(!depth&&f[8*i+2]==2)assigned=1;
  if(c>0){
   if(!depth&&c==1)body=!assigned&&i>start&&f[8*(i-1)+1]==-2;
   stack[depth++]=c;
  }else if(c<0){
   if(!depth||stack[--depth]!=-c)return -1;
   if(!depth&&c==-1&&body){ends[k++]=i+1;start=i+1;assigned=body=0;}
  }else if(!depth&&f[8*i+3]){ends[k++]=i+1;start=i+1;assigned=body=0;}
 }
 return !depth&&start==n?k:-1;
}
static int merge_part(int64_t *x,int nx,int cap,const int64_t *tmp,int z,int start,int len,int ordinal,int expected_children){
 if(z<2||tmp[0]!=K_TranslationUnit||tmp[1]!=0||tmp[2]!=len||tmp[3]!=-1||nx+z-(nx!=0)>cap)return -1;
 int children=0;for(int i=1;i<z;i++)if(tmp[6*i+3]==0)children++;
 if(children!=expected_children)return -1;
 int base=nx-(nx!=0);
 for(int i=nx!=0;i<z;i++){
  int64_t *d=x+6*nx++;const int64_t *v=tmp+6*i;memcpy(d,v,6*8);
  d[1]+=start;d[2]+=start;
  if(v[3]==0){d[3]=0;d[4]=ordinal+v[4];}else if(v[3]>0)d[3]+=base;
 }
 return nx;
}
#ifdef NCC_ACCEL
/* Batch only the callback-free first attempt of the conservative independent
 * function-only discover() route. All AST/scope validation stays unchanged.
 * A failed first attempt discards the group and invokes the original search. */
static int batch_encode_inputs(const float *w,NccFirstInput *input,int n,int64_t **mem,float **encoded){
  int good=1;
   int used[NCC_FIRST_BATCH_MAX]={0};
   for(int b=0;b<n&&good;b++)if(!used[b]){
    int group[NCC_FIRST_BATCH_MAX],ng=0,t=input[b].len+1;
    for(int j=b;j<n;j++)if(!used[j]&&input[j].len+1==t){group[ng++]=j;used[j]=1;}
    int64_t *mi=ints((size_t)ng*t),*raw=ints((size_t)ng*t),lengths[NCC_FIRST_BATCH_MAX];float *out=malloc((size_t)ng*t*96*4);
    if(!mi||!raw||!out){free(mi);free(raw);free(out);good=0;break;}
    for(int j=0;j<ng;j++){int k=group[j];memcpy(mi+(size_t)j*t,mem[k],(size_t)t*8);memcpy(raw+(size_t)j*t,mem[k]+10*t,(size_t)t*8);lengths[j]=t-1;}
    if(ncc_encode(w,mi,raw,lengths,ng,t,out))good=0;
    if(good)for(int j=0;j<ng;j++)memcpy(encoded[group[j]],out+(size_t)j*t*96,(size_t)t*96*4);
    if(good&&getenv("NCC_LIVE_DIAG"))fprintf(stderr,"live encode batch jobs=%d tokens=%d\n",ng,t-1);
    free(mi);free(raw);free(out);
   }
  return good;
}
static int batch_prepare_inputs(const float *w,const int64_t *ids,const int64_t *lex,const int64_t *feat,const unsigned char *types,int unsafe,const int *ends,int base,int n,NccFirstInput *input,int64_t **mem,int64_t **lineage,float **encoded){
  int good=1;
  for(int b=0;b<n;b++){
   int j=base+b,start=j?ends[j-1]:0,len=ends[j]-start,t=len+1,budget=12*t+64;int64_t length=len;
   mem[b]=ints((size_t)t*21);lineage[b]=ints((size_t)budget*2);encoded[b]=malloc((size_t)t*96*sizeof(float));unsigned char *bt=bytes(t);
   if(!mem[b]||!lineage[b]||!encoded[b]||!bt){free(bt);good=0;break;}
   int64_t *mi=mem[b],*ml=mi+t,*mf=ml+t,*raw=mf+8*t,*counts=raw+t,*spine=counts+9*t;
   memcpy(mi,ids+start,(size_t)len*8);memcpy(ml,lex+start,(size_t)len*8);ml[len]=-1;memcpy(mf,feat+8*start,(size_t)len*8*8);memcpy(bt,types+start,(size_t)len);
   for(int i=0;i<len;i++)raw[i]=mf[8*i];
   if(ncc_bounds(mf,bt,len,unsafe,1,counts,spine)!=1||(!getenv("NCC_BATCH_ENCODE")&&ncc_encode(w,mi,raw,&length,1,t,encoded[b])))good=0;free(bt);if(!good)break;
   NccFirstInput q={mi,ml,counts,spine,encoded[b],len,0,lineage[b],lineage[b]+budget};memcpy(input+b,&q,sizeof q);
  }
  return good;
}
static int batch_validate_inputs(const unsigned char *g,const int64_t *feat,const int64_t *spell,const unsigned char *flags,const unsigned char *imports,int64_t *x,int cap,int64_t *tmp,int tmpcap,const int *ends,int base,int n,NccFirstInput *input,int64_t *trace,unsigned char *bad,int nx){
  int good=1;
  for(int b=0;b<n;b++){
   int j=base+b,start=j?ends[j-1]:0,len=input[b].len;
   if(input[b].steps<1){good=0;break;}
   int z=ncc_trace(input[b].actions,input[b].positions,input[b].steps,len,trace,tmpcap);
   if(z<1||trace[0]!=177||trace[1]!=0||trace[2]!=len||ncc_cst_check(g,input[b].lex,len,trace,z)||ncc_convert_trace(trace,z,tmp)){good=0;break;}
   int64_t *prec=ints(len+1);unsigned char *td=bytes(len+1);if(!prec||!td){free(prec);free(td);good=0;break;}
   for(int i=0;i<len;i++){prec[i]=feat[8*(start+i)+7];td[i]=flags[13*(start+i)+7];}
   memset(bad,0,(size_t)z*3);int valid=ncc_scope_context(tmp,z,len,spell+start,prec,td,imports+start,bad,NULL,0);free(prec);free(td);
   int children=0,functions=0;for(int i=1;i<z;i++)if(tmp[6*i+3]==0){children++;functions+=tmp[6*i]==K_FunctionDefinition;}
   if(valid!=1||children!=1||functions!=1){good=0;break;}
   nx=merge_part(x,nx,cap,tmp,z,start,len,j,1);if(nx<0){good=0;break;}
  }
  return good?nx:-1;
}
static int batch_search(const float *w,const unsigned char *g,const int64_t *ids,const int64_t *lex,const int64_t *feat,const int64_t *spell,const unsigned char *flags,const unsigned char *types,const unsigned char *imports,int unsafe,int64_t *x,int cap,int64_t *tmp,int tmpcap,const int *ends,int k){
 int nx=0,limit=32,chunk=32;
 const char *sz=getenv("NCC_LIVE_BATCH_SIZE"),*ch=getenv("NCC_LIVE_CHUNK");
 if(sz){limit=0;for(const char *q=sz;*q;q++){if(*q<'0'||*q>'9'||limit>NCC_FIRST_BATCH_MAX)return -1;limit=limit*10+*q-'0';}}
 if(ch){chunk=0;for(const char *q=ch;*q;q++){if(*q<'0'||*q>'9'||chunk>64)return -1;chunk=chunk*10+*q-'0';}}
 if(limit<2||limit>NCC_FIRST_BATCH_MAX||chunk<1||chunk>64)return -1;
 if(!getenv("NCC_LIVE_SEARCH")||!getenv("NCC_LIVE_NEURAL")||!getenv("NCC_LIVE_TRACE")||!getenv("NCC_LIVE_GLOBAL")||!getenv("NCC_LIVE_COMPACT")||!getenv("NCC_LIVE_PACKET")||!getenv("NCC_LIVE_FUSE_LOCAL")||!getenv("NCC_LIVE_FUSE_MERGE")||!getenv("NCC_DISABLE_TRANSITION_CACHE")||!getenv("NCC_LUT_GELU_TABLE")||!getenv("NCC_DETERMINISTIC_NORM")){fprintf(stderr,"NCC_LIVE_BATCH requires resident uncached fused deterministic search\n");exit(70);}
 int64_t *trace=ints((size_t)tmpcap*5);unsigned char *bad=bytes((size_t)tmpcap*3);if(!trace||!bad){free(trace);free(bad);return -1;}
 for(int base=0;base<k;base+=limit){
  int n=k-base;if(n>limit)n=limit;
  if(n==1){int j=base,start=j?ends[j-1]:0,len=ends[j]-start;int z=search(w,g,ids+start,lex+start,feat+8*start,spell+start,flags+13*start,types+start,imports+start,len,unsafe,tmp,tmpcap,NULL,0,NULL,0);if(z<1){nx=-1;break;}int children=0,functions=0;for(int i=1;i<z;i++)if(tmp[6*i+3]==0){children++;functions+=tmp[6*i]==K_FunctionDefinition;}if(children!=1||functions!=1){nx=-1;break;}nx=merge_part(x,nx,cap,tmp,z,start,len,j,1);break;}
  NccFirstInput input[NCC_FIRST_BATCH_MAX];memset(input,0,sizeof input);int64_t *mem[NCC_FIRST_BATCH_MAX]={NULL},*lineage[NCC_FIRST_BATCH_MAX]={NULL};float *encoded[NCC_FIRST_BATCH_MAX]={NULL};int good=1;
  good=batch_prepare_inputs(w,ids,lex,feat,types,unsafe,ends,base,n,input,mem,lineage,encoded);
  if(good&&getenv("NCC_BATCH_ENCODE"))good=batch_encode_inputs(w,input,n,mem,encoded);
  if(good&&ncc_front_batch_first(w,g,input,n,chunk)){fprintf(stderr,"NCC live batch GPU failure\n");exit(70);}
  if(good){nx=batch_validate_inputs(g,feat,spell,flags,imports,x,cap,tmp,tmpcap,ends,base,n,input,trace,bad,nx);good=nx>=0;}
  for(int b=0;b<n;b++){free(mem[b]);free(lineage[b]);free(encoded[b]);}
  if(!good){nx=-1;break;}
 }
 if(getenv("NCC_LIVE_DIAG"))fprintf(stderr,"live first batch %s functions=%d\n",nx>0?"accepted":"fallback",k);
 free(trace);free(bad);return nx;
}
#endif
#ifdef NCC_FUNCTION_WORKERS
/* Only the existing independent, function-only discover() path. The parent
 * has not entered neural search or initialized CUDA. Each child initializes
 * its own backend; no fork of an initialized CUDA context. Scope-dependent
 * forced partition search and fragment retries remain serial. */
static int io_read(int fd,void *dst,size_t n){
 unsigned char *p=dst;while(n){ssize_t z=read(fd,p,n);if(z<0&&errno==EINTR)continue;if(z<=0)return 0;p+=z;n-=z;}return 1;
}
static int io_write(int fd,const void *src,size_t n){
 const unsigned char *p=src;while(n){ssize_t z=write(fd,p,n);if(z<0&&errno==EINTR)continue;if(z<=0)return 0;p+=z;n-=z;}return 1;
}
static int worker_search(const float *w,const unsigned char *g,const int64_t *ids,const int64_t *lex,const int64_t *feat,const int64_t *spell,const unsigned char *flags,const unsigned char *types,const unsigned char *imports,int unsafe,int64_t *x,int cap,int64_t *tmp,int tmpcap,const int *ends,int k,int jobs){
 if(k<2||jobs<2)return -1;if(jobs>8)jobs=8;
 int nx=0;
 for(int base=0;base<k;base+=jobs){
  int count=k-base;if(count>jobs)count=jobs;
  pid_t pid[8];int fd[8];int started=0,good=1;
  for(int b=0;b<count;b++){
   int j=base+b,start=j?ends[j-1]:0,len=ends[j]-start;int f[2];
   if(pipe(f)){good=0;break;}
#ifdef __linux__
   pid_t owner=getpid();
#endif
   pid_t child=fork();
   if(child<0){close(f[0]);close(f[1]);good=0;break;}
   if(child==0){
#ifdef __linux__
    if(prctl(PR_SET_PDEATHSIG,SIGKILL)<0||getppid()!=owner)_exit(1);
#endif
    close(f[0]);for(int i=0;i<started;i++)close(fd[i]);
    int z=search(w,g,ids+start,lex+start,feat+8*start,spell+start,flags+13*start,types+start,imports+start,len,unsafe,tmp,tmpcap,NULL,0,NULL,0);
    int ok=io_write(f[1],&z,sizeof z);if(ok&&z>0)ok=io_write(f[1],tmp,(size_t)z*6*sizeof(int64_t));close(f[1]);
    exit(ok?0:1);
   }
   close(f[1]);pid[b]=child;fd[b]=f[0];started++;
  }
  for(int b=0;b<started;b++){
   int z=-1,status=0,j=base+b,start=j?ends[j-1]:0,len=ends[j]-start;
   int ok=io_read(fd[b],&z,sizeof z)&&z>0&&z<=tmpcap;
   if(ok)ok=io_read(fd[b],tmp,(size_t)z*6*sizeof(int64_t));close(fd[b]);
   pid_t r;do{r=waitpid(pid[b],&status,0);}while(r<0&&errno==EINTR);
   if(r!=pid[b]||!WIFEXITED(status)||WEXITSTATUS(status))ok=0;
   int children=0,functions=0;
   if(ok)for(int i=0;i<z;i++)if(tmp[6*i+3]==0){children++;functions+=tmp[6*i]==K_FunctionDefinition;}
   if(!ok||children!=1||functions!=1){good=0;continue;}
   if(good){nx=merge_part(x,nx,cap,tmp,z,start,len,j,1);if(nx<0)good=0;}
  }
  if(!good)return -1;
 }
 if(getenv("NCC_PARTITION_TRACE"))fprintf(stderr,"independent function workers: %d functions, %d workers\n",k,jobs);
 return nx;
}
#endif
/* Bounded nested compound decomposition. Decode the original outer syntax
 * with an empty compound, decode the removed block with the original function
 * header, then splice only the block-item descendants. All token spans refer
 * back to the original input; the independent grammar and scope replay is
 * required before returning. No source rewrite reaches semantic analysis. */
static int nested_search(const float *w,const unsigned char *g,const int64_t *ids,const int64_t *lex,const int64_t *feat,const int64_t *spell,const unsigned char *flags,const unsigned char *types,const unsigned char *imports,int n,int unsafe,int64_t *x,int cap,int64_t *out,int level){
 int open=-1,left=-1,right=-1,best=0,depth=0,rc=-1;
 int *stack=NULL,*map=NULL,*parents=NULL;int64_t *mem=NULL,*a=NULL,*b=NULL,*xx=NULL,*prec=NULL;unsigned char *f=NULL,*td=NULL,*bad=NULL;
 if(n<220||level>=24)goto direct;
 stack=malloc((size_t)n*sizeof(int));if(!stack)goto finish;
 for(int i=0;i<n;i++){
  if(flags[13*i+7])goto direct;
  int c=(int)feat[8*i+1];
  if(c==1){if(!depth&&open<0)open=i;stack[depth++]=i;}
  else if(c==-1){if(!depth)goto direct;int j=stack[--depth];if(depth&&i-j>best&&i-j>=64){left=j;right=i;best=i-j;}}
 }
 if(depth||open<0||left<=open||right>=n-1||open>256)goto direct;
 int na=n-(right-left-1),nb=open+1+right-left;
 if(na>=n||nb>=n||na<1||nb<1)goto direct;
 map=malloc((size_t)n*sizeof(int));parents=malloc((size_t)cap*sizeof(int));mem=ints((size_t)n*11);a=ints((size_t)cap*5);b=ints((size_t)cap*5);xx=ints((size_t)cap*6);prec=ints(n);f=bytes((size_t)n*15);td=bytes(n);bad=bytes((size_t)cap*3);
 if(!map||!parents||!mem||!a||!b||!xx||!prec||!f||!td||!bad)goto finish;
 int64_t *mi=mem,*ml=mi+n,*mf=ml+n,*ms=mf+8*n;unsigned char *bt=f,*it=bt+n,*fl=it+n;
 int za=-1,zb=-1;
 for(int part=0;part<2;part++){
  int count=part?nb:na;
  for(int i=0;i<count;i++){
   int q=part?(i<open?i:left+i-open):(i<=left?i:i+right-left-1);
   mi[i]=ids[q];ml[i]=lex[q];ms[i]=spell[q];memcpy(mf+8*i,feat+8*q,64);bt[i]=types[q];it[i]=imports[q];memcpy(fl+13*i,flags+13*q,13);
   if(!part)map[i]=q;
  }
  int z=nested_search(w,g,mi,ml,mf,ms,fl,bt,it,count,unsafe,xx,cap,part?b:a,level+1);
  if(z<1)goto finish;
  if(part)zb=z;else za=z;
 }
 int target=-1,body=-1,fn=-1;
 for(int i=1;i<za;i++)if(ncc_action_kind[a[5*i]]==K_CompoundStatement&&a[5*i+1]==left&&a[5*i+2]==left+2){if(target>=0)goto finish;target=i;}
 for(int i=1;i<zb;i++){
  if(b[5*i+3]==0&&ncc_action_kind[b[5*i]]==K_FunctionDefinition)fn=i;
  if(fn>=0&&b[5*i+3]==fn&&ncc_action_kind[b[5*i]]==K_CompoundStatement&&b[5*i+1]==open&&b[5*i+2]==nb)body=i;
 }
 if(target<0||body<0||za+zb-body-1>cap)goto finish;
 int nx=0;
 for(int i=0;i<za;i++){
  int64_t *s=a+5*i,*d=out+5*nx;int lo=(int)s[1],hi=(int)s[2];
  if(lo<0||hi<lo||hi>na)goto finish;
  memcpy(d,s,40);d[1]=lo==na?n:map[lo];d[2]=hi==lo?d[1]:map[hi-1]+1;d[3]=s[3]<0?-1:parents[s[3]];parents[i]=nx;nx++;
  if(i==target){
   int base=nx-body-1;
   for(int j=body+1;j<zb;j++){
    s=b+5*j;d=out+5*nx;if(s[3]<body||s[1]<open+1||s[2]>nb-1)goto finish;
    memcpy(d,s,40);d[1]+=left-open;d[2]+=left-open;d[3]=s[3]==body?parents[i]:s[3]+base;nx++;
   }
  }
 }
 if(ncc_cst_check(g,lex,n,out,nx)||ncc_convert_trace(out,nx,x))goto finish;
 for(int i=0;i<n;i++){prec[i]=feat[8*i+7];td[i]=flags[13*i+7];}
 if(ncc_scope(x,nx,n,spell,prec,td,imports,bad)!=1)goto finish;
 rc=nx;if(getenv("NCC_PARTITION_TRACE"))fprintf(stderr,"nested compound merged %d tokens, split %d + %d, level %d\n",n,na,nb,level);
 goto finish;
 direct:rc=search(w,g,ids,lex,feat,spell,flags,types,imports,n,unsafe,x,cap,NULL,0,out,1);
 finish:free(stack);free(map);free(parents);free(mem);free(a);free(b);free(xx);free(prec);free(f);free(td);free(bad);return rc;
}
/* Function-body fragment fallback. Repeat the actual function header and
 * braces, decode complete block-item groups, and merge only their body lanes.
 * The combined action tree is independently replayed over the ORIGINAL
 * lexical tokens, then scope-checked transactionally. No invented AST nodes.
 * Local typedef declarations are conservatively excluded from this route. */
static int function_fragments(const float *w,const unsigned char *g,const int64_t *ids,const int64_t *lex,const int64_t *feat,const int64_t *spell,const unsigned char *flags,const unsigned char *types,const unsigned char *imports,int n,int unsafe,int64_t *x,int cap,unsigned char *context,int context_n){
 int open=-1,depth=0,rc=-1,nx=0,body=-1,ordinal=0,start=0,k=0;
 int *ends=malloc((size_t)n*sizeof(int));int *stack=malloc((size_t)n*sizeof(int));
 int64_t *mem=ints((size_t)(MAXTOK+1)*11),*frag=ints((size_t)12*(MAXTOK+1)*6+384),*act=ints((size_t)12*(MAXTOK+1)*5+320),*merged=ints((size_t)cap*5),*prec=ints(n);
 unsigned char *f=bytes((size_t)(MAXTOK+1)*15),*td=bytes(n),*bad=bytes((size_t)cap*3);
 if(!ends||!stack||!mem||!frag||!act||!merged||!prec||!f||!td||!bad)goto done;
 /* Require recognizable ordinary function header and final closing brace. */
 for(int i=0;i<n;i++){
  int c=(int)feat[8*i+1];
  if(!depth&&c==1&&open<0){if(i<2||feat[8*(i-1)+1]!=-2)goto done;open=i;}
  if(c>0)stack[depth++]=c;else if(c<0){if(!depth||stack[--depth]!=-c)goto done;}
  if(open>=0&&i>open){
   if(flags[13*i+7])goto done;
   if(!depth&&i!=n-1)goto done;
   /* Only candidate boundaries: top-level ; or closing inner block.
    * Do not detach an else or the while tail of a do statement. */
   if(depth==1&&(feat[8*i+3]||c==-1)&&i+1<n-1&&lex[i+1]!=546&&lex[i+1]!=570&&feat[8*(i+1)+3]==0)ends[k++]=i+1;
  }
 }
 if(depth||open<0||open>256||feat[8*(n-1)+1]!=-1||!k)goto done;
 ends[k++]=n-1;start=open+1;
 for(int j=0;j<k;){
  int last=j;while(last+1<k&&ends[last+1]-start<=128)last++;
  int stop,len,z;
  retry_fragment:
  stop=ends[last];len=open+1+stop-start+1;
  if(len>MAXTOK||stop<=start)goto done;
  int64_t *mi=mem,*ml=mi+MAXTOK+1,*mf=ml+MAXTOK+1,*ms=mf+8*(MAXTOK+1);
  unsigned char *bt=f,*it=bt+MAXTOK+1,*fl=it+MAXTOK+1;
  for(int i=0;i<len;i++){
   int q=i<=open?i:i==len-1?n-1:start+i-open-1;
   mi[i]=ids[q];ml[i]=lex[q];ms[i]=spell[q];memcpy(mf+8*i,feat+8*q,64);bt[i]=types[q];it[i]=imports[q];memcpy(fl+13*i,flags+13*q,13);
  }
  z=-1;
  /* Large functions are valid parser input, not an opt-in mode. The flat
   * search becomes expensive for very large fragments, so decompose those
   * first; for moderate fragments, keep the cheaper flat search first. */
  z=-1;
  if(len>=1024)z=nested_search(w,g,mi,ml,mf,ms,fl,bt,it,len,unsafe,frag,12*(MAXTOK+1)+64,act,0);
  if(z<1)z=search(w,g,mi,ml,mf,ms,fl,bt,it,len,unsafe,frag,12*(MAXTOK+1)+64,NULL,0,act,1);
  if(z<1&&len>=220&&len<1024)z=nested_search(w,g,mi,ml,mf,ms,fl,bt,it,len,unsafe,frag,12*(MAXTOK+1)+64,act,0);
  if(z<1&&last>j){last--;goto retry_fragment;}
  if(z<1){if(getenv("NCC_PARTITION_TRACE"))fprintf(stderr,"function fragment rejected %d..%d\n",start,stop);goto done;}
  int fb=-1,fn=-1,children=0;
  for(int i=1;i<z;i++){
   if(frag[6*i+3]==0){children++;if(frag[6*i]==K_FunctionDefinition)fn=i;}
   if(fn>=0&&frag[6*i+3]==fn&&frag[6*i]==K_CompoundStatement&&frag[6*i+1]==open&&frag[6*i+2]==len)fb=i;
  }
  if(children!=1||fn<1||fb<1)goto done;
  if(body<0){
   body=fb;if(body+1>=cap)goto done;
   for(int i=0;i<=body;i++){
    memcpy(merged+5*i,act+5*i,40);
    if(i==0||i==fn||i==body)merged[5*i+2]=n;
    else if(act[5*i+2]>open)goto done;
   }
   nx=body+1;
  }else{
   /* All fragments have exactly the same lexical header, but the frozen
    * search can choose different valid header derivations. Keep the first
    * header, remap only body descendants and replay the entire original
    * function below. The independent grammar and scope checks are mandatory. */
   if(merged[5*body]!=act[5*fb])goto done;
  }
  int base=nx-fb-1;
  for(int i=fb+1;i<z;i++){
   const int64_t *v=act+5*i;int64_t *d=merged+5*nx;
   if(nx>=cap||v[3]<fb||v[1]<open+1||v[2]>len-1)goto done;
   memcpy(d,v,40);d[1]+=start-open-1;d[2]+=start-open-1;
   if(v[3]==fb){d[3]=body;d[4]=ordinal++;}else d[3]+=base;
   nx++;
  }
  start=stop;j=last+1;
 }
 if(start!=n-1||body<0||ncc_cst_check(g,lex,n,merged,nx)||ncc_convert_trace(merged,nx,x))goto done;
 for(int i=0;i<n;i++){prec[i]=feat[8*i+7];td[i]=flags[13*i+7];}
 if(ncc_scope_context(x,nx,n,spell,prec,td,imports,bad,context,context_n)!=1)goto done;
 rc=nx;if(getenv("NCC_PARTITION_TRACE"))fprintf(stderr,"function fragments merged %d tokens, %d CST nodes\n",n,nx);
 done:free(ends);free(stack);free(mem);free(frag);free(act);free(merged);free(prec);free(f);free(td);free(bad);return rc;
}
static int partition_search(const float *w,const unsigned char *g,const int64_t *ids,const int64_t *lex,const int64_t *feat,const int64_t *spell,const unsigned char *flags,const unsigned char *types,const unsigned char *imports,int n,int unsafe,int64_t *x,int cap,int64_t *tmp,int tmpcap,int *ends){
 int rc=-1,start=0,nx=0;int *stack=malloc((size_t)n*sizeof(int));unsigned char *context=bytes(n),*local_types=bytes(n+1),*local_imports=bytes(n+1);
 int trace=getenv("NCC_PARTITION_TRACE")!=NULL;
 if(!stack||!context||!local_types||!local_imports)goto finish;
 int k=declaration_ends(feat,n,ends,stack);
 if(k<1){fprintf(stderr,"partition: unbalanced or incomplete file-scope declarations\n");goto finish;}
 for(int j=0;j<k;){
  int len=ends[j]-start,last=j,z=-1;
  if(trace)fprintf(stderr,"partition %d/%d tokens %d..%d (%d)\n",j+1,k,start,ends[j],len);

  /* If a short isolated declaration is ambiguous to the frozen model, try
   * once with the next declaration(s). Context is committed only on an
   * accepted CST, and every token remains part of exactly one output group. */
  for(int attempt=0;attempt<2;attempt++){
   for(int i=0;i<len;i++){
    int q=start+i;unsigned char c=context[spell[q]];
    local_imports[i]=c?c==1:imports[q];
    local_types[i]=types[q]||local_imports[i];
   }
   local_types[len]=local_imports[len]=0;
   if(len<=MAXTOK&&len<=512)z=search(w,g,ids+start,lex+start,feat+8*start,spell+start,flags+13*start,local_types,local_imports,len,unsafe,tmp,tmpcap,context,n,NULL,0);
   if(z<0&&len>=64&&last==j){
    int fcap=12*len+64;if(fcap>cap)fcap=cap;
    int64_t *large=ints((size_t)fcap*6);
    if(large){z=function_fragments(w,g,ids+start,lex+start,feat+8*start,spell+start,flags+13*start,local_types,local_imports,len,unsafe,large,fcap,context,n);
     if(z>0){int next=merge_part(x,nx,cap,large,z,start,len,j,1);free(large);if(next<0)goto finish;nx=next;start=ends[j];j++;goto next_partition;}free(large);}
   }
   if(z<0&&len>512&&len<=MAXTOK)z=search(w,g,ids+start,lex+start,feat+8*start,spell+start,flags+13*start,local_types,local_imports,len,unsafe,tmp,tmpcap,context,n,NULL,0);
   if(z<0&&len>MAXTOK){fprintf(stderr,"partition %d exceeds neural context (%d > %d) and fragment search failed\n",j+1,len,MAXTOK);goto finish;}
   if(z<0&&len<=MAXTOK&&len<=256)z=search(w,g,ids+start,lex+start,feat+8*start,spell+start,flags+13*start,local_types,local_imports,len,unsafe,tmp,tmpcap,context,n,NULL,1);
   if(z>0||attempt||len>256||j+1>=k||ends[j+1]-start>512)break;
   last=j+1;if(last+1<k&&ends[last+1]-start<=512)last++;
   len=ends[last]-start;
   if(trace)fprintf(stderr,"partition retry %d..%d with %d tokens\n",j+1,last+1,len);
  }
  int next=merge_part(x,nx,cap,tmp,z,start,len,j,last-j+1);
  if(next<0){fprintf(stderr,"partition %d rejected, tokens %d..%d\n",j+1,start,ends[last]);goto finish;}
  nx=next;start=ends[last];j=last+1;
  next_partition:;
 }
 x[1]=0;x[2]=n;rc=nx;
 if(trace)fprintf(stderr,"partition merged %d declarations, %d tokens, %d CST nodes\n",k,n,nx);
 finish:free(stack);free(context);free(local_types);free(local_imports);return rc;
}
static int front(const float *w,const unsigned char *g,const char *s,int size,const char *path){
 int rc=2,n=0,nx=0,cap=0,tmpcap=12*(MAXTOK+1)+64;
 int64_t *lexrows=ints(4*NCC_FILE_TOKENS),*buf=NULL,*x=NULL,*tmp=NULL;
 unsigned char *flags=NULL,*types=NULL,*imports=NULL,*part=NULL;int *ends=NULL;
 if(!lexrows)goto done;
 const char *mode=getenv("NCC_PARTITION");int force=mode&&!strcmp(mode,"1"),legacy=mode&&!strcmp(mode,"0");
 if(mode&&!force&&!legacy){fprintf(stderr,"NCC_PARTITION must be 0 or 1\n");goto done;}
 int filecap=legacy?MAXTOK:NCC_FILE_TOKENS;
 n=ncc_lex(s,size,lexrows,filecap);if(n<1){fprintf(stderr,"native tokenizer: %s (%d, token capacity %d)\n",n==-4?"token capacity exceeded":n==-3?"invalid token or literal":n==-2?"unsupported input translation phase":"empty input or invalid arguments",n,filecap);goto done;}
 int t=n+1;cap=12*t+64;if(cap>NCC_FILE_NODES)cap=NCC_FILE_NODES;
 buf=ints((size_t)t*11);x=ints((size_t)cap*6);tmp=ints((size_t)tmpcap*6);flags=bytes((size_t)t*13);types=bytes(t);imports=bytes(t);part=bytes((size_t)t*2);ends=malloc((size_t)n*sizeof(int));
 if(!buf||!x||!tmp||!flags||!types||!imports||!part||!ends)goto done;
 int64_t *ids=buf,*lex=ids+t,*feat=lex+t,*spell=feat+8*t;
 for(int i=0;i<n;i++){int64_t b=lexrows[4*i],e=lexrows[4*i+1];imports[i]=e-b==17&&!memcmp(s+b,"__builtin_va_list",17);}
 int unsafe=ncc_metadata(s,size,lexrows,n,imports,ids,lex,feat,spell,flags,types,part);if(unsafe<0)goto done;
 if(force||n>MAXTOK)nx=partition_search(w,g,ids,lex,feat,spell,flags,types,imports,n,unsafe,x,cap,tmp,tmpcap,ends);
 else {
  int k=discover(feat,part,n,ends),start=0;int partition_ok=k>0;
#ifdef NCC_ACCEL
  if(k>1&&getenv("NCC_LIVE_BATCH")&&!getenv("NCC_LIVE_SHADOW")&&!getenv("NCC_LIVE_TEST_CHART")&&!getenv("NCC_LIVE_TEST_WIDTH")&&ncc_accel_backend()==2)nx=batch_search(w,g,ids,lex,feat,spell,flags,types,imports,unsafe,x,cap,tmp,tmpcap,ends,k);
#endif
#ifdef NCC_FUNCTION_WORKERS
  const char *workers=getenv("NCC_FUNCTION_JOBS");int jobs=workers?atoi(workers):1;
  if(nx<=0&&k>1&&jobs>1&&!getenv("NCC_LIVE_BATCH"))nx=worker_search(w,g,ids,lex,feat,spell,flags,types,imports,unsafe,x,cap,tmp,tmpcap,ends,k,jobs);
#endif
  if(nx>0){partition_ok=1;}else{nx=0;
  for(int j=0;j<k;j++){
   int len=ends[j]-start,z=search(w,g,ids+start,lex+start,feat+8*start,spell+start,flags+13*start,types+start,imports+start,len,unsafe,tmp,tmpcap,NULL,0,NULL,0);if(z<1){partition_ok=0;break;}
   int children=0,functions=0;for(int i=0;i<z;i++)if(tmp[6*i+3]==0){children++;functions+=tmp[6*i]==K_FunctionDefinition;}
   if(children!=1||functions!=1){partition_ok=0;break;}
   nx=merge_part(x,nx,cap,tmp,z,start,len,j,1);if(nx<0){partition_ok=0;break;}
   start=ends[j];
  }
  }
  if(partition_ok){x[1]=0;x[2]=n;}else nx=search(w,g,ids,lex,feat,spell,flags,types,imports,n,unsafe,x,cap,NULL,0,NULL,0);
 }
 if(nx<1&&!force&&!legacy&&n<=MAXTOK)nx=partition_search(w,g,ids,lex,feat,spell,flags,types,imports,n,unsafe,x,cap,tmp,tmpcap,ends);
 if(nx<1){rc=3;goto done;}
 int64_t *prec=ints(n);unsigned char *td=bytes(n),*bad=bytes((size_t)nx*3);if(!prec||!td||!bad){free(prec);free(td);free(bad);goto done;}for(int i=0;i<n;i++){prec[i]=feat[8*i+7];td[i]=flags[13*i+7];}int checked=ncc_scope(x,nx,n,spell,prec,td,imports,bad);free(prec);free(td);free(bad);if(checked!=1){rc=4;goto done;}
 int m=2*nx;int64_t *a=ints((size_t)m*31+n+4);unsigned char *v=bytes((size_t)m*3+nx);if(!a||!v){free(a);free(v);goto done;}
 int64_t *rows=a,*order=rows+9*m,*unit=order+m,*reason=unit+m,*target=reason+m,*source=target+m,*nodes=source+m,*desc=nodes+9*m,*deferred=desc+4*m,*owners=deferred+3*m,*nodeptr=owners+n,*dptr=nodeptr+2;
 unsigned char *emit=v,*valid=emit+m,*structural=valid+m,*bads=structural+m,ok=1;
 if(ncc_lower(x,nx,n,flags,spell,rows,order,emit,reason,target,source,bads)!=1||ncc_pack(nx,1,n,R_empty,rows,order,unit,emit,&ok,reason,target,source,nodes,valid,nodeptr,owners,structural,desc,deferred,dptr)){rc=5;free(a);free(v);goto done;}
 FILE *f=fopen(path,"wb");if(!f){free(a);free(v);goto done;}int64_t header[4]={1,n,nx,m};
 int success=write_array(f,"NCCAST17",1,8)&&write_array(f,header,8,4)&&write_array(f,lexrows,8,4*n)&&write_array(f,ids,8,n)&&write_array(f,spell,8,n)&&write_array(f,x,8,6*nx)&&write_array(f,nodes,8,9*m)&&write_array(f,valid,1,m)&&write_array(f,nodeptr,8,2)&&write_array(f,owners,8,n)&&write_array(f,structural,1,m)&&write_array(f,desc,8,4*m)&&write_array(f,deferred,8,3*m)&&write_array(f,dptr,8,2);int closed=fclose(f);free(a);free(v);if(success&&!closed)rc=0;else remove(path);
 done:free(lexrows);free(buf);free(x);free(tmp);free(flags);free(types);free(imports);free(part);free(ends);return rc;
}
int main(int argc,char **argv){
 if(argc!=5){fprintf(stderr,"usage: native_front weights.bin grammar.bin preprocessed.c output.ast\n");return 1;}
 float *w=malloc(NCC_WEIGHT_COUNT*sizeof(float));unsigned char *g=malloc(GRAMMAR_BYTES);char *s=malloc(MAXSRC+1);int rc=2;
 if(!w||!g||!s||!read_exact(argv[1],w,NCC_WEIGHT_COUNT*sizeof(float))||!read_exact(argv[2],g,GRAMMAR_BYTES))goto done;
#ifdef NCC_ACCEL
 ncc_live_pin_grammar(g);
#endif
 FILE *f=fopen(argv[3],"rb");if(!f)goto done;size_t n=fread(s,1,MAXSRC+1,f);int ok=!ferror(f)&&n<=MAXSRC;fclose(f);if(ok){remove(argv[4]);rc=front(w,g,s,(int)n,argv[4]);}
 done:free(w);free(g);free(s);if(rc)fprintf(stderr,"native frontend rejected (%d)\n",rc);return rc;
}
