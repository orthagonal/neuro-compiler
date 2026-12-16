/* E37 structured_plan: discard unevaluated/assertion/enumerator subtrees;
 * preserve the original Plan's enum constant immediate and typed literal bits.
 * The prior expression tensors remain immutable. */
#include "legacy/e17_history/native_e2/device.h"
void ncc_e17ad_prepare(I N,const I*info,const I*rows,const I*extra,const I*en,const I*as,const I*sw,I*out_info,I*out_rows,I*semantic){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;int ignore=extra[4*o+3]||en[6*o+5]||as[2*o+1]||sw[18*o+15];for(I j=0;j<14;j++)out_info[14*o+j]=info[14*o+j];for(I j=0;j<8;j++)out_rows[8*o+j]=rows[8*o+j];if(ignore){out_info[14*o]=0;out_rows[8*o]=0;}if(en[6*o+3])out_rows[8*o+6]=en[6*o+4];semantic[3*o]=ignore;semantic[3*o+1]=en[6*o]||en[6*o+1]||as[2*o];semantic[3*o+2]=en[6*o+3];}
void ncc_e17ad_status(const I*decimal,const I*strings,const I*fp,const I*sw,const I*ro,U*status){I b=batch_id();if(lane_id()==0)status[b]=decimal[b]&&strings[b]&&fp[b]&&sw[b]&&ro[b]?0:1;}
