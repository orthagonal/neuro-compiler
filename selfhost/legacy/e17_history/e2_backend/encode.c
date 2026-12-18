/* Literal F-series encoder recipes with global per-row cursor and
 * snapshot branch relaxation. No assembler or host data-dependent planning. */
#include "compiler/shared/device_abi/device.h"
#include "x86_ids.h"
typedef unsigned long long uint64_t;
#define INT32_MIN (-2147483647-1)
#define INT32_MAX 2147483647
#include "encoder_scalar.inc"
typedef unsigned char B;
void ncc_e2_encode_rows(I M,I K,I N,const I*count,const I*h,const I*a,const I*blocks,const I*labels,const B*valid,
 B*wide,B*shorter,I*ll,I*sl,I*target,I*symbols,I*reloc,I*fix,B*iswide,I*relflag,U*error,int*cursor){
 I b=batch_id(),j=lane_id();if(j>=M)return;I q=b*M+j;
 ll[q]=sl[q]=relflag[q]=0;target[q]=symbols[q]=-1;iswide[q]=1;fix[q]=-1;reloc[q]=0;
 if(!valid[b]||j>=count[b])return;const I*z=h+q*8;if(z[0]==-1)return;
 if(!ncc_dev_e2_enc_gpu_template(z[0],a+q*21,wide+q*15,shorter+q*15,ll+q,sl+q,symbols+q,reloc+q,fix+q,cursor+q)){ncc_ptx_atomic_or_u32(error+b,2u);return;}
 if(z[3]==1){if(z[4]<0||z[4]>=K){ncc_ptx_atomic_or_u32(error+b,64u);return;}target[q]=blocks[b*K+z[4]];}
 if(z[3]==2){if(z[4]<0||z[4]>=N*4){ncc_ptx_atomic_or_u32(error+b,64u);return;}target[q]=labels[b*N*4+z[4]];}
 if(z[3]==3){if(symbols[q]<0||fix[q]<0||z[4]<3){ncc_ptx_atomic_or_u32(error+b,64u);return;}symbols[q]=z[4];reloc[q]=z[5];relflag[q]=1;}else{symbols[q]=-1;reloc[q]=0;fix[q]=-1;}
 if((z[3]==1||z[3]==2)&&target[q]<0)ncc_ptx_atomic_or_u32(error+b,64u);
 iswide[q]=target[q]<0||ll[q]==sl[q];
}
/* Inclusive segmented scan. Function ranges are contiguous after lowering. */
void ncc_e2_encode_lengths(I M,const I*count,const I*ll,const I*sl,const B*wide,const B*valid,I*out){I b=batch_id(),j=lane_id();if(j>=M)return;I q=b*M+j;out[q]=valid[b]&&j<count[b]?(wide[q]?ll[q]:sl[q]):0;}
void ncc_e2_encode_scan(I M,I step,const I*count,const I*h,const I*in,I*out){I b=batch_id(),j=lane_id();if(j>=M)return;I q=b*M+j;I v=in[q];if(j<count[b]&&j>=step&&h[q*8+1]==h[(q-step)*8+1])v+=in[q-step];out[q]=v;}
void ncc_e2_encode_offsets(I M,const I*count,const I*ll,const I*sl,const B*wide,const I*inclusive,I*out){I b=batch_id(),j=lane_id();if(j<M){I q=b*M+j;out[q]=j<count[b]?inclusive[q]-(wide[q]?ll[q]:sl[q]):0;}}
/* Monotone widen; if final check finds a further change, reject, don't emit
 * an incorrect short displacement. No CPU convergence or graph decisions. */
void ncc_e2_encode_relax(I M,const I*count,const I*h,const I*ll,const I*sl,const I*target,const I*offset,const B*valid,B*wide,U*error,int final){I b=batch_id(),j=lane_id();if(j>=M||!valid[b]||j>=count[b])return;I q=b*M+j,t=target[q];if(t<0)return;if(t>=count[b]||h[(b*M+t)*8+1]!=h[q*8+1]){ncc_ptx_atomic_or_u32(error+b,64u);return;}I d=offset[b*M+t]-offset[q]-(wide[q]?ll[q]:sl[q]);if(!wide[q]&&(d< -128||d>127)){if(final)ncc_ptx_atomic_or_u32(error+b,128u);else wide[q]=1;}if(d<INT32_MIN||d>INT32_MAX)ncc_ptx_atomic_or_u32(error+b,64u);}
void ncc_e2_encode_sizes(I M,I F,const I*ranges,const I*inclusive,const B*valid,I*size,I*padded){I b=batch_id(),f=lane_id();if(f>=F)return;I a=ranges[b*(F+1)+f],z=ranges[b*(F+1)+f+1],n=valid[b]&&z>a?inclusive[b*M+z-1]:0;size[b*F+f]=n;padded[b*F+f]=(n+15)/16*16;}
/* Each byte lane writes exactly once, including branch-displacement bytes. */
void ncc_e2_encode_text(I M,I F,I TEXT,const I*count,const I*h,const I*ll,const I*sl,const B*wide,const B*longbytes,const B*shortbytes,
 const I*target,const I*offset,const I*fnbase,const I*symbols,const I*reloc,const I*fix,const I*relprefix,const B*valid,B*text,I*rela,U*error){
 I b=batch_id(),i=lane_id(),j=i/15,k=i%15;if(j>=M||!valid[b]||j>=count[b])return;I q=b*M+j,f=h[q*8+1],len=wide[q]?ll[q]:sl[q];if(k>=len)return;
 if(f<0||f>=F){ncc_ptx_atomic_or_u32(error+b,16u);return;}I at=fnbase[b*(F+1)+f]+offset[q];if(at<0||at+len>TEXT){ncc_ptx_atomic_or_u32(error+b,16u);return;}
 B v=(wide[q]?longbytes:shortbytes)[q*15+k];I t=target[q],n=wide[q]?4:1;if(t>=0&&k>=len-n){I d=offset[b*M+t]-offset[q]-len;v=(B)((unsigned long long)d>>(8*(k-len+n)));}text[b*TEXT+at+k]=v;
 if(!k&&symbols[q]>=0){I r=relprefix[b*(M+1)+j];I*z=rela+(b*M+r)*4;z[0]=at+fix[q];z[1]=symbols[q];z[2]=reloc[q];z[3]=-4;}
}
void ncc_e2_encode_validate(I Bn,I cap,const I*count,B*valid,U*error){I b=lane_id();if(b<Bn){if(valid[b]&&(count[b]<0||count[b]>cap))ncc_ptx_atomic_or_u32(error+b,16u);valid[b]=valid[b]&&!error[b];}}
