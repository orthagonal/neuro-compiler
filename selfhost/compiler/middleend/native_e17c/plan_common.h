#ifndef NCC_E17C_PLAN_COMMON
#define NCC_E17C_PLAN_COMMON
/* Literal E37 scalar_plan.lower_scalar_plan(structured=False) subset.
 * Per-node masks, stable compaction, pointer jumping, fixed event slots.
 * Unsupported programs publish zero logical counts, never a CPU Plan. */
#include "legacy/e17_history/native_e2/device.h"
#define BIT(n) (1LL<<(n))
#define HAS(f,n) (((f)&BIT(n))!=0)
static int ncc_dev_e17c_pscalar(I t){return t>=2&&t<=11;}
static I ncc_dev_e17c_ppromote(I t){return t>=2&&t<6?6:t;}
static void ncc_dev_e17c_add(I*p,I v){ncc_ptx_atomic_add_u64((unsigned long long*)p,(unsigned long long)v);}
static void ncc_dev_e17c_max(I*p,I v){unsigned long long a=*(unsigned long long*)p;while((I)a<v){unsigned long long z=ncc_ptx_atomic_cas_u64((unsigned long long*)p,a,(unsigned long long)v);if(z==a)return;a=z;}}
/* flags fn,param,var,read,lhs,refok,assign,binary,lit,unary,cast,paren,comma,
 * init,ret,lc,rc,up,unemit,ec,ac,ic,tc. */
static void ncc_dev_e17c_slot(I*p,I op,I t,I a,I c,I imm,I v){p[0]=op;p[1]=t;p[2]=a;p[3]=c;p[4]=imm;p[5]=v;}

#endif
