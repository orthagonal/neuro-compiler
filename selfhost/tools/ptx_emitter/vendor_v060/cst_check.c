#include "beam_native.h"
#define NCC_BEAM_CONSTANTS_ONLY
#include "beam_tables.h"
/* Independent replay, not a parser. Grammar.bin is little endian and
 * exported DFA indices fit int32. Read the low four bytes without aliasing,
 * unaligned access or an address-taken automatic temporary. */
static int load_i(const unsigned char *g,int offset,int index){
 int p=offset+index*8;
 unsigned int x=g[p];
 x=x+256U*g[p+1];
 x=x+65536U*g[p+2];
 x=x+16777216U*g[p+3];
 return (int)x;
}
static int step(const unsigned char *g,int state,int symbol){return load_i(g,BO_transition,state*BW+symbol);}
static int consume(const unsigned char *g,const int64_t *lex,int state,int begin,int end){
 for(int i=begin;i<end;i++){
  if(lex[i]<BG||lex[i]>=BW)return -1;
  state=step(g,state,(int)lex[i]);
  if(state<0)return -1;
 }
 return state;
}
static int check_root(const unsigned char *g,const int64_t *lex,int len,const int64_t *r,int n){
 if(!g||!lex||!r||len<1||n<1)return 0;
 if(r[0]!=BR||r[1]!=0||r[2]!=len||r[3]!=-1||r[4]!=0)return 0;
 return 1;
}
static int check_row(const int64_t *v,int len,int i){
 if(v[0]<2||v[0]>=BG)return 0;
 if(v[1]<0||v[2]<v[1]||v[2]>len)return 0;
 if(v[3]>=i||v[3]<-1||v[4]<0)return 0;
 return 1;
}
static int finish_frame(const unsigned char *g,const int64_t *lex,int state,int cursor,int end){
 int s=consume(g,lex,state,cursor,end);
 if(s<0)return 0;
 return g[BO_accept+s]!=0;
}
int ncc_cst_check(const unsigned char *g,const int64_t *lex,int len,const int64_t *r,int n){
 int stack[128];int state[128];int cursor[128];int end[128];int ordinal[128];int d=0;
 if(!check_root(g,lex,len,r,n))return -1;
 for(int i=0;i<n;i++){
  const int64_t *v=r+i*5;
  if(!check_row(v,len,i))return -1;
  int a=(int)v[0];int b=(int)v[1];int e=(int)v[2];int p=(int)v[3];
  while(d&&stack[d-1]!=p){
   int k=d-1;
   if(!finish_frame(g,lex,state[k],cursor[k],end[k]))return -2;
   d=d-1;
  }
  if(i){
   if(!d)return -3;
   int k=d-1;
   if(b<cursor[k]||e>end[k])return -3;
   if(v[4]!=ordinal[k])return -3;
   ordinal[k]=ordinal[k]+1;
   int s=consume(g,lex,state[k],cursor[k],b);
   if(s<0)return -2;
   s=step(g,s,a);
   if(s<0)return -2;
   state[k]=s;cursor[k]=e;
  }
  if(d>=128)return -4;
  stack[d]=i;state[d]=load_i(g,BO_initial,a);cursor[d]=b;end[d]=e;ordinal[d]=0;d=d+1;
 }
 while(d){
  d=d-1;
  if(!finish_frame(g,lex,state[d],cursor[d],end[d]))return -2;
 }
 return 0;
}
