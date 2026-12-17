#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <assert.h>
#define GFN static
#include "body.h"
#include "pack.h"
#include "parallel.h"
#define N 128
#define KB 32
#define GB 64
#define PB 128
typedef struct {GI c[8],r[N*7],a[N*32],t[N*2],m[N],f[N],o[N],e[GB*2],b[KB*4],ph[PB*3];unsigned char live[N];unsigned status;} Unit;
static E2SSA view(Unit *u){E2SSA s={1,N,N,KB,3,GB,PB,128,u->c,u->r,u->a,u->t,u->m,u->f,u->o,u->e,u->b,u->ph,u->live,&u->status};return s;}
static void init(Unit *u,int nl,int blocks){memset(u,255,sizeof(*u));memset(u->c,0,sizeof u->c);memset(u->live,0,sizeof u->live);u->status=0;u->c[0]=u->c[1]=nl;u->c[2]=blocks;u->c[7]=2;for(int i=0;i<blocks;i++){u->b[4*i]=i<4?0:1;u->b[4*i+1]=i;u->b[4*i+2]=i==0||i==4;u->b[4*i+3]=1;}}
static void row(Unit *u,int i,int op,int ty,int b,int a,int z,int val){u->r[7*i]=op;u->r[7*i+1]=ty;u->r[7*i+2]=b;u->r[7*i+3]=u->b[4*b];u->r[7*i+4]=b;u->r[7*i+5]=val;u->r[7*i+6]=-1;u->a[32*i]=a;u->a[32*i+1]=z;u->live[i]=1;}
static int add(Unit *u,int op,int ty,int b,int a,int z,int val){int i=u->c[0]++;row(u,i,op,ty,b,a,z,val);u->o[u->c[3]++]=i;return i;}
static void edge(Unit *u,int a,int z){int e=u->c[5]++;u->e[2*e]=a;u->e[2*e+1]=z;}
static void phi(Unit *u,int id,int b,int v){int p=u->c[4]++;u->ph[3*p]=id;u->ph[3*p+1]=b;u->ph[3*p+2]=v;}
static int br(Unit *u,int b,int z){int i=add(u,OP_br,0,b,-1,-1,-1);u->t[2*i]=z;edge(u,b,z);return i;}
static int cbr(Unit *u,int b,int cond,int t,int f){int i=add(u,OP_cbr,0,b,cond,-1,-1);u->t[2*i]=t;u->t[2*i+1]=f;edge(u,b,t);edge(u,b,f);return i;}
static int fixture(Unit *u,int join){init(u,join?3:2,join?8:7);row(u,0,OP_phi,7,3,-1,-1,0);row(u,1,OP_phi,1,3,-1,-1,0);if(join)row(u,2,OP_phi,7,join==2?5:7,-1,-1,0);
 int x=add(u,OP_arg,7,0,-1,-1,0),mem=add(u,OP_mem_start,1,0,-1,-1,0),zero=add(u,OP_const,7,0,-1,-1,0),cond=add(u,OP_ne,2,0,x,zero,0);cbr(u,0,cond,1,2);
 int call=add(u,OP_call,7,1,x,-1,0);u->f[call]=1;u->m[call]=mem;int one=add(u,OP_const,7,1,-1,-1,1),sum=add(u,OP_add,7,1,call,one,0);br(u,1,3);br(u,2,3);phi(u,0,1,sum);phi(u,0,2,zero);phi(u,1,1,call);phi(u,1,2,mem);int ret=add(u,OP_ret,0,3,0,-1,0);u->m[ret]=1;
 int y=add(u,OP_arg,7,4,-1,-1,0);
 if(join==2){int z=add(u,OP_const,7,4,-1,-1,0),one=add(u,OP_const,7,4,-1,-1,1),four=add(u,OP_const,7,4,-1,-1,4);br(u,4,5);int cmp=add(u,OP_ult,2,5,2,four,0);cbr(u,5,cmp,6,7);int inc=add(u,OP_add,7,6,2,one,0);br(u,6,5);phi(u,2,4,z);phi(u,2,6,inc);int res=add(u,OP_add,7,7,y,2,0);add(u,OP_ret,0,7,res,-1,0);return call;}
 int two=add(u,OP_const,7,4,-1,-1,2),cmp=add(u,OP_ult,2,4,y,two,0);cbr(u,4,cmp,5,6);
 int plus=add(u,OP_add,7,5,y,two,0),minus=add(u,OP_sub,7,6,y,two,0);
 if(join){br(u,5,7);br(u,6,7);phi(u,2,5,plus);phi(u,2,6,minus);add(u,OP_ret,0,7,2,-1,0);}else{add(u,OP_ret,0,5,plus,-1,0);add(u,OP_ret,0,6,minus,-1,0);}return call;}
/* Independent interpreter: block traversal, simultaneous PHIs, no use of
 * transaction maps. Only fixture opcodes are implemented. */
static uint32_t execute(const Unit *u,int fn,uint32_t x){uint32_t v[N]={0},tmp[N];int b=-1,pred=-1;for(int j=0;j<u->c[2];j++)if(u->b[4*j]==fn&&u->b[4*j+2])b=j;assert(b>=0);
 for(int step=0;step<100;step++){memcpy(tmp,v,sizeof v);for(int q=0;q<u->c[1];q++)if(u->live[q]&&u->r[7*q+2]==b){int hits=0;for(int j=0;j<u->c[4];j++)if(u->ph[3*j]==q&&u->ph[3*j+1]==pred){tmp[q]=v[u->ph[3*j+2]];hits++;}assert(hits==1);}memcpy(v,tmp,sizeof v);int next=-1;
 for(int j=0;j<u->c[3];j++){int i=u->o[j];if(!u->live[i]||u->r[7*i+2]!=b)continue;int aa=u->a[32*i],bb=u->a[32*i+1];uint32_t a=aa<0?0:v[aa],z=bb<0?0:v[bb];switch(u->r[7*i]){case OP_arg:v[i]=x;break;case OP_mem_start:break;case OP_const:v[i]=u->r[7*i+5];break;case OP_ne:v[i]=a!=z;break;case OP_ult:v[i]=a<z;break;case OP_add:v[i]=a+z;break;case OP_sub:v[i]=a-z;break;case OP_call:v[i]=execute(u,u->f[i],a);break;case OP_br:next=u->t[2*i];break;case OP_cbr:next=u->t[2*i+(a?0:1)];break;case OP_ret:return a;default:abort();}if(next>=0)break;}assert(next>=0);pred=b;b=next;}
 abort();}
static void check(const Unit *u){int seen[N]={0};for(int j=0;j<u->c[3];j++){int i=u->o[j];assert(i>=u->c[1]&&i<u->c[0]&&!seen[i]++);}for(int j=0;j<u->c[0];j++){int b=u->r[7*j+2],fn=u->r[7*j+3];assert(b>=0&&b<u->c[2]&&u->b[4*b]==fn);if(j<u->c[1]&&u->live[j])assert(u->r[7*j]==OP_phi);for(int l=0;l<32;l++){int a=u->a[32*j+l];assert(a==-1||(a>=0&&a<u->c[0]&&u->r[7*a+3]==fn));}}for(int j=0;j<u->c[4];j++){int q=u->ph[3*j],p=u->ph[3*j+1],v=u->ph[3*j+2],b=u->r[7*q+2],hits=0;assert(q>=0&&q<u->c[1]&&v>=0&&v<u->c[0]);for(int e=0;e<u->c[5];e++)hits+=u->e[2*e]==p&&u->e[2*e+1]==b;assert(hits==1);}for(int b=0;b<u->c[2];b++){int n=0,last=-1;for(int j=0;j<u->c[3];j++){int i=u->o[j];if(!u->live[i]||u->r[7*i+2]!=b)continue;assert(n==0);last=i;int op=u->r[7*i];n+=op==OP_ret||op==OP_br||op==OP_cbr;}assert(n==1);(void)last;}}
#include "parallel_cpu.h"
#ifdef GENERATE_GPU_CASES
static FILE *cases;
static int num_cases;
static void capture_case(E2SSA s,E2SSA d,GI site,int approval,R20GPlan *q){
 Unit expected; memcpy(&expected,d.counts,sizeof expected); E2SSA out=view(&expected);
 out.C=d.C;out.K=d.K;out.E=d.E;out.G=d.G;out.P=d.P;
 for(int i=0;i<N;i++)gwrite(s,out,q,i);
 GI meta[7]={site,approval,q->ok,d.C,d.K,d.G,d.P};
 assert(fwrite(meta,sizeof meta,1,cases)==1);
 assert(fwrite(s.counts,sizeof(Unit),1,cases)==1);
 assert(fwrite(d.counts,sizeof(Unit),1,cases)==1);
 assert(fwrite(&expected,sizeof expected,1,cases)==1);num_cases++;
}
#endif
static void parity_plan(E2SSA s,E2SSA d,GI site,int approval,R20GPlan *q){
 static R20GPlan ref;gplan(s,d,site,approval,&ref);parallel_plan(s,d,site,approval,q);assert(!!ref.ok==!!q->ok);
#ifdef GENERATE_GPU_CASES
 capture_case(s,d,site,approval,q);
#endif
 if(!q->ok)return;
 assert(ref.retphi==q->retphi&&ref.memphi==q->memphi&&ref.entry==q->entry&&ref.n==q->n&&ref.nl==q->nl&&ref.k==q->k&&ref.ne==q->ne&&ref.ng==q->ng&&ref.np==q->np);
 for(int i=0;i<R20G_P;i++)assert(!gpcheck(s,&ref,q,i));for(int b=0;b<s.counts[2];b++)assert(ref.outmem[b]==q->outmem[b]);
}
#define gplan parity_plan
static void packcheck(E2SSA s,E2SSA d,R20GPlan *p){static R20GPlan q;memset(&q,0xa5,sizeof q);gpinit(p,&q);assert(!q.ok);for(int i=R20G_P-1;i>=0;i--)gpmap(s,p,&q,i);for(int i=0;i<R20G_P;i++)gptuples(s,p,&q,(i*613)%R20G_P);for(int i=0;i<R20G_P;i++)assert(!gpcheck(s,p,&q,i));q.ok=1;static Unit out;E2SSA ov=view(&out);for(int i=0;i<N;i++)gwrite(s,ov,&q,i);assert(!memcmp(out.r,d.rows,sizeof out.r));assert(!memcmp(out.a,d.args,sizeof out.a));assert(!memcmp(out.ph,d.phi,sizeof out.ph));assert(!memcmp(out.e,d.edges,sizeof out.e));assert(!memcmp(out.m,d.mem,sizeof out.m));assert(!memcmp(out.o,d.order,sizeof out.o));assert(!memcmp(out.f,d.call,sizeof out.f));assert(!memcmp(out.b,d.blocks,sizeof out.b));assert(!memcmp(out.t,d.targets,sizeof out.t));}
int main(void){static Unit s,d,bad;static R20GPlan plan;int count=0,reject=0;uint32_t rng=7;
 for(int j=0;j<3;j++){int site=fixture(&s,j);E2SSA sv=view(&s),dv=view(&d);gplan(sv,dv,site,1,&plan);assert(plan.ok);for(int i=0;i<N;i++)gwrite(sv,dv,&plan,i);check(&d);packcheck(sv,dv,&plan);assert(d.r[7*plan.old[site]]==OP_br);assert(plan.retphi>=0);int memhits=0;for(int e=0;e<d.c[4];e++)if(d.ph[3*e]==1&&d.ph[3*e+1]==plan.cont){assert(d.ph[3*e+2]==plan.memphi);memhits++;}assert(memhits==1);for(int i=0;i<10000;i++){rng=rng*1664525u+1013904223u;uint32_t x=i<4?(uint32_t)i:rng;assert(execute(&s,0,x)==execute(&d,0,x));assert(execute(&s,1,x)==execute(&d,1,x));count+=2;}
  for(int q=0;q<12;q++){bad=s;E2SSA bv=view(&bad),out=dv;int cert=1;switch(q){case 0:cert=0;break;case 1:out.C=s.c[0];break;case 2:bad.f[site]=0;break;case 3:bad.o[0]=site;break;case 4:bad.r[7*(bad.c[0]-1)]=OP_store;break;case 5:bad.r[7*(bad.c[0]-1)]=OP_call;break;case 6:bad.e[0]=-1;break;case 7:out.K=s.c[2];break;case 8:out.G=s.c[5];break;case 9:out.P=s.c[4];break;case 10:bad.m[site]=-1;break;case 11:bad.status=1;break;}gplan(bv,out,site,cert,&plan);assert(!plan.ok);Unit snapshot=d;for(int i=0;i<N;i++)gwrite(bv,out,&plan,i);assert(!memcmp(&snapshot,&d,sizeof d));reject++;}
 }
 printf("CFG fixtures: 3/3; differential function evaluations: %d/%d; rejected invalid cases: %d/%d\n",count,count,reject,reject);return 0;}
