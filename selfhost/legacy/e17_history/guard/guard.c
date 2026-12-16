/* Composition boundary for R19 SSA-based regions and R11 MIR deletions.
 * The original region compiler retains all SSA identities. Conservatively
 * reserve functions with a nonempty generated region until a finer-grained
 * identity transaction is available. No host reads or new optimization rules. */
#include "legacy/e17_history/native_e2/device.h"
void ncc_bf_region_guard(I F,I Q,const I *reason,const I *meta,const I *length,I *guard){
 I f=lane_id();if(f>=F)return;I protected=0;
 for(I q=0;q<Q;q++)if(reason[q]==1&&length[q]>0){I owner=meta[q*7+1];if(owner<0||owner>=F||owner==f){protected=1;break;}}
 guard[f]=protected;
}
void ncc_bf_defuse_guard(I O,I F,const I*count,const I*h,const I*guard,I*cert,I*bind,I*stats){
 I b=batch_id(),j=lane_id();if(j>=O||j>=count[b])return;
 I f=h[(b*O+j)*16+5];if(f>=0&&f<F&&!guard[b*F+f])return;
 I s=b*O+j,had=0;for(int k=0;k<6;k++){had|=cert[s*6+k]!=0;cert[s*6+k]=0;bind[s*6+k]=-1;}
 if(had)ncc_ptx_atomic_add_u64((unsigned long long*)stats+1,~0ull);
}
