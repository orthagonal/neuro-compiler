#ifndef E2_DEVICE_H
#define E2_DEVICE_H
typedef long long I;typedef unsigned int U;
#ifndef NCC_CUDA_BRIDGE
unsigned ncc_ptx_ctaid_x(void);unsigned ncc_ptx_ctaid_y(void);unsigned ncc_ptx_ntid_x(void);unsigned ncc_ptx_tid_x(void);
unsigned ncc_ptx_atomic_or_u32(unsigned*,unsigned);
unsigned long long ncc_ptx_atomic_or_u64(unsigned long long*,unsigned long long);
unsigned long long ncc_ptx_atomic_cas_u64(unsigned long long*,unsigned long long,unsigned long long);
unsigned long long ncc_ptx_atomic_add_u64(unsigned long long*,unsigned long long);
unsigned long long ncc_ptx_atomic_exch_u64(unsigned long long*,unsigned long long);
#endif
#define lane_id() ((I)ncc_ptx_ctaid_x()*ncc_ptx_ntid_x()+ncc_ptx_tid_x())
#define batch_id() ((I)ncc_ptx_ctaid_y())
#define imin(a,b) ((a)<(b)?(a):(b))
#define imax(a,b) ((a)>(b)?(a):(b))
#endif
