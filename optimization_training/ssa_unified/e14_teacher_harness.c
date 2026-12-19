/* Host-only replay of the frozen E14 CFG matcher for offline qualification. */
#include <stdint.h>
static unsigned ncc_test_lane;
unsigned ncc_ptx_ctaid_x(void) { return ncc_test_lane; }
unsigned ncc_ptx_ctaid_y(void) { return 0; }
unsigned ncc_ptx_ntid_x(void) { return 1; }
unsigned ncc_ptx_tid_x(void) { return 0; }
unsigned ncc_ptx_atomic_or_u32(unsigned *p, unsigned x) { unsigned old=*p; *p|=x; return old; }
unsigned long long ncc_ptx_atomic_or_u64(unsigned long long *p, unsigned long long x) { unsigned long long old=*p; *p|=x; return old; }
unsigned long long ncc_ptx_atomic_cas_u64(unsigned long long *p, unsigned long long a, unsigned long long b) { unsigned long long old=*p; if(old==a)*p=b; return old; }
unsigned long long ncc_ptx_atomic_add_u64(unsigned long long *p, unsigned long long x) { unsigned long long old=*p; *p+=x; return old; }
unsigned long long ncc_ptx_atomic_exch_u64(unsigned long long *p, unsigned long long x) { unsigned long long old=*p; *p=x; return old; }
#include "../../selfhost/compiler/middleend/control_flow/cfg.c"
void ncc_test_set_lane(unsigned lane) { ncc_test_lane=lane; }
void ncc_test_e14_match(I N,I entry,const I*a,const I*s,const I*block,const I*row,const I*phi,const I*bank,const U*bad,I*ids) {
    for (I b=0;b<N;b++) { ncc_test_lane=(unsigned)b; ncc_e14_match(N,entry,a,s,block,row,phi,bank,bad,ids); }
}
