#include <stdio.h>
#include <stdlib.h>
#include "compiler/backend/coff_pe/preprocess_expand_expand_impl/preprocess.c"
unsigned ncc_ptx_ctaid_x(void){return 0;} unsigned ncc_ptx_ctaid_y(void){return 0;}
unsigned ncc_ptx_ntid_x(void){return 1;} unsigned ncc_ptx_tid_x(void){return 0;}
unsigned ncc_ptx_atomic_or_u32(unsigned*s,unsigned v){unsigned a=*s;*s|=v;return a;}
static void dump(PW*w,PT*t,int n){for(int i=0;i<n;i++)printf("[%.*s] ",(int)t[i].len,w->bytes+t[i].pos);puts("");}
int main(void){
 const B s[]="(!defined HAVE_RPC_XDR_H && !defined DOXYGEN)";
 PW*w=calloc(1,sizeof(PW)); I rows[8]={0}; init(w,s,sizeof(s)-1);
 PT*t=w->frame[0].seq; int n=lex(w,0,sizeof(s)-1,t);
 printf("lex %d: ",n);dump(w,t,n);
 for(int i=0;i<n;i++)if(eq(w,t[i],"defined")){int k=i+1,par=k<n&&eq(w,t[k],"(");if(par)k++;int b=defined(w->bytes,rows,0,t[k].pos,t[k].len,0);k++;if(par)k++;I a=w->used;byte(w,(B)('0'+b));t[i]=(PT){(unsigned)a,1,0,0};for(int l=k;l<n;l++)t[i+1+l-k]=t[l];n-=k-i-1;}
 printf("defined %d: ",n);dump(w,t,n);
 n=expand(w,rows,0,0,0,n); printf("expand %d: ",n);dump(w,t,n);
 for(int i=0;i<n;i++)if(alpha(w->bytes[t[i].pos])){I a=w->used;byte(w,'0');t[i]=(PT){(unsigned)a,1,0,0};}
 printf("zero %d: ",n);dump(w,t,n);
 printf("value=%d\n",condition(w,s,sizeof(s)-1,rows,0,0,sizeof(s)-1,0));return 0;
}
