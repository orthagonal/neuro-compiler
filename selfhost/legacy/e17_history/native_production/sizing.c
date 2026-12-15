/* Device-only bounds for the existing exact-function-count SSA packet.
 * Each lane contributes one block's local cells or one edge's maximum
 * possible phi cells. The result is allocation metadata, not an SSA rewrite. */
#include "legacy/e17_history/native_e2/device.h"
void ncc_prod_sizing(I K,I F,I V,I G,const I *blocks,const I *vp,const I *edges,I *out){
 I i=lane_id();
 if(i<K){I f=blocks[4*i];if(f<0||f>=F){ncc_ptx_atomic_add_u64((unsigned long long*)(out+2),1);return;}I a=vp[f],b=vp[f+1];if(a<0||b<=a||b>V){ncc_ptx_atomic_add_u64((unsigned long long*)(out+2),1);return;}ncc_ptx_atomic_add_u64((unsigned long long*)out,(unsigned long long)(b-a));}
 if(i<G){I z=edges[2*i+1];if(z<0||z>=K){ncc_ptx_atomic_add_u64((unsigned long long*)(out+2),1);return;}I f=blocks[4*z];if(f<0||f>=F){ncc_ptx_atomic_add_u64((unsigned long long*)(out+2),1);return;}I a=vp[f],b=vp[f+1];if(a<0||b<=a||b>V){ncc_ptx_atomic_add_u64((unsigned long long*)(out+2),1);return;}ncc_ptx_atomic_add_u64((unsigned long long*)(out+1),(unsigned long long)(b-a));}
}
