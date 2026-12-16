#include "legacy/e17_history/native_e2/device.h"
/* Copy a complete bounded tensor without reading rejected source bytes.
 * One lane copies up to eight adjacent bytes; no inter-lane writes. */
void ncc_e17aw_gate_copy(I bytes,const U*status,const unsigned char*src,unsigned char*dst){
 I j=lane_id()*8;if(j>=bytes)return;
 int reject=*status!=0;
 for(I k=j;k<bytes&&k<j+8;k++)dst[k]=reject?0:src[k];
}
