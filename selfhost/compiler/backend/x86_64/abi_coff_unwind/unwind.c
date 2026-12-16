/* Literal windows_target/unwind.py leaf_unwind. One lane per function.
 * Validates actual native instruction rows, including W3 stack probes. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
static int check(const I*h,const I*a,I j,I op,I r0,I r1,int two){return h[j*8]==op&&a[j*21+1]==r0&&(!two||a[j*21+8]==r1);}
void ncc_ax_unwind_init(const I*nf,I F,U*bad){I b=batch_id();if(lane_id())return;bad[b]=(nf[b]<=0||nf[b]>F);}
static void ncc_dev_ax_unwind(I F,I M,int probes,I stride,const I*frame,const I*saved,const I*nf,const I*headers,const I*operands,const I*ranges,const I*offsets,const I*lengths,const I*count,B*out,U*bad){I b=batch_id(),f=lane_id();if(f>=F)return;B*z=out+(b*F+f)*stride;for(int i=0;i<stride;i++)z[i]=0;if(f>=nf[b])return;I fr=frame[b*F+f],mask=saved[b*F+f];if(fr<0||fr>65536||(mask&~(stride==20?0xf008LL:0xffc0f0c8LL)))goto fail;I n=0,nx=0;for(int r=0;r<16;r++){n+=(mask>>r)&1;nx+=(mask>>(r+16))&1;}I base=(fr+15)/16*16,total=((nx?base+16*nx:fr)+8*n+15)/16*16,reserve=total-8*n;if(reserve<0||reserve%8||(probes?total>65536:total+8>=4096))goto fail;
 I pc=probes&&reserve>=4096?(reserve+4095)/4096:0,first=ranges[b*(F+1)+f],last=ranges[b*(F+1)+f+1],slots=2+n+pc+(reserve>0)+nx;if(first<0||first>M||slots>M-first||last<first+slots||last>count[b]||last>M)goto fail;
 const I*h=headers+b*M*8,*a=operands+b*M*21,*off=offsets+b*M,*len=lengths+b*M;
 if(!check(h,a,first,80,5,0,0)||off[first]!=0||len[first]!=1||!check(h,a,first+1,67,5,4,1)||off[first+1]!=1||len[first+1]!=3)goto fail;
 I ac=(reserve>0)+(reserve>128),codes=1+n+ac+2*nx,rank=0;I proend=off[first+slots-1]+len[first+slots-1];if(codes>(stride-4)/2||proend<=0||proend>255)goto fail;
 for(int r=0;r<16;r++)if((mask>>r)&1){I j=first+2+rank;if(!check(h,a,j,80,r,0,0)||len[j]!=(r<8?1:2))goto fail;rank++;}
 for(I k=0;k<pc;k++){I j=first+2+n+k;const I*q=a+j*21;if(!check(h,a,j,67,11,4,1)||q[0]!=1||q[2]!=64||q[7]!=3||q[9]!=64||q[10]!=-1||q[12]!=-imin((k+1)*4096,reserve)||len[j]!=8)goto fail;}
 I ai=first+2+n+pc;if(reserve&&(!check(h,a,ai,105,4,0,0)||a[ai*21+12]!=reserve||(len[ai]!=4&&len[ai]!=7)))goto fail;
 I xr=0;for(int r=6;r<16;r++)if((mask>>(r+16))&1){I j=ai+(reserve>0)+xr,k=4+4*(nx-1-xr);const I*q=a+j*21;I disp=base+16*xr;if(!check(h,a,j,138,4,r,1)||q[0]!=3||q[2]!=128||q[3]!=-1||q[4]!=1||q[5]!=disp||q[6]!=-1||q[7]!=1||q[9]!=128||len[j]<5||len[j]>10||disp<0||disp+16>reserve||disp%16)goto fail;z[k]=(B)(off[j]+len[j]);z[k+1]=(B)((r<<4)|8);z[k+2]=(B)(disp/16);z[k+3]=(B)(disp/16>>8);xr++;}
 B*codes_base=z+4*nx;z[0]=1;z[1]=(B)proend;z[2]=(B)codes;
 if(reserve){codes_base[4]=(B)(off[ai]+len[ai]);codes_base[5]=reserve>128?1:(B)(((reserve/8-1)<<4)|2);if(reserve>128){codes_base[6]=(B)(reserve/8);codes_base[7]=(B)(reserve/8>>8);}}
 rank=0;for(int r=0;r<16;r++)if((mask>>r)&1){I j=first+2+rank,k=4+2*(ac+n-1-rank);codes_base[k]=(B)(off[j]+len[j]);codes_base[k+1]=(B)(r<<4);rank++;}codes_base[4+2*(ac+n)]=1;codes_base[5+2*(ac+n)]=0x50;return;
 fail:ncc_ptx_atomic_or_u32(bad+b,1);
}
void ncc_ax_unwind(I F,I M,int probes,const I*frame,const I*saved,const I*nf,const I*headers,const I*operands,const I*ranges,const I*offsets,const I*lengths,const I*count,B*out,U*bad){ncc_dev_ax_unwind(F,M,probes,20,frame,saved,nf,headers,operands,ranges,offsets,lengths,count,out,bad);}
void ncc_bs_unwind(I F,I M,int probes,const I*frame,const I*saved,const I*nf,const I*headers,const I*operands,const I*ranges,const I*offsets,const I*lengths,const I*count,B*out,U*bad){ncc_dev_ax_unwind(F,M,probes,64,frame,saved,nf,headers,operands,ranges,offsets,lengths,count,out,bad);}
void ncc_ax_unwind_finish(const U*bad,B*valid){I b=batch_id();if(!lane_id())valid[b]=bad[b]==0;}
