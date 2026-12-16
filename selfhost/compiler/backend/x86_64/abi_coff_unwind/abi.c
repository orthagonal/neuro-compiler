/* Literal scalar Win64 ABI adapter from windows_target/abi.py. Device lanes;
 * count arrays here are the original [B] logical SSA/MIR counts, not AoS. */
#include "legacy/e17_history/native_e2/device.h"
#include "compiler/middleend/members_plan_emit_plan_masks/pointer_ops.h"
typedef unsigned char B;
#define BAD (1u<<21)
static I gpr(I j){return j==0?1:j==1?2:j==2?8:9;}
static I align16(I x){return (x+15)&~15LL;}
static void mark(U*err,I b){ncc_ptx_atomic_or_u32(err+b,BAD);}
/* A lane per positional argument; one lane per call computes bounded rank,
 * exactly the original cumsum over present lanes. K is bounded by 32. */
void ncc_ax_place(I K,int incoming,const B*present,const B*floating,I*kind,I*loc,I*bytes,B*valid){I b=batch_id(),j=lane_id();if(j>=K)return;I rank=-1,total=0;int good=1;for(I k=0;k<K;k++){if(present[b*K+k]){total++;if(k<=j)rank++;if(total!=k+1)good=0;}}I i=b*K+j;int p=present[i]!=0,fp=floating[i]!=0,stack=p&&rank>=4;kind[i]=!p?0:stack?7:fp?6:5;loc[i]=!p?0:stack?(incoming?48:32)+8*(rank-4):fp?rank:gpr(rank);if(!j){bytes[b]=align16(32+8*imax(total-4,0));valid[b]=(B)good;}}
static int callop(I op){return op==39||op==62||op==64;}
/* Original W2B call_plan and adapt_mir, using positional Win64 slots.
 * Negative call flags distinguish Win64 from SysV SSE-count metadata.
 * All validation and call classification are performed by device lanes. */
static int fp_type(I t){return t==10||t==11;}
static int scalar_type(I ty){I low=ty%16777216,base=low-16;return (ty>=0&&ty<=12)||(ty>=16&&ty<134217728&&((base>=0&&base<=12)||(low>=2097152&&low<2097408)))||ncc_dev_e17e_ptr(ty);}
void ncc_ax_mir_ssa(I C,const I*n,const I*rows,const I*args,const B*live,I*abi,I*outgoing,U*status,I D,I P,const B*decl,const B*vari,const I*fpvari,const I*fpc,I*flags){
 I b=batch_id(),j=lane_id();if(j>=C)return;I cnt=n[b],o=b*C+j;outgoing[o]=32;if(flags)flags[o]=-1;
 if(cnt<0||cnt>C){if(!j)mark(status,b);return;}
 const I*r=rows+o*7;I op=r[0],ty=r[1],ordinal=r[5];int active=j<cnt&&live[o];
 int ok=(op>=1&&op<=62)||op==64||op==82;
 if(active&&(!ok||!scalar_type(ty)||(op==2&&(ordinal<0||ordinal>=32))||(!D&&(fp_type(ty)||(op>=45&&op<=55)))))mark(status,b);
 I total=0;if(active&&callop(op)){
  I first=op==62?1:0;int vv=0;
  if(first){I target=args[o*32];if(target<0||target>=cnt)mark(status,b);else if(D){I ft=rows[(b*C+target)*7+1],idx=ft-2097152;if(idx<0||idx>=P||idx>=fpc[b])mark(status,b);else vv=fpvari[b*P+idx]>0;}}
  else if(D){if(ordinal<0||ordinal>=D||!decl[b*D+ordinal])mark(status,b);else vv=vari[b*D+ordinal]!=0;}
  if(flags)flags[o]=vv?-2:-1;
  for(I k=0;k<32;k++){I v=args[o*32+k],val=-1;if(k>=first&&v>=0){I rank=total++;if(rank!=k-first||v>=cnt)mark(status,b);else{I aty=rows[(b*C+v)*7+1];if(!scalar_type(aty)||aty<2||(!D&&fp_type(aty)))mark(status,b);int fp=fp_type(aty);val=((rank>=4?7LL:fp?6LL:5LL)<<32)|(rank>=4?32+8*(rank-4):fp?rank:gpr(rank));}}abi[o*32+k]=val;}}
 outgoing[o]=align16(32+8*imax(total-4,0));
}
void ncc_ax_mir_rows(I C,I O,const I*rows,const I*count,const I*outgoing,I*h,I*a,U*status,const I*flags){I b=batch_id(),j=lane_id();if(j>=O)return;I n=count[b];if(n<0||n>O){if(!j)mark(status,b);return;}if(j>=n)return;I*p=h+(b*O+j)*16,*q=a+(b*O+j)*14;I row=imax(0,imin(C-1,p[2])),op=p[0],ordinal=rows[(b*C+row)*7+5],ty=rows[(b*C+row)*7+1];if(op==128||op==73){if(ordinal<0||ordinal>=32)mark(status,b);q[2]=ordinal<4?(fp_type(ty)?6:5):7;q[3]=ordinal<4?(fp_type(ty)?ordinal:gpr(imax(ordinal,0))):48+8*(ordinal-4);}if(op>=7&&op<=9){q[7]=outgoing[b*C+row];q[9]=flags?flags[b*C+row]:-1;p[15]=0xf07LL|(0x3fLL<<16)|(1LL<<32);}}
void ncc_ax_mir_finish(I*count,const U*status,B*good){I b=batch_id();if(lane_id())return;good[b]=(status[b]&BAD)==0;if(!good[b])count[b]=0;}
/* Per-function max/count reductions with 64-bit integer atomics. Use CAS max
 * loop for the same monotonic scatter_reduce operation as PyTorch. */
static void max64(I*p,I v){unsigned long long*dst=(unsigned long long*)p;unsigned long long old=ncc_ptx_atomic_or_u64(dst,0);while(old<(unsigned long long)v){unsigned long long prev=ncc_ptx_atomic_cas_u64(dst,old,(unsigned long long)v);if(prev==old)return;old=prev;}}
void ncc_ax_out_init(I F,I O,I*reserve,I*downs,I*ups,I*calls,I*net,U*bad){I b=batch_id(),j=lane_id();if(!j)bad[b]=0;if(j<F){I x=b*F+j;reserve[x]=downs[x]=ups[x]=calls[x]=0;}if(j<O)net[b*O+j]=0;}
void ncc_ax_out_reduce(I F,I O,const I*count,const I*h,const I*a,I*reserve,I*downs,I*ups,I*calls,I*net,U*bad){I b=batch_id(),j=lane_id();if(j>=O)return;I n=count[b];if(n<0||n>O){if(!j)ncc_ptx_atomic_or_u32(bad+b,1);return;}if(j>=n)return;const I*p=h+(b*O+j)*16,*q=a+(b*O+j)*14;I fn=p[5],op=p[0],amt=q[1];if(fn<0||fn>=F){ncc_ptx_atomic_or_u32(bad+b,1);return;}I i=b*F+fn;int down=op==137,up=op==138;if(down||up){if(amt<32||amt>4096||amt%16){ncc_ptx_atomic_or_u32(bad+b,1);return;}if(down){max64(reserve+i,amt);ncc_ptx_atomic_add_u64((unsigned long long*)(downs+i),1);}else ncc_ptx_atomic_add_u64((unsigned long long*)(ups+i),1);net[b*O+j]=down?amt:-amt;}if(op>=7&&op<=9)ncc_ptx_atomic_add_u64((unsigned long long*)(calls+i),1);}
void ncc_ax_out_check(I F,I O,const I*count,const I*h,const I*a,const I*reserve,const I*downs,const I*ups,const I*calls,const I*net,U*bad){I b=batch_id(),j=lane_id();if(j<F){I i=b*F+j;if(downs[i]!=ups[i]||downs[i]!=calls[i])ncc_ptx_atomic_or_u32(bad+b,1);}if(j>=O||j>=count[b])return;const I*p=h+(b*O+j)*16,*q=a+(b*O+j)*14;I fn=p[5],op=p[0],amt=q[1],n=net[b*O+j];if(fn<0||fn>=F)return;I prev=j?net[b*O+j-1]:0;int fail=(op==137&&prev!=0)||(op==138&&(n!=0||prev!=amt))||(op>=7&&op<=9&&n<32)||(op==133&&q[0]==16&&(amt<32||amt>n-8))||((op==137||op==138)&&amt>reserve[b*F+fn]);if(fail)ncc_ptx_atomic_or_u32(bad+b,1);}
/* Commit only successful transactions. On failure the PyTorch reference also
 * mutates rejected payloads; this native path preserves them, with valid=0.
 * Valid output is exact; rejected payload intentionally not a contract. */
void ncc_ax_out_apply(I F,I O,const I*count,const I*reserve,const U*bad,I*h,I*a,I*frame,B*valid){I b=batch_id(),j=lane_id();if(bad[b]){if(!j)valid[b]=0;return;}if(j<F)frame[b*F+j]+=reserve[b*F+j];if(j>=O||j>=count[b])return;I*p=h+(b*O+j)*16,*q=a+(b*O+j)*14;I op=p[0],d=reserve[b*F+p[5]];if((op==132&&q[2]==13)||(op==3&&q[2]==14))q[3]+=d;if(op==133&&q[0]==13)q[1]+=d;if(op==137||op==138){p[0]=134;p[1]=64;q[0]=q[2]=2;q[1]=q[3]=0;}}
