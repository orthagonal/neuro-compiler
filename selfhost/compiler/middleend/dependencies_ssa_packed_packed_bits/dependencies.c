#include "legacy/e17_history/native_e2/device.h"
/* Reference popcount33, bulk SWAR; no variable-length warp walks. */
#include "packed_bits.h"
void ncc_e17as_masks(I N,const unsigned char*valid,I*masks,I*counts,U*status){I i=lane_id();if(i>=N)return;I bits=0;for(int j=0;j<33;j++){unsigned char v=valid[33*i+j];if(v>1)ncc_ptx_atomic_or_u32(status,1u);bits|=(I)(v==1)<<j;}masks[i]=bits;counts[i]=ncc_dev_e17as_pop(bits);}
void ncc_e17as_pack(I N,I D,I sentinel,const I*events,const I*dest,const I*masks,const I*prefix,I*src,I*dst,const U*status){I q=lane_id();if(q>=D)return;src[q]=dst[q]=sentinel;if(*status||q>=prefix[N])return;
 I lo=0,hi=N;while(lo<hi){I mid=lo+(hi-lo)/2;if(prefix[mid+1]<=q)lo=mid+1;else hi=mid;}if(lo>=N)return;
 I which=ncc_dev_e17as_select(masks[lo],q-prefix[lo]);
 if(which<33){src[q]=events[lo];dst[q]=dest[lo*33+which];}
}
