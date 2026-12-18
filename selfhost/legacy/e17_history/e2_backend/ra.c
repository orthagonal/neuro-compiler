#include "compiler/shared/device_abi/device.h"
static void ncc_dev_e2_ra_min64(I*p,I x){unsigned long long old=(unsigned long long)*p;while(old>(unsigned long long)x){unsigned long long prev=ncc_ptx_atomic_cas_u64((unsigned long long*)p,old,(unsigned long long)x);if(prev==old)return;old=prev;}}
static void ncc_dev_e2_ra_max64(I*p,I x){unsigned long long old=(unsigned long long)*p;while(old<(unsigned long long)x){unsigned long long prev=ncc_ptx_atomic_cas_u64((unsigned long long*)p,old,(unsigned long long)x);if(prev==old)return;old=prev;}}
static void ncc_dev_e2_ra_bit(U*p,I v){ncc_ptx_atomic_or_u32(p+v/32,1u<<(v%32));}
static int ncc_dev_e2_ra_reject(I b,const U*p,const U*m,const U*s){return p[b]||m[b]||s[b];}

void ncc_e2_ra_definitions(I O,I V,I K,I F,const I*count,const I*h,const U*prod,const U*mir,U*status,I*begin,I*end,I*owner,I*block,I*bank,I*width,I*first,I*last,I*object_size,I*object_owner){
 I b=batch_id(),j=lane_id();if(j>=O||prod[b]||mir[b])return;
 I n=count[b];if(n<0||n>O){if(!j)ncc_ptx_atomic_or_u32(status+b,1u);return;}if(j>=n)return;
 const I*z=h+(b*O+j)*16;I v=z[11],k=z[4],f=z[5];
 if(k<0||k>=K||f<0||f>=F||v< -1||v>=V){ncc_ptx_atomic_or_u32(status+b,2u);return;}
 if(v>=0){I q=b*V+v;ncc_dev_e2_ra_min64(begin+q,j);ncc_dev_e2_ra_max64(end+q,j);owner[q]=f;block[q]=k;bank[q]=(z[6]==10||z[6]==11)?1:0;width[q]=z[1];}
 ncc_dev_e2_ra_min64(first+b*K+k,j);ncc_dev_e2_ra_max64(last+b*K+k,j);
 // Frame-object operands are decoded in a separate kernel below.
}
void ncc_e2_ra_uses(I C,I O,I V,I K,I W,const I*count,const I*h,const I*ops,const I*args,const I*defpos,const I*defblock,const U*prod,const U*mir,const U*status,I*begin,I*end,U*use,U*defs,I*object_size,I*object_owner,U*errors){
 I b=batch_id(),j=(lane_id())/32;int lane=lane_id()&31;
 if(j>=O||ncc_dev_e2_ra_reject(b,prod,mir,status)||j>=count[b])return;
 const I*z=h+(b*O+j)*16;const I*a=ops+(b*O+j)*14;I k=z[4],d=z[11];
 if(lane==0&&d>=0)ncc_dev_e2_ra_bit(defs+(b*K+k)*W,d);
 I v=-1;if(lane<7&&a[2*lane]==1&&!(lane==0&&a[1]==d&&d>=0))v=a[2*lane+1];
 if(v>=0){if(v>=V||defpos[b*V+v]==0x7fffffffffffffffLL){ncc_ptx_atomic_or_u32(errors+b,2u);return;}
  ncc_dev_e2_ra_min64(begin+b*V+v,j);ncc_dev_e2_ra_max64(end+b*V+v,j);if(defblock[b*V+v]!=k||j<defpos[b*V+v])ncc_dev_e2_ra_bit(use+(b*K+k)*W,v);}
 if(z[0]==7||z[0]==8||z[0]==9){I row=z[2];if(row<0||row>=C){ncc_ptx_atomic_or_u32(errors+b,2u);return;}
  v=args[(b*C+row)*32+lane];if(v>=0){if(v>=V||defpos[b*V+v]==0x7fffffffffffffffLL){ncc_ptx_atomic_or_u32(errors+b,2u);return;}
   ncc_dev_e2_ra_min64(begin+b*V+v,j);ncc_dev_e2_ra_max64(end+b*V+v,j);if(defblock[b*V+v]!=k||j<defpos[b*V+v])ncc_dev_e2_ra_bit(use+(b*K+k)*W,v);}}
 if(!lane&&z[0]==3){I row=z[2],sz=a[5];if(row<0||row>=C||sz<1||sz>0x7fffffffffffffe0LL){ncc_ptx_atomic_or_u32(errors+b,2u);return;}
  object_size[b*C+row]=(sz+15)/16*16;object_owner[b*C+row]=z[5];}
}
void ncc_e2_ra_edge_count(I G,I K,const I*counts,const I*edges,const I*blocks,const U*prod,const U*mir,const U*status,I*degrees,U*errors){
 I b=batch_id(),j=lane_id();if(j>=G||ncc_dev_e2_ra_reject(b,prod,mir,status))return;
 I n=counts[b*3];if(n<0||n>G){if(!j)ncc_ptx_atomic_or_u32(errors+b,1u);return;}if(j>=n)return;
 I a=edges[(b*G+j)*2],d=edges[(b*G+j)*2+1];
 if(a<0||a>=K||d<0||d>=K||blocks[(b*K+a)*4]!=blocks[(b*K+d)*4]){ncc_ptx_atomic_or_u32(errors+b,2u);return;}
 ncc_ptx_atomic_add_u64((unsigned long long*)(degrees+b*K+a),1ull);
}
void ncc_e2_ra_edge_scatter(I G,I K,const I*counts,const I*edges,const I*ptr,I*cursor,I*successors,const U*prod,const U*mir,const U*status){
 I b=batch_id(),j=lane_id();if(j>=G||ncc_dev_e2_ra_reject(b,prod,mir,status)||j>=counts[b*3])return;
 I a=edges[(b*G+j)*2],d=edges[(b*G+j)*2+1];I ord=(I)ncc_ptx_atomic_add_u64((unsigned long long*)(cursor+b*K+a),1ull);successors[b*G+ptr[b*(K+1)+a]+ord]=d;
}
void ncc_e2_ra_phi_uses(I P,I C,I V,I K,I W,const I*counts,const I*phi,const I*rows,const unsigned char*live,const I*defpos,const I*first,const I*last,const U*prod,const U*mir,const U*status,I*begin,I*end,U*edge_use,U*errors){
 I b=batch_id(),j=lane_id();if(j>=P||ncc_dev_e2_ra_reject(b,prod,mir,status))return;
 I n=counts[b*3+1];if(n<0||n>P){if(!j)ncc_ptx_atomic_or_u32(errors+b,1u);return;}if(j>=n)return;
 I d=phi[(b*P+j)*3],pred=phi[(b*P+j)*3+1],s=phi[(b*P+j)*3+2];
 if(d<0||d>=C||s<0||s>=C||pred<0||pred>=K){ncc_ptx_atomic_or_u32(errors+b,2u);return;}
 if(!live[b*C+d]||rows[(b*C+d)*7+1]==1)return;
 if(defpos[b*V+d]==0x7fffffffffffffffLL||defpos[b*V+s]==0x7fffffffffffffffLL){ncc_ptx_atomic_or_u32(errors+b,2u);return;}
 ncc_dev_e2_ra_bit(edge_use+(b*K+pred)*W,s);ncc_dev_e2_ra_max64(end+b*V+s,last[b*K+pred]);
 ncc_dev_e2_ra_min64(begin+b*V+s,last[b*K+pred]);
}
// One block independently solves all CFG nodes for one 32-value bitset word.
// Dynamic shared ping-pong avoids grid synchronization and host convergence.
/* Jacobi snapshot rounds replace block-shared scratch and convergence vote.
 * Each lane computes one block-word; the host submits K+1 fixed rounds. */
void ncc_e2_ra_live_round(I K,I G,I W,const I*ptr,const I*succ,const U*use,const U*defs,const U*eu,const U*prod,const U*mir,const U*status,const U*old,U*next,U*out){
 I b=batch_id(),q=lane_id();if(q>=K*W||ncc_dev_e2_ra_reject(b,prod,mir,status))return;I k=q/W,w=q%W;U lo=eu[b*K*W+q];for(I e=ptr[b*(K+1)+k];e<ptr[b*(K+1)+k+1];e++)lo|=old[(b*K+succ[b*G+e])*W+w];next[b*K*W+q]=use[b*K*W+q]|(lo&~defs[b*K*W+q]);out[b*K*W+q]=lo;
}
void ncc_e2_ra_live_check(I K,I W,const U*old,const U*next,const U*prod,const U*mir,const U*status,U*errors){I b=batch_id(),q=lane_id();if(q<K*W&&!ncc_dev_e2_ra_reject(b,prod,mir,status)&&old[b*K*W+q]!=next[b*K*W+q])ncc_ptx_atomic_or_u32(errors+b,4U);}
void ncc_e2_ra_interval_hulls(I K,I V,I W,const U*li,const U*lo,const I*first,const I*last,const I*owner,I*begin,I*end){
 I b=batch_id(),v=lane_id();if(v>=V||owner[b*V+v]<0)return;
 I start=begin[b*V+v],stop=end[b*V+v];U mask=1u<<(v%32);
 for(I k=0;k<K;k++){if(li[(b*K+k)*W+v/32]&mask)start=imin(start,first[b*K+k]);if(lo[(b*K+k)*W+v/32]&mask)stop=imax(stop,last[b*K+k]);}
 begin[b*V+v]=start;end[b*V+v]=stop;
}
void ncc_e2_ra_candidates(I pass,I O,I V,const I*begin,const I*end,const I*owner,const I*bank,const I*home,const I*calls,const U*prod,const U*mir,const U*status,I*keys,I*endkeys,I*candidate,I*cross,I*existing){
 I b=batch_id(),v=lane_id();if(v>=V)return;I q=b*V+v;keys[q]=0x7fffffffffffffffLL;endkeys[q]=0;candidate[q]=-1;cross[q]=0;existing[q]=0x7fffffffffffffffLL;
 if(ncc_dev_e2_ra_reject(b,prod,mir,status)||owner[q]<0)return;
 I a=begin[q],e=end[q];if(a<0||a>=O||e<0||e>=O)return;
 int crossing=e>a&&calls[b*(O+1)+e]-calls[b*(O+1)+a+1]>0;cross[q]=crossing;
 // Match the historical Python allocator specialization used by the
 // g4b17r-fixed Win64 path: seven GPR homes and the full ten-register SIMD
 // bank.  The Python specialization also permits a live SIMD value to cross
 // a call; the spill/folding stage handles the resulting physical conflict.
 const int gprs[]={3,6,7,12,13,14,15};I reg=home[q]>=0?home[q]:bank[q]?22+(v+pass)%10:gprs[(v+pass)%7];
 I group=owner[q]*32+reg;candidate[q]=reg;keys[q]=group*(O+1)+a;endkeys[q]=group*(O+1)+e;if(home[q]>=0)existing[q]=keys[q];
}
void ncc_e2_ra_choose(I O,I V,const I*perm,const I*sortedkeys,const I*prefix_end,const I*suffix_start,const I*endkeys,const I*begin,const I*owner,const I*candidate,I*home){
 I b=batch_id(),j=lane_id();if(j>=V)return;I v=perm[b*V+j],q=b*V+v;
 if(owner[q]<0){home[q]=-2;return;}if(home[q]>=0)return;home[q]=-1;
 if(candidate[q]<0)return;
 I group=sortedkeys[b*V+j]/(O+1),prior=j?prefix_end[b*V+j-1]:-1;
 int future_ok=j+1==V||suffix_start[b*V+j+1]>endkeys[q];
 if(future_ok&&(!j||prior/(O+1)!=group||begin[q]>prior%(O+1)))home[q]=candidate[q];
}
/* Python round2_allocate.filter_dominated, kept as device kernels so the
 * quality allocator retains its GPU-resident tensor contract. */
void ncc_e2_ra_filter_prepare(I V,const I*sortedkeys,const I*perm,const I*ordered_end,const I*home,I*out){
 I b=batch_id(),j=lane_id();if(j>=V)return;I v=perm[b*V+j];out[b*V+j]=(sortedkeys[b*V+j]!=0x7fffffffffffffffLL&&home[b*V+v]<0)?ordered_end[b*V+j]:0x7fffffffffffffffLL;
}
void ncc_e2_ra_filter_apply(I V,const I*sortedkeys,const I*perm,I*ordered_end,const I*suffix,const I*home,I*candidate){
 I b=batch_id(),j=lane_id();if(j>=V)return;I v=perm[b*V+j],q=b*V+j;int dominated=sortedkeys[q]!=0x7fffffffffffffffLL&&home[b*V+v]<0&&ordered_end[q]>suffix[q];if(dominated){ordered_end[q]=0;candidate[b*V+v]=-1;}
}
/* Python round4_spills.reuse.  The caller performs the stable key sort and
 * segmented max scan; these device transactions keep the payload GPU-side. */
void ncc_e2_ra_reuse_mark(I P,I C,const I*phi,const I*counts,I*mark){
 I b=batch_id(),j=lane_id();if(j>=P||j>=counts[b*3+1])return;
 I d=phi[(b*P+j)*3],s=phi[(b*P+j)*3+2];
 if(d>=0&&d<C)mark[b*C+d]=1;if(s>=0&&s<C)mark[b*C+s]=1;
}
static int ncc_dev_e2_ra_address_remat(I,I,I,const I*,const I*,const I*,const I*,const I*,const I*,const I*,const I*,const unsigned char*,const I*);
void ncc_e2_ra_reuse_keys(I O,I V,I K,I C,I P,const I*owner,const I*block,const I*begin,const I*end,const I*home,const I*first,const I*last,const I*mark,const I*rows,const I*bank,const I*width,const I*object_size,const I*object_owner,const I*phi,const unsigned char*live,const I*counts,I*keys,I*group,I*valid){
 I b=batch_id(),j=lane_id();if(j>=V)return;I q=b*V+j,bl=block[q],k=bl<0?0:(bl<K?bl:K-1),f=owner[q];int remat=j<C&&rows[(b*C+j)*7]==3&&(rows[(b*C+j)*7+1]==6||rows[(b*C+j)*7+1]==7)&&mark[q]==0;int address=ncc_dev_e2_ra_address_remat(j,C,P,home+b*V,owner+b*V,bank+b*V,width+b*V,object_size+b*C,object_owner+b*C,phi+b*P*3,rows+b*C*7,live+b*C,counts+b*3);
 int ok=!remat&&!address&&mark[q]==0&&f>=0&&home[q]==-1&&bl>=0&&bl<K&&begin[q]>=first[b*K+k]&&end[q]<=last[b*K+k]&&begin[q]<=end[q]&&begin[q]>=0&&end[q]<O;I g=f*K+k;group[q]=g;valid[q]=ok;keys[q]=ok?g*(O+1)+begin[q]:0x7fffffffffffffffLL;
}
void ncc_e2_ra_reuse_heads(I V,const I*sorted,const I*perm,const I*group,const I*valid,const I*begin,const I*end,I*seed){
 I b=batch_id(),j=lane_id();if(j>=V)return;I q=b*V+perm[b*V+j];int head=!j;if(j){I p=b*V+perm[b*V+j-1];head=!(valid[q]&&valid[p]&&group[q]==group[p]&&end[p]<begin[q]);}seed[b*V+j]=head?j:0;
}
void ncc_e2_ra_reuse_map(I V,const I*perm,const I*root,I*map,I*keep){
 I b=batch_id(),j=lane_id();if(j>=V)return;I q=perm[b*V+j],r=perm[b*V+root[b*V+j]];map[b*V+q]=r;keep[b*V+q]=r==q;
}
/* Python round3_allocate.phi_scratch.  The first sort groups transfers by
 * edge/rank; the second groups equal ranks by function. */
void ncc_e2_ra_phi_prepare(I C,I P,I K,I V,const I*phi,const I*rows,const unsigned char*live,const I*owner,const I*home,const I*counts,unsigned char*good,I*keys){
 I b=batch_id(),j=lane_id();if(j>=P)return;I d=phi[(b*P+j)*3],pred=phi[(b*P+j)*3+1],s=phi[(b*P+j)*3+2];int ok=j<counts[b*3+1]&&d>=0&&d<C&&s>=0&&s<C&&pred>=0;I block=ok?rows[(b*C+d)*7+2]:-1,f=ok?owner[b*V+d]:-1;
 /* V is three times C in the production ABI; derive the batch stride from
  * the owner pointer by using d/s only after bounds validation. */
 if(ok)ok=block>=0&&f>=0&&f==owner[b*V+s]&&live[b*C+d]&&rows[(b*C+d)*7+1]!=1&&d!=s&&((home[b*V+d]<0)||(home[b*V+s]<0)||(home[b*V+d]!=home[b*V+s]));
 good[b*P+j]=ok;keys[b*P+j]=ok?pred*K+block:0x7fffffffffffffffLL;
}
void ncc_e2_ra_phi_heads(I P,const I*sorted,const I*perm,I*seed){
 I b=batch_id(),j=lane_id();if(j>=P)return;seed[b*P+j]=(!j||sorted[b*P+j]!=sorted[b*P+j-1])?j:0;
}
void ncc_e2_ra_phi_rank(I P,const I*perm,const I*root,I*rank){
 I b=batch_id(),j=lane_id();if(j>=P)return;I q=perm[b*P+j];rank[b*P+q]=j-root[b*P+j];
}
void ncc_e2_ra_phi_keys(I C,I P,I V,const I*phi,const I*owner,const unsigned char*good,const I*rank,I*keys){
 I b=batch_id(),j=lane_id();if(j>=P)return;I d=phi[(b*P+j)*3],f=(d>=0&&d<C)?owner[b*V+d]:-1;keys[b*P+j]=good[b*P+j]&&f>=0?f*(P+1)+rank[b*P+j]:0x7fffffffffffffffLL;
}
void ncc_e2_ra_phi_map(I P,const I*perm,const I*root,const unsigned char*good,I*map,unsigned char*keep){
 I b=batch_id(),j=lane_id();if(j>=P)return;I q=perm[b*P+j],r=good[b*P+q]?perm[b*P+root[b*P+j]]:q;map[b*P+q]=r;keep[b*P+q]=good[b*P+q]&&r==q;
}
void ncc_e2_ra_apply_map(I N,I R,I base,const I*map,I*record){
 I b=batch_id(),j=lane_id();if(j>=N)return;record[b*R+base+j]=record[b*R+base+map[b*N+j]];
}
void ncc_e2_ra_merge(I B,U*status,U*errors){I b=lane_id();if(b<B){status[b]|=errors[b];errors[b]=0;}}
static int ncc_dev_e2_ra_const_remat(I v,I C,I P,const I*home,const I*owner,const I*phi,const I*rows,const unsigned char*live,const I*counts){
 if(v<0||v>=C||home[v]!=-1||owner[v]<0||!live[v]||rows[7*v]!=3||(rows[7*v+1]!=6&&rows[7*v+1]!=7))return 0;
 for(I q=0;q<P&&q<counts[1];q++)if(phi[3*q]==v||phi[3*q+2]==v)return 0;
 return 1;
}
static int ncc_dev_e2_ra_address_remat(I v,I C,I P,const I*home,const I*owner,const I*bank,const I*width,const I*object_size,const I*object_owner,const I*phi,const I*rows,const unsigned char*live,const I*counts){
 if(v<0||v>=C||home[v]!=-1||owner[v]<0||owner[v]!=object_owner[v]||!object_size[v]||bank[v]!=0||width[v]!=64||!live[v]||rows[7*v]!=35)return 0;
 for(I q=0;q<P&&q<counts[1];q++)if(phi[3*q]==v||phi[3*q+2]==v)return 0;
 return 1;
}
void ncc_e2_ra_layout_records(I C,I V,I P,I F,I R,const I*owner,const I*home,const I*bank,const I*width,const I*object_size,const I*object_owner,const I*phi,const I*rows,const unsigned char*live,const I*counts,const I*spill_keep,const unsigned char*phi_keep,I*keys,I*size){
 I b=batch_id(),j=lane_id();if(j>=R)return;I f=-1,s=0;
 if(j<V){if(owner[b*V+j]>=0&&home[b*V+j]==-1&&spill_keep[b*V+j]){f=owner[b*V+j];s=(ncc_dev_e2_ra_const_remat(j,C,P,home+b*V,owner+b*V,phi+b*P*3,rows+b*C*7,live+b*C,counts+b*3)||ncc_dev_e2_ra_address_remat(j,C,P,home+b*V,owner+b*V,bank+b*V,width+b*V,object_size+b*C,object_owner+b*C,phi+b*P*3,rows+b*C*7,live+b*C,counts+b*3))?0:8;}}
 else if(j<V+C){I i=j-V;if(object_size[b*C+i]){f=object_owner[b*C+i];s=object_size[b*C+i];}}
 else {I i=j-V-C;if(i<counts[b*3+1]){I d=phi[(b*P+i)*3];if(d>=0&&d<C&&live[b*C+d]&&rows[(b*C+d)*7+1]!=1){f=owner[b*V+d];s=phi_keep[b*P+i]?8:0;}}}
 keys[b*R+j]=f>=0&&f<F?f*R+j:0x7fffffffffffffffLL;size[b*R+j]=s;
}
void ncc_e2_ra_group_starts(I C,I V,I R,I F,const I*keys,const I*offsets,I*base,I*object_first){I b=batch_id(),j=lane_id();if(j>=R)return;I f=keys[b*R+j]/R;if(f>=F)return;if(!j||keys[b*R+j-1]/R!=f)base[b*F+f]=offsets[b*(R+1)+j];I id=keys[b*R+j]%R;if(id>=V&&id<V+C&&(!j||keys[b*R+j-1]/R!=f||keys[b*R+j-1]%R<V))object_first[b*F+f]=offsets[b*(R+1)+j];}
void ncc_e2_ra_layout_finish(I C,I V,I P,I F,I R,I O,I K,const I*perm,const I*keys,const I*offsets,const I*base,const I*object_first,const I*home,const I*owner,const I*bank,const I*width,const I*object_size,const I*object_owner,const I*h,const I*ops,const I*count,const I*phi,const I*rows,const unsigned char*live,const I*counts,const U*prod,const U*mir,U*status,I*record_offset,I*frame,I*saved,unsigned char*tied,I*moves,unsigned char*move_mask){
 I b=batch_id(),j=lane_id();
 if(j<R){I id=perm[b*R+j],f=keys[b*R+j]/R;if(f<F){I pad=id>=V&&object_first[b*F+f]>=0?(16-(object_first[b*F+f]-base[b*F+f])%16)%16:0;I off=offsets[b*(R+1)+j]-base[b*F+f]+pad;int cr=ncc_dev_e2_ra_const_remat(id,C,P,home+b*V,owner+b*V,phi+b*P*3,rows+b*C*7,live+b*C,counts+b*3);int ar=id<V&&ncc_dev_e2_ra_address_remat(id,C,P,home+b*V,owner+b*V,bank+b*V,width+b*V,object_size+b*C,object_owner+b*C,phi+b*P*3,rows+b*C*7,live+b*C,counts+b*3);record_offset[b*R+id]=ar?-3:(cr?-2:off);ncc_dev_e2_ra_max64(frame+b*F+f,(offsets[b*(R+1)+j+1]-base[b*F+f]+pad+15)/16*16);}}
 if(j<V&&owner[b*V+j]>=0&&home[b*V+j]>=0&&home[b*V+j]<32&&home[b*V+j]!=8&&home[b*V+j]!=9&&home[b*V+j]!=20&&home[b*V+j]!=21)ncc_ptx_atomic_or_u64((unsigned long long*)(saved+b*F+owner[b*V+j]),1ull<<home[b*V+j]);
 if(j<O){tied[b*O+j]=0;if(!ncc_dev_e2_ra_reject(b,prod,mir,status)&&j<count[b]){const I*z=h+(b*O+j)*16;const I*a=ops+(b*O+j)*14;
  if((z[10]&64)&&a[0]==1&&a[2]==1){I d=a[1],s=a[3];if(d>=0&&d<V&&s>=0&&s<V)tied[b*O+j]=home[b*V+d]<0||home[b*V+s]<0||home[b*V+d]!=home[b*V+s];}}}
 if(j<P){
  move_mask[b*P+j]=0;
  if(!ncc_dev_e2_ra_reject(b,prod,mir,status)&&j<counts[b*3+1]){
   I d=phi[(b*P+j)*3],pred=phi[(b*P+j)*3+1],s=phi[(b*P+j)*3+2];
   if(d>=0&&d<C&&s>=0&&s<C&&owner[b*V+d]>=0){
    I*z=moves+(b*P+j)*8;z[0]=pred;z[1]=rows[(b*C+d)*7+2];z[2]=d;z[3]=s;z[4]=rows[(b*C+d)*7+1];z[5]=V+C+j;z[6]=home[b*V+d];z[7]=home[b*V+s];
    move_mask[b*P+j]=(unsigned char)(d!=s&&(home[b*V+d]<0||home[b*V+s]<0||home[b*V+d]!=home[b*V+s]));
   }
  }
 }
}
void ncc_e2_ra_direct_mask(I C,I V,I P,I K,I R,const I*phi,const I*rows,const I*counts,const I*home,const I*bank,const I*width,const I*record,unsigned char*move_mask,const U*prod,const U*mir,const U*status){
 I b=batch_id(),j=lane_id();if(j>=P||ncc_dev_e2_ra_reject(b,prod,mir,status)||j>=counts[b*3+1]||move_mask[b*P+j]==0)return;
 I d=phi[(b*P+j)*3],pred=phi[(b*P+j)*3+1],s=phi[(b*P+j)*3+2];
 if(d<0||d>=C||s<0||s>=C||pred<0||pred>=K)return;I block=rows[(b*C+d)*7+2];if(block<0||block>=K)return;
 I key=pred*K+block,nphi=counts[b*3+1];int single=1;
 for(I q=0;q<nphi;q++)if(q!=j&&move_mask[b*P+q]){I dd=phi[(b*P+q)*3],pp=phi[(b*P+q)*3+1],ss=phi[(b*P+q)*3+2];if(dd>=0&&dd<C&&ss>=0&&ss<C&&pp>=0&&pp<K){I bb=rows[(b*C+dd)*7+2];if(bb>=0&&bb<K&&pp*K+bb==key){single=0;break;}}}
 I hd=home[b*V+d],hs=home[b*V+s],wd=width[b*V+d],ws=width[b*V+s],bd=bank[b*V+d],bs=bank[b*V+s],rd=record[b*R+d],rs=record[b*R+s];
 int good=single&&wd==ws&&(wd==8||wd==16||wd==32||wd==64)&&bd==bs&&(hd>=0||rd>=0)&&(hs>=0||rs>=0)&&(hd>=0||hs>=0)&&(hd<0||hs<0||hd!=hs);if(good)move_mask[b*P+j]=2;
}
