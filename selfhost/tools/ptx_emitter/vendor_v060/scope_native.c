#define NCC_BOOT_NEEDS_QSORT 1
#include <stdlib.h>
#include <string.h>
#include "scope_native.h"
#include "schema_native.h"
#include "front_limits.h"
#define K(i) ((int)x[(i)*6])
#define B(i) ((int)x[(i)*6+1])
#define E(i) ((int)x[(i)*6+2])
#define P(i) ((int)x[(i)*6+3])
#define R(i) ((int)x[(i)*6+5])
static int core_parent(int k){return k==K_Declarator||k==K_AbstractDeclarator||k==K_DirectDeclarator||k==K_ParenthesizedDeclarator;}
static int scope_kind(int k){return k==K_TranslationUnit||k==K_FunctionDefinition||k==K_CompoundStatement||k==K_ForStatement||k==K_FunctionSuffix||k==K_IfStatement||k==K_SwitchStatement||k==K_WhileStatement||k==K_DoStatement;}
static int binary(int k){return k==K_BinaryExpression||k==K_AssignmentExpression||k==K_CommaExpression||k==K_ConditionalExpression;}
typedef struct {int scope,time;int64_t name;int td,order;} Event;
static int event_cmp(const void *a,const void *b){const Event *u=a,*v=b;if(u->scope!=v->scope)return u->scope<v->scope?-1:1;if(u->name!=v->name)return u->name<v->name?-1:1;if(u->time!=v->time)return u->time<v->time?-1:1;return (u->order>v->order)-(u->order<v->order);}
static int lookup(const Event *ev,int n,int sc,int64_t name,int time){int lo=0,hi=n;while(lo<hi){int m=lo+(hi-lo)/2;const Event *v=ev+m;if(v->scope<sc||(v->scope==sc&&(v->name<name||(v->name==name&&v->time<=time))))lo=m+1;else hi=m;}if(lo&&ev[lo-1].scope==sc&&ev[lo-1].name==name)return ev[lo-1].td;return -1;}
int ncc_convert_trace(const int64_t *tr,int n,int64_t *x){if(n<1)return -1;for(int i=0;i<n;i++){int64_t a=tr[5*i];if(a<0||a>=(int64_t)(sizeof(ncc_action_kind)/sizeof(ncc_action_kind[0])))return -1;x[6*i]=ncc_action_kind[a];for(int j=1;j<5;j++)x[6*i+j]=tr[5*i+j];x[6*i+5]=ncc_action_role[a];}return 0;}
/* Independent validation passes; all share the original numeric scratch lanes. */
static int prepare_scope(const int64_t *x,int n,int t,int *mem){
 int *end=mem,*root=end+n,*name=root+n,*decl=name+n,*first=decl+n,*scope=first+n,*suffix=scope+n,*selected=suffix+n,*ct=selected+n,*op=ct+n;
 for(int i=0;i<n;i++){
  if(x[i*6+1]<0||x[i*6+2]<x[i*6+1]||x[i*6+2]>t||x[i*6+3]>=i||x[i*6+3]<-1||(!i&&P(i)!=-1)||(i&&P(i)<0)||(i&&B(i)<B(i-1)))return 0;
  int p=P(i),k=K(i);if(p>=0&&(B(i)<B(p)||E(i)>E(p)))return 0;
  end[i]=i+1;name[i]=t;decl[i]=first[i]=suffix[i]=n;selected[i]=-1;
  root[i]=p>=0&&core_parent(K(p))&&(core_parent(k)||k==K_DeclaratorIdentifier)?root[p]:i;
  scope[i]=p<0?-1:scope_kind(K(p))?p:scope[p];
 }
 for(int i=n-1;i>=0;i--){int p=P(i);if(p>=0){if(end[i]>end[p])end[p]=end[i];first[p]=i;}}
 for(int i=0;i<n;i++){int k=K(i),p=P(i);if(k==K_DeclaratorIdentifier&&B(i)<name[root[i]])name[root[i]]=B(i);if(p>=0&&!core_parent(K(p))&&core_parent(k)&&decl[p]==n)decl[p]=i;if(k==K_FunctionSuffix&&p>=0&&core_parent(K(p))&&suffix[root[p]]==n)suffix[root[p]]=i;}
 return 1;
}
static void check_operators(const int64_t *x,int n,int t,const int64_t *prec,int *mem,unsigned char *bad){
 int *end=mem,*root=end+n,*name=root+n,*decl=name+n,*first=decl+n,*scope=first+n,*suffix=scope+n,*selected=suffix+n,*ct=selected+n,*op=ct+n;
 int c=-1;for(int j=0;j<t;j++){while(c+1<n&&B(c+1)<=j)c++;int u=c;while(u>=0&&E(u)<=j)u=P(u);if(u>=0&&B(u)<=j){ct[u]++;if(prec[j]>op[u])op[u]=(int)prec[j];}}
 for(int i=0;i<n;i++){int k=K(i);op[i]=k==K_ConditionalExpression?3:binary(k)&&ct[i]==1?op[i]:0;bad[3*i]=binary(k)&&!op[i];}
 for(int i=0;i<n;i++){int p=P(i);if(p>=0&&op[i]>0&&op[p]>0&&!(op[p]==3&&R(i)==R_true)){int ar=op[p]==2||op[p]==3;bad[3*i+1]=op[i]<op[p]||(op[i]==op[p]&&(ar?(R(i)==R_left||R(i)==R_condition):R(i)==R_right));}
  if(p>=0&&K(i)==K_CommaExpression&&(K(p)==K_ExpressionInitializer||(K(p)==K_CallExpression&&R(i)==R_argument)))bad[3*i+1]=1;
  if(K(i)==K_FunctionDefinition){int ds=decl[i]<n?decl[i]:n-1;int s=suffix[ds];if(s<n)selected[s]=i;}}
 }
static void push_event(Event *ev,int i,int sc,int tm,int64_t nm,int td,int order){
 ev[i].scope=sc;ev[i].time=tm;ev[i].name=nm;ev[i].td=td;ev[i].order=order;
}
static int collect_events(const int64_t *x,int n,int t,const int64_t *spell,const unsigned char *tdflag,int *mem,Event *ev){
 int *end=mem,*root=end+n,*name=root+n,*decl=name+n,*first=decl+n,*scope=first+n,*suffix=scope+n,*selected=suffix+n,*ct=selected+n,*op=ct+n;
 int ne=0;
 for(int i=0;i<n;i++){
  int k=K(i),p=P(i),ds=decl[i]<n?decl[i]:n-1,ename=name[ds],time=end[ds],td=0;
  int param=k==K_ParameterDeclaration||k==K_ParameterIdentifier;
  if(k==K_ParameterIdentifier||k==K_Enumerator){ename=B(i);time=end[i];}if(k==K_FunctionDefinition)time=i;
  if(k==K_InitDeclarator){int spec=first[p>=0?p:0];if(spec>=n)spec=n-1;for(int j=B(spec);j<E(spec);j++)td|=tdflag[j]!=0;}
  if((param||k==K_InitDeclarator||k==K_Enumerator||k==K_FunctionDefinition)&&ename<t&&scope[i]>=0){push_event(ev,ne,scope[i],time,spell[ename],td,i);ne++;}
  if(param&&p>=0&&K(p)==K_FunctionSuffix&&selected[p]>=0&&ename<t){int fn=selected[p],fd=decl[fn]<n?decl[fn]:n-1;push_event(ev,ne,fn,end[fd],spell[ename],0,n+i);ne++;}
 }
 return ne;
}
static int validate_scope(const int64_t *x,int n,int t,const int64_t *spell,const unsigned char *imported,unsigned char *bad,unsigned char *context,int *mem,Event *ev,int ne){
 int *end=mem,*root=end+n,*name=root+n,*decl=name+n,*first=decl+n,*scope=first+n,*suffix=scope+n,*selected=suffix+n,*ct=selected+n,*op=ct+n;
 qsort(ev,(size_t)ne,sizeof(Event),event_cmp);int rc=1;
 for(int i=0;i<n;i++){
  int k=K(i);if((k==K_TypedefName||k==K_IdentifierExpression)&&B(i)<E(i)&&B(i)<t){int sc=scope[i],v=-1,d=0;while(sc>=0&&d<128){if(v<0)v=lookup(ev,ne,sc,spell[B(i)],i);sc=scope[sc];d++;}if(v<0)v=imported[B(i)]!=0;bad[3*i+2]=v!=(k==K_TypedefName)||sc>=0;}
  if(bad[3*i]||bad[3*i+1]||bad[3*i+2])rc=0;
 }
 /* Only commit validated file-scope bindings; local scopes never escape.
  * Sorted events for a spelling are in declaration order. 1=typedef,
  * 2=ordinary name, 0=not yet seen. */
 if(rc==1&&context)for(int j=0;j<ne;j++)if(ev[j].scope==0)context[ev[j].name]=ev[j].td?1:2;
 return rc;
}
int ncc_scope_context(const int64_t *x,int n,int t,const int64_t *spell,const int64_t *prec,const unsigned char *tdflag,const unsigned char *imported,unsigned char *bad,unsigned char *context,int context_n){
 if(n<1||n>NCC_FILE_NODES||t<0||t>NCC_FILE_TOKENS||context_n<0)return -1;
 if(context)for(int j=0;j<t;j++)if(spell[j]<0||spell[j]>=context_n)return -1;
 int *mem=calloc((size_t)n*10,sizeof(int));Event *ev=malloc((size_t)n*2*sizeof(Event));if(!mem||!ev){free(mem);free(ev);return -1;}
 int rc=-1;memset(bad,0,(size_t)n*3);
 if(prepare_scope(x,n,t,mem)){
  check_operators(x,n,t,prec,mem,bad);
  int ne=collect_events(x,n,t,spell,tdflag,mem,ev);
  rc=validate_scope(x,n,t,spell,imported,bad,context,mem,ev,ne);
 }
 free(mem);free(ev);return rc;
}

int ncc_scope(const int64_t *x,int n,int t,const int64_t *spell,const int64_t *prec,const unsigned char *tdflag,const unsigned char *imported,unsigned char *bad){return ncc_scope_context(x,n,t,spell,prec,tdflag,imported,bad,NULL,0);}
