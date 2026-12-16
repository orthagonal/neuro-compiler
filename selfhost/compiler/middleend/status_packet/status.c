#include "legacy/e17_history/native_e2/device.h"
/* resident_ssa.describe: status = !plan_complete | !ssa_complete<<1 |
 * !all(logically accepted units)<<2 | !count_bounds<<3.
 * Separate fill launch initializes the reduction. All scalar values stay on
 * device. One lane per accepted unit; lane zero also checks the counts. */
void ncc_e17aq_status(I C,I K,I E,I P,I G,I A,I F,
 const I*n,const I*nl,const I*nb,const I*ne,const I*np,const I*ng,const I*nu,const I*nf,
 const unsigned char*pc,const unsigned char*sc,const unsigned char*accepted,U*out){
 I j=lane_id();U bits=0;
 if(j<A&&j<*nu&&accepted[j]!=1)bits|=4;
 if(!j){if(!*pc)bits|=1;if(!*sc)bits|=2;
 if(*n<0||*n>C||*nl<0||*nl>C||*nb<0||*nb>K||*ne<0||*ne>E||*np<0||*np>P||*ng<0||*ng>G||*nu<0||*nu>A||*nf<0||*nf>F||*nl>*n||*ne!=*n-*nl)bits|=8;}
 if(bits)ncc_ptx_atomic_or_u32(out,bits);
}
