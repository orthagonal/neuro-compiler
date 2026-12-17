#define main original_fixture_main
#include "test_cfg.c"
#undef main
/* One pointer argument and one scalar argument. The pointer is an index into
 * a small shared test memory; separate scalar and memory result channels. */
static int effects(Unit *u,int join,int nested){init(u,join?6:4,join?9:8);u->c[7]=3;
 // blocks 0..3 caller; 4..6 or 7 callee; last helper
 int helper=join?8:7;u->b[4*helper]=2;u->b[4*helper+2]=1;
 row(u,0,OP_phi,7,3,-1,-1,0);row(u,1,OP_phi,1,3,-1,-1,0);
 row(u,2,OP_phi,1,5,-1,-1,0);row(u,3,OP_phi,1,6,-1,-1,0);
 if(join){row(u,4,OP_phi,7,7,-1,-1,0);row(u,5,OP_phi,1,7,-1,-1,0);}
 int x=add(u,OP_arg,7,0,-1,-1,0),mem=add(u,OP_mem_start,1,0,-1,-1,0),ptr=add(u,OP_const,7,0,-1,-1,0),cond=add(u,OP_ne,2,0,x,ptr,0);cbr(u,0,cond,1,2);
 int site=add(u,OP_call,7,1,x,ptr,0);u->f[site]=1;u->m[site]=mem;
 int load=add(u,OP_load,7,1,ptr,-1,0);u->m[load]=site;int sum=add(u,OP_add,7,1,site,load,0);br(u,1,3);br(u,2,3);phi(u,0,1,sum);phi(u,0,2,ptr);phi(u,1,1,load);phi(u,1,2,mem);int r=add(u,OP_ret,0,3,0,-1,0);u->m[r]=1;
 int y=add(u,OP_arg,7,4,-1,-1,0),p=add(u,OP_arg,7,4,-1,-1,1),ms=add(u,OP_mem_start,1,4,-1,-1,0),two=add(u,OP_const,7,4,-1,-1,2),cmp=add(u,OP_ult,2,4,y,two,0);cbr(u,4,cmp,5,6);phi(u,2,4,ms);phi(u,3,4,ms);
 int plus=add(u,OP_add,7,5,y,two,0),st=add(u,OP_store,1,5,p,plus,0);u->m[st]=2;int av=plus,am=st;
 if(nested){av=add(u,OP_call,7,5,plus,p,0);u->f[av]=2;u->m[av]=st;am=av;}
 int minus=add(u,OP_sub,7,6,y,two,0),st2=add(u,OP_store,1,6,p,minus,0);u->m[st2]=3;
 if(join){br(u,5,7);br(u,6,7);phi(u,4,5,av);phi(u,4,6,minus);phi(u,5,5,am);phi(u,5,6,st2);r=add(u,OP_ret,0,7,4,-1,0);u->m[r]=5;}else{r=add(u,OP_ret,0,5,av,-1,0);u->m[r]=am;r=add(u,OP_ret,0,6,minus,-1,0);u->m[r]=st2;}
 int a=add(u,OP_arg,7,helper,-1,-1,0),b=add(u,OP_arg,7,helper,-1,-1,1),m=add(u,OP_mem_start,1,helper,-1,-1,0),one=add(u,OP_const,7,helper,-1,-1,1),val=add(u,OP_add,7,helper,a,one,0),store=add(u,OP_store,1,helper,b,val,0);u->m[store]=m;r=add(u,OP_ret,0,helper,val,-1,0);u->m[r]=store;return site;}
static uint32_t eval(const Unit *u,int fn,uint32_t x,uint32_t ptr,uint32_t *memory){uint32_t v[N]={0},tmp[N];int b=-1,pred=-1;for(int j=0;j<u->c[2];j++)if(u->b[4*j]==fn&&u->b[4*j+2])b=j;assert(b>=0);
 for(int step=0;step<100;step++){memcpy(tmp,v,sizeof v);for(int q=0;q<u->c[1];q++)if(u->live[q]&&u->r[7*q+2]==b){int hits=0;for(int j=0;j<u->c[4];j++)if(u->ph[3*j]==q&&u->ph[3*j+1]==pred){tmp[q]=v[u->ph[3*j+2]];hits++;}assert(hits==1);}memcpy(v,tmp,sizeof v);int next=-1;
 for(int j=0;j<u->c[3];j++){int i=u->o[j];if(!u->live[i]||u->r[7*i+2]!=b)continue;int aa=u->a[32*i],bb=u->a[32*i+1];uint32_t a=aa<0?0:v[aa],z=bb<0?0:v[bb];switch(u->r[7*i]){case OP_arg:v[i]=u->r[7*i+5]?ptr:x;break;case OP_mem_start:break;case OP_const:v[i]=u->r[7*i+5];break;case OP_ne:v[i]=a!=z;break;case OP_ult:v[i]=a<z;break;case OP_add:v[i]=a+z;break;case OP_sub:v[i]=a-z;break;case OP_load:assert(a<4);v[i]=memory[a];break;case OP_store:assert(a<4);memory[a]=z;break;case OP_call:v[i]=eval(u,u->f[i],a,z,memory);break;case OP_br:next=u->t[2*i];break;case OP_cbr:next=u->t[2*i+(a?0:1)];break;case OP_ret:return a;default:abort();}if(next>=0)break;}assert(next>=0);pred=b;b=next;}abort();}
#ifndef R20_FIXTURE_ONLY
int main(void){static Unit s,d,bad,twice;static R20GPlan plan,second;int count=0,negative=0,nestedcount=0;uint32_t rng=13;
 for(int join=0;join<2;join++)for(int nested=0;nested<2;nested++)for(int simplified=0;simplified<2;simplified++){int site=effects(&s,join,nested);
 if(simplified){/* Mimic B3's eliminated single-predecessor memory PHIs and implicit return token. */int start=-1;for(int i=0;i<s.c[0];i++)if(s.r[7*i+3]==1&&s.r[7*i]==OP_mem_start)start=i;assert(start>=0);s.live[2]=s.live[3]=0;for(int i=0;i<s.c[0];i++){if(s.m[i]==2||s.m[i]==3)s.m[i]=start;if(s.r[7*i+3]==1&&s.r[7*i]==OP_ret)s.m[i]=-1;}int n=0;for(int j=0;j<s.c[4];j++){if(s.ph[3*j]==2||s.ph[3*j]==3)continue;for(int q=0;q<3;q++)s.ph[3*n+q]=s.ph[3*j+q];n++;}s.c[4]=n;}
E2SSA sv=view(&s),dv=view(&d);gplan(sv,dv,site,1,&plan);assert(plan.ok);for(int i=0;i<N;i++)gwrite(sv,dv,&plan,i);check(&d);packcheck(sv,dv,&plan);assert(plan.memphi>=0);if(!join)assert(d.r[7*plan.memphi]==OP_phi&&d.r[7*plan.memphi+1]==1);int hits=0;for(int i=0;i<d.c[0];i++)if(d.live[i]&&d.r[7*i+3]==0&&d.r[7*i]==OP_call){assert(d.f[i]==2);hits++;}assert(hits==nested);
 if(nested){int next=-1;for(int i=0;i<d.c[0];i++)if(d.live[i]&&d.r[7*i+3]==0&&d.r[7*i]==OP_call)next=i;assert(next>=0);E2SSA tv=view(&twice);gplan(dv,tv,next,1,&second);assert(second.ok);for(int i=0;i<N;i++)gwrite(dv,tv,&second,i);check(&twice);packcheck(dv,tv,&second);for(int i=0;i<twice.c[0];i++)assert(!twice.live[i]||twice.r[7*i+3]!=0||twice.r[7*i]!=OP_call);}

 for(int i=0;i<10000;i++){rng=rng*1664525u+1013904223u;uint32_t x=i<4?(uint32_t)i:rng;for(int fn=0;fn<3;fn++){uint32_t a[4]={rng,2,3,4},b[4];memcpy(b,a,sizeof a);assert(eval(&s,fn,x,0,a)==eval(&d,fn,x,0,b));assert(!memcmp(a,b,sizeof a));count++;if(nested){uint32_t c[4]={rng,2,3,4};assert(eval(&s,fn,x,0,c)==eval(&twice,fn,x,0,(uint32_t[4]){rng,2,3,4}));uint32_t e[4]={rng,2,3,4};eval(&twice,fn,x,0,e);assert(!memcmp(c,e,sizeof c));nestedcount++;}}}
 for(int q=0;q<5;q++){bad=s;int st=-1,ret=-1;for(int i=0;i<s.c[0];i++)if(s.r[7*i+3]==1){if(s.r[7*i]==OP_store)st=i;if(s.r[7*i]==OP_ret)ret=i;}switch(q){case 0:bad.m[st]=-1;break;case 1:bad.m[ret]=2;break;case 2:bad.ph[3*0+2]=-1;break;case 3:bad.r[7*st]=OP_vstore;break;case 4:bad.r[7*st]=OP_atomic_store;break;}gplan(view(&bad),dv,site,1,&plan);assert(!plan.ok);Unit snapshot=d;for(int i=0;i<N;i++)gwrite(view(&bad),dv,&plan,i);assert(!memcmp(&snapshot,&d,sizeof d));negative++;}}
 printf("Effectful CFG fixtures: 8/8; paired return and memory comparisons: %d/%d; rejected cases: %d/%d\n",count,count,negative,negative);printf("Repeated nested inlining comparisons: %d/%d\n",nestedcount,nestedcount);}

#endif
