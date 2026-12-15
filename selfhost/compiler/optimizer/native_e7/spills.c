/* N18 unread private spill certificate: native/physical barriers, bounded
 * observer word-key sort and binary search. The frozen shared network selects. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
#define STRIDE 65536LL
static I ncc_dev_e7_floor4(I x){return x>=0?x/4:-((-x+3)/4);}
void ncc_e7_sp_native(I M,I P,I F,const I*h,const I*o,const I*count,const B*valid,const U*status,const I*ph,const I*po,const I*pc,const I*frames,const I*saved,const B*st,I*badfn,I*obs){I b=batch_id(),j=lane_id();if(j>=M)return;I z=b*M+j;const I*hh=h+z*8,*a=o+z*21,*s=a+7;I f=hh[1],fi=imax(0,imin(f,F-1)),active=j<count[b]&&hh[0]>=0&&f>=0&&f<F&&valid[b]&&!status[b];I src=hh[2],si=imax(0,imin(src,P-1));const I*hp=ph+(b*P+si)*16,*op=po+(b*P+si)*14;I origin=src>=0&&src<pc[b]&&src<P&&hp[5]==f;
 I frame=hh[0]==67&&a[0]==1&&a[1]==5&&s[0]==1&&s[1]==4&&a[2]==64&&s[2]==64,save=(hh[0]==80||hh[0]==79)&&a[0]==1&&a[1]==5&&a[2]==64&&s[0]==0&&a[14]==0;
 I argstore=origin&&hp[0]==133&&op[0]==16&&a[0]==3&&a[1]==4&&a[5]==op[1]&&a[2]==hp[1],argload=origin&&hp[0]==132&&op[2]==16&&s[0]==3&&s[1]==4&&s[5]==op[3]&&s[2]==hp[1];I mask=saved[b*F+fi],nx=0;for(I k=0;k<16;k++)nx+=(mask>>(16+k))&1;I base=(frames[b*F+fi]+15)/16*16,bad=0;
 for(I k=0;k<3;k++){const I*v=a+7*k;I rbp=active&&v[0]==3&&v[1]==5,rr=active&&v[0]==1&&v[1]==5,rsp=active&&v[0]==3&&v[1]==4;obs[z*3+k]=rbp&&!(k==0&&st[z]);if(rbp&&(v[3]!=-1||v[4]!=1||v[6]!=-1||v[2]<=0||v[2]>128||v[5]<-131072||v[5]>131000))bad=1;if(rr&&!(frame||save))bad=1;I simd=hh[0]==138&&v[2]==128&&v[5]>=base&&v[5]+16<=base+16*nx&&v[5]%16==0;I allowed=(k==0&&argstore)||(k==1&&argload)||simd;if(rsp&&(!allowed||v[3]!=-1||v[4]!=1||v[6]!=-1))bad=1;}
 if(bad)ncc_ptx_atomic_or_u64((unsigned long long*)(badfn+b*F+fi),1);
}
void ncc_e7_sp_physical(I P,I F,const I*h,const I*o,const I*count,I*badfn){I b=batch_id(),j=lane_id();if(j>=P||j>=count[b])return;I z=b*P+j,f=h[z*16+5],op=h[z*16];if(f<0||f>=F)return;for(I k=0;k<7;k++)if(o[z*14+2*k]==13&&!((op==132&&k==1)||(op==133&&k==0))){ncc_ptx_atomic_or_u64((unsigned long long*)(badfn+b*F+f),1);return;}}
void ncc_e7_sp_keys(I M,I F,I K,const I*obs,const I*prefix,const I*h,const I*o,I*keys){I b=batch_id(),j=lane_id(),N=3*M;if(j>=N||!obs[b*N+j]||prefix[b*N+N-1]>K)return;I p=prefix[b*N+j]-1,f=h[(b*M+j/3)*8+1];const I*v=o+(b*N+j)*7;I lo=ncc_dev_e7_floor4(v[5]+131072),hi=ncc_dev_e7_floor4(v[5]+131072+(v[2]+7)/8-1);for(I k=0;k<5;k++)if(lo+k<=hi)keys[b*K*5+p*5+k]=f*STRIDE+lo+k;}
void ncc_e7_sp_collect(I M,I F,I K,const I*h,const I*o,const I*entry,const B*st,const I*badfn,const I*prefix,const I*keys,B*candidate,B*legal,float*x){I b=batch_id(),j=lane_id();if(j>=M)return;I z=b*M+j,f=h[z*8+1],fi=imax(0,imin(f,F-1)),N=K*5;const I*a=o+z*21;I start=ncc_dev_e7_floor4(a[5]+131072),end=ncc_dev_e7_floor4(a[5]+131072+a[2]/8-1),broad=st[z]&&a[5]%4==0&&!entry[z],observed=0,blocked=badfn[b*F+fi]>0||prefix[b*M*3+M*3-1]>K;for(I k=0;k<2;k++){I key=f*STRIDE+start+k,lo=0,hi=N;while(lo<hi){I mid=lo+(hi-lo)/2;if(keys[b*N+mid]<key)lo=mid+1;else hi=mid;}lo=imin(lo,N-1);if(start+k<=end&&keys[b*N+lo]==key)observed=1;}
 candidate[z]=broad;legal[z]=broad&&!blocked&&!observed;float*v=x+z*24;for(I k=0;k<24;k++)v[k]=0.0f;v[21]=1.0f;v[3]=broad;v[4]=!observed;v[5]=!blocked;v[6]=observed;v[7]=blocked;
}
void ncc_e7_sp_bind(I M,const B*take,I*dest,I*stats){I b=batch_id(),j=lane_id();if(j<M){I z=b*M+j;dest[z]=j;if(take[z])ncc_ptx_atomic_add_u64((unsigned long long*)(stats+b),1);}}
