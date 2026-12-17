#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
/* Recover W2B admission of record declarations, sizeof and FP type names.
 * Active floating SSA remains rejected by the scalar Windows ABI guard.
 * Reject invalid spans before
 * accessing source. Preserve producer errors. One lane per token. */
void ncc_ba_source_gate(I T,I N,int long_bytes,const I*count,const I*terms,const I*spans,const B*source,const U*original,U*status){
 I b=batch_id(),j=lane_id();if(original[b])return;I n=count[b]; if(n<0||n>T){if(!j)ncc_ptx_atomic_or_u32(status+b,1u<<20);return;}if(j>=n)return;
 I t=terms[b*T+j],lo=spans[(b*T+j)*2],hi=spans[(b*T+j)*2+1];
 int bad=lo<0||hi<=lo||hi>N;
 switch(t){case 517:case 524:case 525:case 526:case 528:case 529:case 530:case 533:case 534:case 535:case 566:bad=1;break;}
 /* Win64 uses LLP64: the existing E4 type IDs 8/9 represent 64 bits.
  * Admit an adjacent pair of long tokens, not an isolated or triple long.
  * Other declaration spellings still require ABI-aware type qualification. */
 if(long_bytes!=4&&!bad&&t==555){const I*tt=terms+b*T;int prev=j>0&&tt[j-1]==555,next=j+1<n&&tt[j+1]==555;bad=prev==next;}

 if(long_bytes!=4&&!bad&&t==518){if(hi-lo>32)bad=1;else{
  /* The lexer has already validated the literal syntax. Only LL (or ll)
   * has identical width under LP64 and LLP64. Keep single L rejected. */
  I first=-1,nlong=0;const B*text=source+b*N;
  for(I k=lo;k<hi;k++)if(text[k]=='l'||text[k]=='L'){if(first<0)first=k;nlong++;}
  if(nlong&&(nlong!=2||first+1>=hi||text[first]!=text[first+1]))bad=1;
 }}
 if(bad)ncc_ptx_atomic_or_u32(status+b,1u<<20);
}
void ncc_ba_ssa_count(const I*counts,I*n){I b=batch_id();if(!lane_id())n[b]=counts[b*8];}
/* AND, never resurrect an earlier invalid unit. Bound prologues before lowering. */
void ncc_ba_frame_init(I F,const I*counts,const I*frame,const I*saved,const U*bad,U*status){I b=batch_id(),j=lane_id();if(!j&&bad[b])ncc_ptx_atomic_or_u32(status+b,1u<<22);if(j>=F||j>=counts[b*8+7])return;I s=saved[b*F+j]&~((1LL<<8)|(1LL<<9)|(1LL<<20)|(1LL<<21));if(s!=saved[b*F+j])((I*)saved)[b*F+j]=s;I v=frame[b*F+j],n=0,x=0;for(int k=0;k<16;k++){n+=(s>>k)&1;x+=(s>>(k+16))&1;}if(v<0||v>65536||(s&~0xffc0f0c8LL)||(((x?(v+15)/16*16+16*x:v)+8*n+15)&~15LL)>65536)ncc_ptx_atomic_or_u32(status+b,1u<<22);}
void ncc_ba_frame_finish(const U*status,B*valid,I*n){I b=batch_id();if(!lane_id()&&status[b]){valid[b]=0;n[b]=0;}}
/* Direct view of E2 symbol and machine data as original ResidentObjectIR. */
void ncc_ba_coff_view(I F,I S,I L,I N,I G,I R,I M,I D,const I*counts,const I*base,const I*sp,const I*rp,const I*head,const B*names,const I*map,const I*dr,const U*prod,const U*mir,const U*ra,const U*ms,const U*ss,const B*mv,const B*sv,const B*uv,I*ts,I*ds,I*nf,I*nt,I*nd,I*len,I*rel,U*status,B*valid){
 I b=batch_id(),j=lane_id();int ok=mv[b]&&sv[b]&&uv[b]&&!prod[b]&&!mir[b]&&!ra[b]&&!ms[b]&&!ss[b];if(!j){status[b]=prod[b]|mir[b]|ra[b]|ms[b]|ss[b]|(uv[b]?0:1u<<22);valid[b]=ok;ts[b]=ok?base[b*(F+1)+F]:0;ds[b]=ok?counts[b*5+2]+sp[b*(S+1)+S]:0;nf[b]=ok?counts[b*5]:0;nt[b]=ok?rp[b*(M+1)+M]:0;nd[b]=ok?counts[b*5+3]:0;}
 if(j<S){I v=0;if(ok&&head[b*S+j])while(v<L&&names[(b*S+j)*L+v])v++;len[b*S+j]=v;}
 if(j<R){I*q=rel+(b*R+j)*2;if(ok&&j<counts[b*5+3]){q[0]=dr[(b*R+j)*2];q[1]=map[b*S+F+G+N+j];}else q[0]=q[1]=0;}
}

void ncc_ba_mask_nf(const B*valid,I*nf){I b=batch_id();if(!lane_id()&&!valid[b])nf[b]=0;}
