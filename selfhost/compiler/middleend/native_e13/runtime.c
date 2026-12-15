#include "runtime.h"
#include <limits.h>
typedef E2I I;
#define RUN(n,g,b,...) do {void*args[]={__VA_ARGS__};int rc=t->launch(t->user,#n,(unsigned)(g),(unsigned)(b),args);if(rc)return rc;} while(0)
static int rt_ok(const E2Runtime*t){return t&&t->launch;}
int e13_substitute(const E2Runtime*t,I B,I N,I R,const I*x,const I*a,const I*d,const I*s,const I*def,const I*cert,I*y,I*live){
 if(!rt_ok(t)||B<1||B>65535||N<1||N>65536||R<1||R>256||!x||!a||!d||!s||!def||!cert||!y||!live||x==y||a==live)return 1;
 RUN(ncc_e13_substitute,N*R,B,&N,&R,&x,&a,&d,&s,&def,&cert,&y,&live);return 0;
}
int e13_schedule_gate(const E2Runtime*t,I B,I N,I R,const I*read,const I*write,const I*valid,const I*perm,I*inv,unsigned*bad,I*ok){
 if(!rt_ok(t)||B<1||B>65535||N<1||N>256||R<1||R>4096||!read||!write||!valid||!perm||!inv||!bad||!ok||perm==inv)return 1;
 RUN(ncc_e13_schedule_init,B,1,&B,&bad);RUN(ncc_e13_schedule_inverse,N,B,&N,&perm,&inv,&bad);RUN(ncc_e13_schedule_pairs,N*N,B,&N,&R,&read,&write,&valid,&inv,&bad);RUN(ncc_e13_schedule_finish,B,1,&B,&bad,&ok);return 0;
}
int e13_stack_gate(const E2Runtime*t,I B,I N,I O,const I*adj,const I*last,const I*need,const I*localbad,I*a,I*b,I*ra,I*rb,unsigned*bad,I*ok){
 if(!rt_ok(t)||B<1||B>4096||N<1||N>65536||O<1||O>4096||B*N*O>16000000||!adj||!last||!need||!localbad||!a||!b||!ra||!rb||!bad||!ok||a==b||ra==rb)return 1;
 I one=1;RUN(ncc_e13_stack_seed,B*N*O,1,&B,&N,&O,&a,&ra);
 for(I k=0;k<2*B+1;k++){RUN(ncc_e13_stack_round,B*N*O,1,&B,&N,&O,&adj,&last,&a,&ra,&b,&rb);I*p=a;a=b;b=p;p=ra;ra=rb;rb=p;}
 RUN(ncc_e13_schedule_init,1,1,&one,&bad);RUN(ncc_e13_stack_check,B*N,1,&B,&N,&O,&need,&a,&ra,&localbad,&bad);RUN(ncc_e13_schedule_finish,1,1,&one,&bad,&ok);return 0;
}
int e13_mlp(const E2Runtime*t,I R,I H,I C,const float*x,const float*w0,const float*b0,const float*w1,const float*b1,float*a,float*b,float*y){
 I D=192;if(!rt_ok(t)||R<1||R>65535||!((H==64&&C==1)||(H==96&&(C==6||C==18)))||!x||!w0||!b0||!w1||!b1||!a||!b||!y||a==b)return 1;
 RUN(ncc_e8_dense,H,R,&R,&D,&H,&x,&w0,&b0,&a);RUN(ncc_e13_relu,H,R,&R,&H,&a,&b);RUN(ncc_e8_dense,C,R,&R,&H,&C,&b,&w1,&b1,&y);return 0;
}
int e13_retrieve(const E2Runtime*t,I R,I C,I K,const float*x,const I*mask,float*masked,I*rawids,I*ids){
 if(!rt_ok(t)||R<1||R>65535||C<1||C>18||K<1||K>C||!x||!mask||!masked||!rawids||!ids||x==masked||ids==rawids)return 1;
 RUN(ncc_e8_top,C,R,&R,&C,&K,&x,&rawids);RUN(ncc_e13_mask,C,R,&R,&C,&x,&mask,&masked);RUN(ncc_e8_top,C,R,&R,&C,&K,&masked,&ids);return 0;
}
int e13_schedule_apply(const E2Runtime*t,I B,I N,I R,const I*rows,const I*perm,const I*ok,I*out){
 if(!rt_ok(t)||B<1||B>65535||N<1||N>256||R<1||R>4096||!rows||!perm||!ok||!out||rows==out)return 1;
 RUN(ncc_e13_schedule_apply,N*R,B,&N,&R,&rows,&perm,&ok,&out);return 0;
}
int e13_defuse_match(const E2Runtime*t,I B,I V,I Q,I K,const I*def,const I*pairs,const I*bank,I*id){
 if(!rt_ok(t)||B<1||B>65535||V<1||V>1000000||Q<1||Q>1000000||K!=5||!def||!pairs||!bank||!id)return 1;
 RUN(ncc_e13_defuse_match,Q,B,&V,&Q,&K,&def,&pairs,&bank,&id);return 0;
}
