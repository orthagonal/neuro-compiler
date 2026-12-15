#include "legacy/e17_history/native_e2/device.h"
typedef unsigned long long W;
#define G 197
#define CS 5
#define OP 69
#define OUT 165
#include "multi_bdd.h"
/* One lane per independent graph pair; preserve ordered outputs. */
void ncc_k5_multi_proof(I B,const I*base,const I*candidate,I*proved,int*scratch){I b=lane_id();if(b>=B)return;proved[b]=ncc_dev_bp_bdd(base+b*G,candidate+b*G,scratch+b*BP_BDD_WORDS);}
#ifdef NCC_K5_CPU_QUALIFICATION
int k5_check(const I*g,const I*h,int*scratch){return ncc_dev_bp_bdd(g,h,scratch);}
int k5_scratch_words(void){return BP_BDD_WORDS;}
static unsigned sim_lane;
void k5_set_lane(unsigned x){sim_lane=x;}
unsigned ncc_ptx_ctaid_x(void){return sim_lane;}unsigned ncc_ptx_ctaid_y(void){return 0;}unsigned ncc_ptx_ntid_x(void){return 1;}unsigned ncc_ptx_tid_x(void){return 0;}
#endif
void ncc_k5_pair_proof(I B,I C,const I*base,const I*valid,const I*candidate,const I*ok,I*proved,int*scratch){I b=batch_id(),j=lane_id();if(b>=B||j>=C)return;I q=b*C+j;proved[q]=valid[b]&&ok[q]&&ncc_dev_bp_bdd(base+b*G,candidate+q*G,scratch+q*BP_BDD_WORDS);}
