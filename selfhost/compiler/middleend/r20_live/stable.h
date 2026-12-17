#ifndef NCC_R20_LIVE_STABLE_H
#define NCC_R20_LIVE_STABLE_H
/* Include after qualified scalar kernels. Stable row IDs, blocks, edges and
   PHI prefix: the original call ID becomes the scalar result. Only new event
   rows are appended; the caller's execution order is updated by r20_write. */
R20_FN int r20_stable_capacity(E2SSA s,const R20IPlan *p,const B *active,const I *rep){
 if(p->call<0)return 0;
 I n=s.counts[0],ne=s.counts[3];
 return n>=1&&n<=s.C&&ne>=0&&ne<=s.E&&p->call<n&&active[p->call]&&rep[p->call]==p->call&&p->n>=0&&p->n<=R20I_EXTRA&&p->n<=s.C-n&&p->n<=s.E-ne;
}
R20_FN void r20_stable_meta(E2SSA s,const R20IPlan *p,B *active,I *rep,I row){
 if(p->call<0)return;
 I n=s.counts[0];if(row>=n&&row<n+p->n){active[row]=1;rep[row]=row;}
}
#endif
