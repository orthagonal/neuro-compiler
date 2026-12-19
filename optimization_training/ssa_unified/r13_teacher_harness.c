/* Host-only read-only harness for the frozen R13 source admission kernel. */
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
#include "../../selfhost/compiler/middleend/memory_cfg_placement_alternative/memory_cfg.c"
void ncc_test_set_lane(unsigned lane) { ncc_test_lane=lane; }
