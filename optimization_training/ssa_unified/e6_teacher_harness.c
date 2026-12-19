/* Host-only replay of native E6 SSA candidate and legality predicates. */
#include <stdint.h>
static unsigned ncc_test_lane;
unsigned ncc_ptx_ctaid_x(void){return ncc_test_lane;}
unsigned ncc_ptx_ctaid_y(void){return 0;}
unsigned ncc_ptx_ntid_x(void){return 1;}
unsigned ncc_ptx_tid_x(void){return 0;}
unsigned ncc_ptx_atomic_or_u32(unsigned*p,unsigned x){unsigned o=*p;*p|=x;return o;}
unsigned long long ncc_ptx_atomic_or_u64(unsigned long long*p,unsigned long long x){unsigned long long o=*p;*p|=x;return o;}
unsigned long long ncc_ptx_atomic_cas_u64(unsigned long long*p,unsigned long long a,unsigned long long b){unsigned long long o=*p;if(o==a)*p=b;return o;}
unsigned long long ncc_ptx_atomic_add_u64(unsigned long long*p,unsigned long long x){unsigned long long o=*p;*p+=x;return o;}
unsigned long long ncc_ptx_atomic_exch_u64(unsigned long long*p,unsigned long long x){unsigned long long o=*p;*p=x;return o;}
#include "../../selfhost/compiler/middleend/ssa_mir/ssa.c"
void ncc_test_e6_collect(I C,I E,I P,const I*counts,const I*rows,const I*args,const I*mem,const I*call,
    const I*order,const I*phi,const B*live,const U*status,B*candidate,B*legal,float*features,I*producer,I*value,I*dest){
    I rank[4096],protect[4096];B pure[4096];
    for(I i=0;i<C;i++){rank[i]=E;protect[i]=0;}
    I n=C;if(E>n)n=E;if(P>n)n=P;
    for(I i=0;i<n;i++){ncc_test_lane=(unsigned)i;ncc_e6_ssa_context(C,E,P,counts,order,phi,mem,live,rank,protect);}
    for(I i=0;i<C;i++){ncc_test_lane=(unsigned)i;ncc_e6_ssa_pure(C,counts,rows,args,mem,call,live,pure);}
    for(I i=0;i<C;i++){ncc_test_lane=(unsigned)i;ncc_e6_ssa_collect(C,E,counts,rows,args,mem,call,live,status,rank,pure,candidate,legal,features,producer,value,dest);}
}
