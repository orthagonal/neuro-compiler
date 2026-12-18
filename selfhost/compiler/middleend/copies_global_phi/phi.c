#include "compiler/shared/device_abi/device.h"
static void ncc_bo_r3_min(I *p,I v){unsigned long long old=*(unsigned long long*)p;while((I)old>v){unsigned long long seen=ncc_ptx_atomic_cas_u64((unsigned long long*)p,old,(unsigned long long)v);if(seen==old)return;old=seen;}}
static void ncc_bo_r3_max(I *p,I v){unsigned long long old=*(unsigned long long*)p;while((I)old<v){unsigned long long seen=ncc_ptx_atomic_cas_u64((unsigned long long*)p,old,(unsigned long long)v);if(seen==old)return;old=seen;}}
/* Round-3 scalar-phi simplification. This is the device translation of
 * windows_target.round3_ssa.simplify: propagate the external definition
 * interval through the scalar-phi graph, then accept only singleton roots at
 * a fixed point. */
void ncc_bo_r3_init(I C,const I*c,const I*r,const unsigned char*live,unsigned char*candidate,I*lo,I*hi){I j=lane_id();if(j>=C)return;I n=c[0],is=j<n&&live[j]&&r[7*j]==6&&r[7*j+1]!=1;candidate[j]=(unsigned char)is;lo[j]=is?C:j;hi[j]=is?-1:j;}
void ncc_bo_r3_prop(I P,const I*c,const I*phi,const unsigned char*candidate,const I*lo,const I*hi){I j=lane_id();if(j>=P||j>=c[4])return;I d=phi[3*j],s=phi[3*j+2],n=c[0];if(d<0||d>=n||s<0||s>=n||!candidate[d])return;ncc_bo_r3_min((I*)lo+d,lo[s]);ncc_bo_r3_max((I*)hi+d,hi[s]);}
void ncc_bo_r3_check(I C,I P,const I*c,const I*phi,const unsigned char*candidate,const I*lo,const I*hi,U*bad){I j=lane_id();if(j)return;I n=c[0],p=c[4];for(I k=0;k<p&&k<P;k++){I d=phi[3*k],s=phi[3*k+2];if(d<0||d>=n||s<0||s>=n){*bad=1;continue;}if(candidate[d]&&!((lo[d]<=lo[s])&&(hi[d]>=hi[s]))) *bad=1;}for(I k=0;k<n&&k<C;k++)if(candidate[k]&&hi[k]<0)*bad=1;}
void ncc_bo_r3_rep(I C,const I*c,const I*r,const unsigned char*live,const unsigned char*candidate,const I*lo,const I*hi,const U*bad,I*rep){I j=lane_id();if(j>=C)return;I n=c[0],q=lo[j];int use=j<n&&candidate[j]&&!*bad&&lo[j]==hi[j]&&q>=0&&q<n&&live[q]&&r[7*q]!=6&&r[7*q+1]==r[7*j+1]&&r[7*q+3]==r[7*j+3]&&r[7*q+2]!=r[7*j+2];rep[j]=use?q:j;}
/* G2A identical-incoming scalar phi elimination. One lane per record/row;
 * no host-visible logical counts. Invalid input or cyclic chains decline. */
void ncc_bo_phi_validate(I C,I K,I G,I P,const I*c,const I*edges,const I*phi,const U*producer,U*bad){I j=lane_id();if(producer[0]||c[0]<0||c[0]>C||c[2]<0||c[2]>K||c[4]<0||c[4]>P||c[5]<0||c[5]>G){if(!j)ncc_ptx_atomic_or_u32(bad,1);return;}if(j<c[4]){I d=phi[3*j],p=phi[3*j+1],s=phi[3*j+2];if(d<0||d>=c[0]||s<0||s>=c[0]||p<0||p>=c[2])ncc_ptx_atomic_or_u32(bad,2);}if(j<c[5]){I a=edges[2*j],b=edges[2*j+1];if(a<0||a>=c[2]||b<0||b>=c[2])ncc_ptx_atomic_or_u32(bad,4);}}
void ncc_bo_phi_candidates(I C,I K,const I*c,const I*r,const I*edges,const I*phi,const unsigned char*live,const unsigned char*reach,const U*bad,I*rep){I j=lane_id();if(j>=C)return;rep[j]=j;if(*bad||j>=c[0]||!live[j]||r[7*j]!=6)return;I ty=r[7*j+1],b=r[7*j+2],fn=r[7*j+3];if(!((ty>=2&&ty<=9)||ty>=16)||b<0||b>=c[2]||!reach[b])return;I src=-1,n=0;for(I k=0;k<c[4];k++){if(phi[3*k]!=j)continue;I p=phi[3*k+1],v=phi[3*k+2];if(src<0)src=v;if(v!=src||!reach[p])return;for(I t=0;t<k;t++)if(phi[3*t]==j&&phi[3*t+1]==p)return;I found=0;for(I t=0;t<c[5];t++)found+=edges[2*t]==p&&edges[2*t+1]==b;if(found!=1)return;n++;}I pred=0;for(I t=0;t<c[5];t++)if(edges[2*t+1]==b&&reach[edges[2*t]])pred++;if(n<2||n!=pred||src<0||src==j||!live[src]||r[7*src+1]!=ty||r[7*src+3]!=fn||r[7*src+2]==b)return;rep[j]=src;}
void ncc_bo_phi_jump(I C,const I*in,I*out){I j=lane_id();if(j<C)out[j]=in[in[j]];}
void ncc_bo_phi_resolve(I C,const I*initial,const I*end,I*out){I j=lane_id();if(j<C){I x=end[j];out[j]=initial[x]==x?x:j;}}
void ncc_bo_phi_keep(I P,const I*c,const I*phi,const I*rep,const U*bad,I*keep){I j=lane_id();if(j<P)keep[j]=!*bad&&j<c[4]&&rep[phi[3*j]]==phi[3*j];}
static I remap(I C,const I*rep,I x){return x>=0&&x<C?rep[x]:x;}
void ncc_bo_phi_edit_rows(I C,const I*rep,I*args,I*mem,unsigned char*live,unsigned char*active,I*alias){I j=lane_id();if(j>=C)return;for(I k=0;k<32;k++)args[32*j+k]=remap(C,rep,args[32*j+k]);mem[j]=remap(C,rep,mem[j]);if(alias)alias[j]=remap(C,rep,alias[j]);if(rep[j]!=j){live[j]=0;active[j]=0;}}
void ncc_bo_phi_compact(I P,I C,const I*c,const I*phi,const I*rep,const I*keep,const I*prefix,const U*bad,I*out){I j=lane_id();if(j>=P)return;if(*bad||prefix[P-1]==c[4]){for(I k=0;k<3;k++)out[3*j+k]=phi[3*j+k];return;}I rank=prefix[j],n=prefix[P-1];I dst=keep[j]?rank-1:n+j-rank;for(I k=0;k<3;k++)out[3*dst+k]=keep[j]?(k==2?remap(C,rep,phi[3*j+k]):phi[3*j+k]):-1;}
void ncc_bo_phi_count(I P,const I*prefix,const U*bad,I*c){if(!lane_id()&&!*bad)c[4]=prefix[P-1];}
/* G2B: same vote count / inclusive interval exclusion / stable tie break.
 * Win64 6/7 are nonvolatile; SysV never adds them as cross-call homes. */
static I regnum(I k){return k==0?3:k==1?6:k==2?7:9+k;}
/* Exact round3_allocate.affinity transaction.  Each lane first selects the
 * minimum partner home offered by a valid phi endpoint, then the winner
 * kernel keeps the minimum virtual id for each function/register slot. */
void ncc_bo_affinity(I C,I V,I O,I F,I P,int win,const I*c,const I*rows,const unsigned char*live,const I*phi,const I*owner,const I*bank,const I*begin,const I*end,const I*home,const U*prod,const U*ms,const U*rs,I*choice,I*priority,I*total){I j=lane_id();if(j>=V)return;choice[j]=-1;priority[j]=0;if(prod[0]||ms[0]||rs[0]||j>=c[0]||home[j]!=-1||owner[j]<0||owner[j]>=F||begin[j]<0||end[j]<begin[j]||end[j]>=O)return;I cand=32;
 for(I k=0;k<c[4];k++){I d=phi[3*k],pred=phi[3*k+1],s=phi[3*k+2];if(d<0||s<0||pred<0||d>=c[0]||s>=c[0]||d>=C||s>=C||d==s||!live[d]||!live[s]||rows[7*d+2]<0||rows[7*d+1]==1||owner[d]<0||owner[d]>=F||owner[d]!=owner[s]||bank[d]!=bank[s])continue;I hd=home[d],hs=home[s];if(d==j&&hd<0&&hs>=0&&hs<cand)cand=hs;if(s==j&&hs<0&&hd>=0&&hd<cand)cand=hd;}
 if(cand>=32)return;for(I v=0;v<V;v++)if(v!=j&&owner[v]==owner[j]&&home[v]==cand&&begin[v]<=end[j]&&end[v]>=begin[j])return;choice[j]=cand;priority[j]=V-j;(void)win;(void)total;}
 void ncc_bo_affinity_vote(I V,I F,const I*choice,const I*priority,const I*owner,const I*total,I*winner){I j=lane_id();if(j>=V||choice[j]<0||owner[j]<0||owner[j]>=F)return;unsigned long long*p=(unsigned long long*)winner+owner[j]*32+choice[j],v=priority[j],old=ncc_ptx_atomic_cas_u64(p,0,0);while(old<v){unsigned long long prev=ncc_ptx_atomic_cas_u64(p,old,v);if(prev==old)break;old=prev;}(void)total;}
 void ncc_bo_affinity_commit(I V,I F,const I*choice,const I*priority,const I*owner,const I*winner,const I*total,I*home){I j=lane_id();if(j<V&&choice[j]>=0&&owner[j]>=0&&owner[j]<F&&winner[owner[j]*32+choice[j]]==priority[j])home[j]=choice[j];(void)total;}
