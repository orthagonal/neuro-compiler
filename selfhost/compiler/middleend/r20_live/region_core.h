#ifndef NCC_R20_REGION_CORE_H
#define NCC_R20_REGION_CORE_H
#include "region_compose.h"
#ifdef __CUDACC__
#define R20_R_HD __host__ __device__
#else
#define R20_R_HD
#endif
/* Pure legality prefilter: every admitted candidate must still pass the
 * original E12 machine proof. The original bank chooses the rewrite. */
static R20_R_HD E2I r20_region_flag(E2I q,const RegionalCandidates&c){
 return c.reason[q]==1 && c.meta[q*7+6]==0 && c.meta[q*7+3]>0 && c.meta[q*7+3]==c.meta[q*7+5];
}
/* Compare exact MIR bundles in their stable SSA-row order. Return function
 * number if changed, -1 if unchanged, -2 if the map is malformed. */
static R20_R_HD E2I r20_region_difference(E2I j,const E2SSA&s,const E2Result&m,const E2I*old_n,const E2I*old_order,const E2I*old_ro,const E2I*old_h,const E2I*old_o){
 E2I n0=*old_n,n1=*m.count,ct=s.counts[0];
 if(*s.producer||*m.mir_status||ct<0||ct>s.C||n0<0||n0>m.O||n1<0||n1>m.O||old_ro[0]!=0||m.row_offsets[0]!=0||old_ro[s.C]!=n0||m.row_offsets[s.C]!=n1)return -2;
 E2I id=m.row_order[j],a=old_ro[j],b=old_ro[j+1],c=m.row_offsets[j],d=m.row_offsets[j+1];
 if(id<0||id>=s.C||old_order[j]!=id||a<0||b<a||b>n0||c<0||d<c||d>n1)return -2;
 if(a==b&&c==d)return -1;
 if(id>=ct||!s.live[id])return -2;
 E2I fn=s.rows[7*id+3];if(fn<0||fn>=s.F)return -2;
 if(b-a!=d-c)return fn;
 for(E2I k=0;k<b-a;k++){
  for(int l=0;l<16;l++)if(old_h[(a+k)*16+l]!=m.headers[(c+k)*16+l])return fn;
  for(int l=0;l<14;l++)if(old_o[(a+k)*14+l]!=m.operands[(c+k)*14+l])return fn;
 }
 return -1;
}
static R20_R_HD bool r20_region_blocked(E2I q,E2I F,const E2I*meta,const unsigned*changed,const unsigned*bad){E2I fn=meta[7*q+1];return *bad||fn<0||fn>=F||changed[fn]!=0;}
/* Additional cross-pass certificate for the exact fixed-loop bindings.
 * A later SSA transformation must not introduce a hidden second use. */
static R20_R_HD bool r20_fixed_binding(const E2SSA&s,const E2I*b){
 E2I n=s.counts[0],np=s.counts[4],ad=b[0],ef=b[1],base=b[2];
 if(*s.producer||n<1||n>s.C||np<0||np>s.P||ad<0||ad>=n||ef<0||ef>=n||base<0||base>=n||!s.live[ad]||!s.live[ef]||!s.live[base])return false;
 if(s.rows[7*ad]!=44||s.rows[7*ad+5]!=b[3]||s.args[32*ad]!=base||s.rows[7*ef]!=(b[5]?37:38)||s.args[32*ef]!=ad||s.rows[7*ad+2]!=s.rows[7*ef+2]||s.rows[7*ad+3]!=s.rows[7*ef+3])return false;
 E2I uses=0;
 for(E2I j=0;j<n;j++)if(s.live[j]){for(int k=0;k<32;k++)if(s.args[32*j+k]==ad){if(j!=ef||k!=0)return false;uses++;}if(s.mem[j]==ad)return false;}
 for(E2I j=0;j<np;j++){E2I dest=s.phi[3*j];if(dest>=0&&dest<n&&s.live[dest]&&s.phi[3*j+2]==ad)return false;}
 return uses==1;
}
#undef R20_R_HD
#endif
