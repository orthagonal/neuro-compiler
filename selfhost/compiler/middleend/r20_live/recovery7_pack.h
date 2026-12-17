#ifndef NCC_R20_RECOVERY7_PACK_H
#define NCC_R20_RECOVERY7_PACK_H
#include "legacy/e17_history/native_e2/pipeline.h"
#ifdef __CUDACC__
#define R7_HD __host__ __device__
#else
#define R7_HD
#endif
/* Stable ranks are assigned to all exact model-certified candidates, as in
 * the frozen chooser. Only workspace allocation changes. Every candidate
 * still has to pass the original overlap and final MIR certificates. */
static R7_HD E2I r7_region_flag(E2I j,E2I n,const E2I*cand){return j<n&&cand[26*j]>=0;}
static R7_HD E2I r7_free_flag(E2I j,E2I C,const E2I*tab){E2I v=C+j,V=3*C;return !tab[v]&&!tab[2*V+v]&&!tab[4*V+v]&&!tab[5*V+v];}
static R7_HD int r7_region_choose_lane(E2I j,E2I O,E2I n,const E2I*cand,const E2I*rank,const E2I*freeid,E2I freecount,unsigned bad,E2I*map,E2I*keep){
 E2I*m=map+21*j;m[0]=-1;keep[j]=j<n;
 if(bad||n<0||n>O||j>=n||cand[26*j]<0)return 0;
 const E2I*q=cand+26*j;E2I L=q[1],r=rank[j]-1;
 if(L<1||L>20||L>n-j||r<0||r>=freecount/20)return 0;
 E2I lo=j>19?j-19:0,hi=j+L;
 for(E2I k=lo;k<hi;k++)if(k!=j&&cand[26*k]>=0&&k+cand[26*k+1]>j)return 0;
 for(int k=0;k<20;k++)m[k+1]=freeid[20*r+k];m[0]=r;return 1;
}
/* R13 exact metadata records are gathered without changing any query,
 * model feature, selector ID or certified target. Keep original F-index. */
static R7_HD E2I r7_r13_flag(E2I j,const E2I*meta){return meta[16*j]>=0&&meta[16*j]<4;}
static R7_HD void r7_r13_pack_lane(E2I j,const E2I*meta,const E2I*prefix,E2I*packed,E2I*ids){
 if(!r7_r13_flag(j,meta))return;E2I k=prefix[j]-1;ids[k]=j;for(int a=0;a<16;a++)packed[16*k+a]=meta[16*j+a];
}
#undef R7_HD
#ifdef __cplusplus
extern "C" {
#endif
int r20_region_choose(const E2Runtime*,E2I,E2I,const E2I*,const E2I*,const E2I*,const unsigned*,E2I*,E2I*,E2I*);
int r20_r13_pack(const E2Runtime*,E2I,const E2I*,E2I*,E2I*,E2I*);
int r20_r13_unmap(const E2Runtime*,E2I,const E2I*,const E2I*,E2I*);
#ifdef __cplusplus
}
#endif
#endif
