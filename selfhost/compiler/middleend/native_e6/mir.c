/* Literal candidate, feature and compact translation of N15 MIR. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
static I ncc_dev_e6_mclamp(I j,I n){return imax(0,imin(j,n-1));}
static I ncc_dev_e6_cc(I o){if(o==20)return 4;if(o==21)return 5;if(o==22)return 12;if(o==23)return 14;if(o==24)return 15;if(o==25)return 13;if(o==26)return 2;if(o==27)return 6;if(o==28)return 7;return 3;}
void ncc_e6_mir_collect(I C,I O,const I*counts,const I*rows,const I*args,const B*live,const I*mem,const I*call,const U*producer,const I*count,const U*status,const I*h,const I*ops,const I*uses,const I*protect,B*candidate,B*legal,float*features){I b=batch_id(),j=lane_id();if(j>=O)return;I base=b*C,q=b*O+j,n=counts[b*8];const I*r=rows+base*7,*a=args+base*32,*hh=h+q*16;I row=hh[2],s=ncc_dev_e6_mclamp(row,C),op=r[s*7],ty=r[s*7+1],x=a[s*32],y=a[s*32+1],xc=ncc_dev_e6_mclamp(x,C),yc=ncc_dev_e6_mclamp(y,C),xt=r[xc*7+1],yt=r[yc*7+1];I w=xt<=3?8:xt<=5?16:xt<=7?32:64,code=24+13*(w==8?0:w==16?1:w==32?2:3),cc=ncc_dev_e6_cc(imax(20,imin(op,29)));I brj=ncc_dev_e6_mclamp(j+4,O);const I*br=h+(b*O+brj)*16;I bs=ncc_dev_e6_mclamp(br[2],C),brarg=a[bs*32];
 int take=j+6<count[b]&&count[b]<=O&&!status[b]&&!producer[b]&&row>=0&&row<C&&live[base+s]&&s<n&&op>=20&&op<=29&&ty==6&&xt>=2&&xt<=9&&xt==yt&&x>=0&&x<C&&y>=0&&y<C&&uses[base+s]==1&&!protect[base+s]&&mem[base+s]<0&&call[base+s]<0;
 float*f=features+q*24;for(int k=0;k<24;k++)f[k]=0.0f;f[1]=1.0f;f[3]=take?1.0f:0.0f;
 take=take&&br[2]>=0&&br[2]<C&&live[base+bs]&&bs<n&&r[bs*7]==41&&brarg==row&&mem[base+bs]<0&&call[base+bs]<0;f[4]=take?1.0f:0.0f;
 for(int k=2;k<32;k++)if(a[s*32+k]!=-1)take=0;for(int k=1;k<32;k++)if(a[bs*32+k]!=-1)take=0;f[5]=take?1.0f:0.0f;
 for(int k=0;k<7;k++){I expected=k<2?47:k==2?code:k==3?89:k==4?51:k==5?11:10;const I*z=h+(b*O+ncc_dev_e6_mclamp(j+k,O))*16;if(z[0]!=expected||z[3]!=(k<4?k:k-4)||z[2]!=(k<4?row:br[2])||z[4]!=hh[4]||z[5]!=hh[5])take=0;}f[6]=take?1.0f:0.0f;
 I tmp=n+2*row;for(int k=0;k<2;k++){I at=b*O+ncc_dev_e6_mclamp(j+k,O);const I*z=h+at*16,*o=ops+at*14;if(z[11]!=tmp+k||o[0]!=1||o[1]!=tmp+k||o[2]!=4||o[3]!=k)take=0;}f[7]=take?1.0f:0.0f;
 I at=b*O+ncc_dev_e6_mclamp(j+2,O);const I*z=h+at*16,*o=ops+at*14;if(z[1]!=w||z[11]!=-1||z[15]!=4294967296LL||o[0]!=1||o[1]!=x||o[2]!=1||o[3]!=y)take=0;f[8]=take?1.0f:0.0f;
 at=b*O+ncc_dev_e6_mclamp(j+3,O);z=h+at*16;o=ops+at*14;if(z[11]!=row||z[13]!=cc||z[14]!=4294967296LL||o[0]!=1||o[1]!=row||o[2]!=1||o[3]!=tmp||o[4]!=1||o[5]!=tmp+1)take=0;f[9]=take?1.0f:0.0f;
 at=b*O+ncc_dev_e6_mclamp(j+4,O);z=h+at*16;o=ops+at*14;if(z[1]!=32||z[11]!=-1||z[15]!=4294967296LL||o[0]!=1||o[1]!=row||o[2]!=4||o[3]!=0)take=0;f[10]=take?1.0f:0.0f;
 at=b*O+ncc_dev_e6_mclamp(j+5,O);z=h+at*16;o=ops+at*14;if(z[13]!=5||z[14]!=4294967296LL||o[0]!=3||ops[(b*O+ncc_dev_e6_mclamp(j+6,O))*14]!=3)take=0;f[11]=take?1.0f:0.0f;
 for(int k=0;k<7;k++){I used=k==3?3:k>=5?1:2;const I*v=ops+(b*O+ncc_dev_e6_mclamp(j+k,O))*14;for(I t=used;t<7;t++)if(v[2*t]!=0)take=0;}
 candidate[q]=j+6<count[b]&&op>=20&&op<=29&&hh[3]==0;legal[q]=take;f[12]=xt>=2&&xt<=9?1.0f:0.0f;f[13]=xt==yt?1.0f:0.0f;f[14]=w==8?0.125f:w==16?0.25f:w==32?0.5f:1.0f;f[15]=uses[base+s]==1?1.0f:0.0f;f[16]=protect[base+s]==0?1.0f:0.0f;
}
/* Generic region-relative copy records from the original learned bank.
 * Immutable snapshot per table; all N15 program fields are disjoint and the
 * source rows are not edited, so one snapshot is equivalent to per-op copy. */
void ncc_e6_mir_edits(I O,I R,const I*program,const B*take,const I*oldh,const I*oldo,I*h,I*ops){I b=batch_id(),k=lane_id(),j=k/R,e=k%R;if(j>=O||!take[b*O+j])return;const I*p=program+8*e;I d=ncc_dev_e6_mclamp(j+p[1],O),s=ncc_dev_e6_mclamp(j+p[2],O),f=p[3];if(p[0]==0)h[(b*O+d)*16+f]=oldh[(b*O+s)*16+f];else ops[(b*O+d)*14+f]=oldo[(b*O+s)*14+f];}
void ncc_e6_mir_keep(I O,I R,const I*drop,const I*count,const B*take,I*keep){I b=batch_id(),j=lane_id();if(j>=O)return;int ok=j<count[b];for(I k=0;k<R;k++)if(j>=drop[k]&&take[b*O+j-drop[k]])ok=0;keep[b*O+j]=ok;}
void ncc_e6_mir_compact(I O,const I*keep,const I*prefix,const I*h,const I*ops,I*oh,I*oo){I b=batch_id(),j=lane_id();if(j>=O)return;I q=b*O+j,p=prefix[q],total=prefix[b*O+O-1],d=keep[q]?p-1:total+j-p;for(int k=0;k<16;k++)oh[(b*O+d)*16+k]=h[q*16+k];for(int k=0;k<14;k++)oo[(b*O+d)*14+k]=ops[q*14+k];}
void ncc_e6_mir_offsets(I O,I N,const I*prefix,const I*count,I*offsets){I b=batch_id(),j=lane_id();if(j>=N||prefix[b*O+O-1]==count[b])return;I q=b*N+j,v=imax(0,imin(O,offsets[q]));offsets[q]=v?prefix[b*O+v-1]:0;}
void ncc_e6_mir_count(I O,const I*prefix,I*count,const B*take,I*stats){I b=batch_id(),j=lane_id();if(!j)count[b]=prefix[b*O+O-1];if(j<O&&take[b*O+j])ncc_ptx_atomic_add_u64((unsigned long long*)(stats+b),1);}
