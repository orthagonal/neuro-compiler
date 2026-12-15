#include "legacy/e17_history/native_e2/device.h"
/* E37 ResidentSSA acceptance with native producer status words. Rejected
 * native Plan/SSA may leave output tensors uninitialized: never inspect them. */
void ncc_e17au_status(I C,I K,I E,I P,I G,I A,I F,
 const I*n,const I*nl,const I*nb,const I*ne,const I*np,const I*ng,const I*nu,const I*nf,
 const U*plan,const U*ssa,const unsigned char*accepted,U*out){
 I j=lane_id();U bits=0;if(*plan||*ssa){if(!j)ncc_ptx_atomic_or_u32(out,(*plan?1u:0u)|(*ssa?2u:0u));return;}
 if(j<A&&j<*nu&&accepted[j]!=1)bits|=4u;
 if(!j){if(*n<0||*n>C||*nl<0||*nl>C||*nb<0||*nb>K||*ne<0||*ne>E||*np<0||*np>P||*ng<0||*ng>G||*nu<0||*nu>A||*nf<0||*nf>F||*nl>*n||*ne!=*n-*nl)bits|=8u;}
 if(bits)ncc_ptx_atomic_or_u32(out,bits);
}
/* Freeze six logical Plan counts for the finalizer, never consume rejected
 * Plan data. The original borrowed count tensors remain untouched. */
void ncc_e17au_gate(const U*status,const I*counts,I*safe){I j=lane_id();if(j<6)safe[j]=*status?0:counts[j];}
