#include <stdlib.h>
#include <string.h>
#include "prepare_native.h"
#include "prepare_tables.h"
#include "front_limits.h"
static int eq(const char *s,int n,const char *w){return n==(int)strlen(w)&&!memcmp(s,w,(size_t)n);}
static int prefix(const char *s,int n,const char *w){int m=(int)strlen(w);return n>=m&&!memcmp(s,w,(size_t)m);}
int ncc_metadata(const char *s,int bytes,const int64_t *lex,int n,const unsigned char *imported,int64_t *ids,int64_t *terms,int64_t *features,int64_t *spell,unsigned char *flags,unsigned char *types,unsigned char *partition){
 static const char *typewords[]={"void","char","short","int","long","float","double","signed","unsigned","_Bool","_Complex","_Imaginary","const","restrict","volatile","_Atomic","struct","union","enum"};
 if(n<0||n>NCC_FILE_TOKENS||bytes<0)return -1;
 int slots=1;while(slots<2*(n+1))slots*=2;
 int *index=calloc((size_t)slots,sizeof(int));if(!index)return -1;
 memset(features,0,(size_t)(n+1)*8*sizeof(int64_t));memset(flags,0,(size_t)(n+1)*13);memset(types,0,(size_t)(n+1));memset(partition,0,(size_t)(n+1)*2);
 int next=0,unsafe=0;
 for(int i=0;i<n;i++){
  int64_t a=lex[4*i],b=lex[4*i+1];if(a<0||b<=a||b>bytes){free(index);return -1;}const char *w=s+a;int m=(int)(b-a);int64_t *f=features+8*i;unsigned char *g=flags+13*i;
  ids[i]=lex[4*i+2];terms[i]=lex[4*i+3];
  for(unsigned j=0;j<sizeof(prep_entries)/sizeof(prep_entries[0]);j++)if(eq(w,m,prep_entries[j].s)){f[0]=prep_entries[j].raw;f[1]=prep_entries[j].code;f[2]=prep_entries[j].op;f[7]=prep_entries[j].prec;break;}
  f[3]=eq(w,m,";");f[4]=eq(w,m,"return");f[5]=f[3];for(unsigned j=0;j<sizeof(prep_literals)/sizeof(prep_literals[0]);j++)if(terms[i]==prep_literals[j])f[6]=1;
  g[0]=eq(w,m,"__func__");g[1]=prefix(w,m,"__c11_atomic")||prefix(w,m,"__atomic_");g[2]=eq(w,m,"=");g[3]=eq(w,m,"[")||eq(w,m,"<:");g[4]=eq(w,m,"(");g[5]=eq(w,m,"?");g[6]=eq(w,m,";");g[7]=eq(w,m,"typedef");g[8]=eq(w,m,"void");g[9]=eq(w,m,"{");g[10]=eq(w,m,"->");g[11]=eq(w,m,"_Noreturn");for(int j=0;j<m;j++)if(w[j]=='.'||w[j]=='e'||w[j]=='E'||w[j]=='p'||w[j]=='P')g[12]=1;
  types[i]=imported[i]!=0;for(unsigned j=0;j<sizeof(typewords)/sizeof(typewords[0]);j++)if(eq(w,m,typewords[j]))types[i]=1;
  unsafe|=g[7]||imported[i];partition[2*i]=eq(w,m,"int")||eq(w,m,"static");partition[2*i+1]=g[7]||eq(w,m,"struct")||eq(w,m,"union")||eq(w,m,"enum")||eq(w,m,"#");
  uint64_t h=14695981039346656037ULL;for(int j=0;j<m;j++){h^=(unsigned char)w[j];h*=1099511628211ULL;}
  int slot=(int)(h&(uint64_t)(slots-1));while(index[slot]){int j=index[slot]-1;if(lex[4*j+1]-lex[4*j]==m&&!memcmp(w,s+lex[4*j],(size_t)m))break;slot=(slot+1)&(slots-1);}
  if(index[slot])spell[i]=spell[index[slot]-1];else{index[slot]=i+1;spell[i]=next++;}
 }
 ids[n]=0;terms[n]=-1;spell[n]=-1;free(index);return unsafe;
}
/* Delimiter and group arrays are dense integer lanes, one per token. */
static int delimit(const int64_t *f,int n,int col,int *match,int *parent,int *stack){
 int d=0;for(int i=0;i<n;i++){int c=(int)f[8*i+col];match[i]=-1;parent[i]=d?stack[d-1]:-1;if(c>0)stack[d++]=i;else if(c<0){if(!d||f[8*stack[d-1]+col]!=-c)return 0;int j=stack[--d];match[i]=j;match[j]=i;}}return d==0;
}
static void expr(const int64_t *f,const unsigned char *types,int n,int extended,const int *match,const int *parent,int *ret,int *end,int *group,int *prev,int *next,int *count,int *bad,int *first,int *last,int64_t *out){
 for(int i=0;i<=n;i++){group[i]=-1;prev[i]=-1;next[i]=-1;count[i]=bad[i]=0;first[i]=last[i]=-1;}
 int r=-1,e=n;for(int i=n-1;i>=0;i--){if(f[i*8+5])e=i;end[i]=e;}for(int i=0;i<n;i++){if(f[8*i+4])r=i;ret[i]=r;}
 for(int i=0;i<n;i++){
  r=ret[i];if(r<0||i<=r||i>=end[r]||end[r]>=n)continue;
  int c=(int)f[8*i+(extended?1:0)],p=parent[i]>r?parent[i]:r,lit=f[8*i+6]!=0,prec=(int)f[8*i+7];
  if(extended&&p!=r&&f[8*p+1]!=2)continue;
  if(!extended){if(!(lit||prec>=4||c==2||c==-2))bad[r]=1;if(c==2&&(match[i]<0||match[i]>=end[r]))bad[r]=1;if(c==-2&&(match[i]<0||match[i]<=r))bad[r]=1;if(c==-2)continue;}
  else if(c<0)continue;
  int before=last[p],suffix=0,atom=lit||c==2,op=prec>=4;
  if(extended){int pc=before>=0?(int)f[8*before+1]:0;int pa=before>=0&&(f[8*before+6]||pc==2||pc==3);suffix=(c==2||c==3)&&pa;atom=lit||(c==2&&!types[i+1]);op=prec>=4&&prec<=13&&c==0;if(!(atom||op||suffix)||(c>0&&(match[i]<=i||match[i]>=end[r]))||(suffix&&c==2&&types[i+1]))bad[p]=1;last[p]=i;if(suffix)continue;}
  group[i]=p;if(count[p]%2? !op:!atom)bad[extended?p:r]=1;
  int lastkeep=first[p];if(lastkeep>=0){while(next[lastkeep]>=0)lastkeep=next[lastkeep];next[lastkeep]=i;prev[i]=lastkeep;}else first[p]=i;
  count[p]++;if(!extended)last[p]=i;
 }
 if(!extended){for(int i=0;i<n;i++)if(group[i]>=0){r=ret[i];int p=group[i];if(!(count[p]%2)||(p!=r&&count[p]<3)||(f[8*i]==2&&count[i]<3))bad[r]=1;}}
 for(int i=0;i<n;i++){int p=group[i];if(p<0||count[p]<3||!(count[p]%2)||bad[extended?p:ret[i]])continue;int c=(int)f[8*i+(extended?1:0)];if(!(f[8*i+6]||(c==2&&(!extended||!types[i+1]))))continue;
  /* For each operand count record-low precedence operators strictly above floor. */
  if(prev[i]>=0&&f[8*prev[i]+7]<4)continue;
  int floor=prev[i]>=0?(int)f[8*prev[i]+7]:0,minimum=99,value=0;for(int j=next[i];j>=0;j=next[j]){int v=(int)f[8*j+7];if(v>=4&&(!extended||v<=13)){if(v<=minimum&&v>floor)value++;if(v<minimum)minimum=v;}}
  if(!extended||out[i]<0)out[i]=value;
 }
}
int ncc_bounds(const int64_t *f,const unsigned char *types,int n,int unsafe,int extension,int64_t *counts,int64_t *spine){
 if(n<0||n>4095)return -1;int t=n+1;int *mem=calloc((size_t)t*12,sizeof(int));if(!mem)return -1;
 int *mt=mem,*par=mt+t,*stack=par+t,*ret=stack+t,*end=ret+t,*grp=end+t,*prev=grp+t,*next=prev+t,*cnt=next+t,*bad=cnt+t,*first=bad+t,*last=first+t;
 memset(counts,0,(size_t)t*9*sizeof(int64_t));for(int i=0;i<t;i++)spine[i]=-1;
 if(!delimit(f,n,1,mt,par,stack)){free(mem);return 0;}
 for(int i=n-1;i>=0;i--){int c=(int)f[8*i+1],op=(int)f[8*i+2];if(op<0||op>=9){free(mem);return -1;}if(c<0||f[8*i+3])continue;int j=c>0?mt[i]+1:i+1;for(int k=1;k<9;k++)counts[i*9+k]=counts[j*9+k]+(op==k);}
 if(!delimit(f,n,0,mt,par,stack)){free(mem);return 0;}
 expr(f,types,n,0,mt,par,ret,end,grp,prev,next,cnt,bad,first,last,spine);
 if(extension&&!unsafe){delimit(f,n,1,mt,par,stack);expr(f,types,n,1,mt,par,ret,end,grp,prev,next,cnt,bad,first,last,spine);}
 free(mem);return 1;
}
