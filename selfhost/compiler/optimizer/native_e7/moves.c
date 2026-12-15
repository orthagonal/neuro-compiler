/* Literal N16/N17 tensor certificate and binding port. One lane per row;
 * bounded 8-row window; same stable nearest-candidate semantics. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
static I ncc_dev_e7_eq(const I*a,const I*b){for(I k=0;k<7;k++)if(a[k]!=b[k])return 0;return 1;}
static I ncc_dev_e7_reg(const I*z){return z[0]==1&&z[1]>=0&&z[1]<16&&z[1]!=4&&z[1]!=5&&z[3]==-1&&z[4]==1&&z[5]==0&&z[6]==-1&&(z[2]==32||z[2]==64);}
static I ncc_dev_e7_mem(const I*z,I total,I frame){return z[0]==3&&z[1]==5&&z[3]==-1&&z[4]==1&&z[6]==-1&&(z[2]==32||z[2]==64)&&z[5]>=-total&&z[5]+z[2]/8<=-total+frame&&z[5]<0;}
void ncc_e7_entries(I M,I L,const I*src,I*entry){I b=batch_id(),j=lane_id();if(j<L){I v=src[b*L+j];if(v>=0&&v<M)ncc_ptx_atomic_or_u64((unsigned long long*)(entry+b*M+v),1);}}
void ncc_e7_metadata(I M,I P,I F,I mode,const I*h,const I*o,const I*count,const B*valid,const U*status,const I*ranges,const I*ph,const I*po,const I*pc,const B*pv,const U*ps,const I*frames,const I*saved,B*clean,B*st,B*ld,B*rr){
 I b=batch_id(),j=lane_id();if(j>=M)return;I z=b*M+j;const I*hh=h+z*8,*a=o+z*21,*s=a+7,*nil=s+7;I f=hh[1],fi=imax(0,imin(f,F-1)),frame=frames[b*F+fi],mask=saved[b*F+fi],g=0,x=0;for(I k=0;k<16;k++){g+=(mask>>k)&1;x+=(mask>>(k+16))&1;}I total=((x?((frame+15)/16*16+16*x):frame)+8*g+15)/16*16,reserve=total-8*g,pro=2+g+(reserve>0)+(reserve>=4096?(reserve+4095)/4096:0)+x+4;
 I lane=valid[b]&&!status[b]&&count[b]>=0&&count[b]<=M&&pv[b]&&!ps[b]&&(mode==0||(pc[b]>=0&&pc[b]<=P));I inside=lane&&j<count[b]&&f>=0&&f<F&&j>=ranges[b*(F+1)+fi]+pro&&j<ranges[b*(F+1)+fi+1]&&frame>0&&frame<=65536;
 I c=hh[0]==67&&hh[3]==0&&hh[4]==-1&&hh[5]==0&&hh[6]==-1&&nil[0]==0&&nil[1]==0&&nil[2]==0&&nil[3]==-1&&nil[4]==1&&nil[5]==0&&nil[6]==-1&&inside;clean[z]=c;
 I p=hh[2],pi=imax(0,imin(p,P-1));const I*hp=ph+(b*P+pi)*16,*op=po+(b*P+pi)*14;I w=a[2],origin=p>=0&&p<pc[b]&&p<P&&hp[1]==w&&hp[5]==f;I same=w==s[2];
 st[z]=c&&same&&ncc_dev_e7_mem(a,total,frame)&&ncc_dev_e7_reg(s)&&origin&&hp[0]==133&&op[0]==13&&op[1]==a[5]+total&&op[2]==2&&op[3]==s[1];
 ld[z]=c&&same&&ncc_dev_e7_reg(a)&&ncc_dev_e7_mem(s,total,frame)&&origin&&hp[0]==132&&op[2]==13&&op[3]==s[5]+total&&op[0]==2&&op[1]==a[1];rr[z]=c&&same&&ncc_dev_e7_reg(a)&&ncc_dev_e7_reg(s);
}
static void ncc_dev_e7_feature(const I*a,const I*b,const I*c,const I*e,I dead,float*x){for(I k=0;k<24;k++)x[k]=0.0f;x[3]=a[0]==3;x[4]=b[0]==1;x[5]=c[0]==(dead?3:1);x[6]=e[0]==(dead?1:3);const I*t=dead?c:e;x[7]=ncc_dev_e7_eq(a,t);x[8]=a[1]==t[1];x[9]=a[5]==t[5];x[10]=a[2]==t[2];x[11]=a[2]==b[2];x[12]=c[2]==e[2];if(dead){x[13]=a[3]==-1;x[14]=c[3]==-1;x[15]=a[2]==32;x[16]=a[2]==64;x[20]=1.0f;}else{x[13]=b[2]==c[2];x[14]=a[3]==-1;x[15]=e[3]==-1;x[16]=b[1]==c[1];x[17]=a[2]==32;x[18]=a[2]==64;}x[23]=1.0f;}
/* mode 0 N16 adjacent; mode 1 N17 nonadjacent; mode 2 N17 dead; mode 3 self. */
void ncc_e7_collect(I M,I mode,const I*h,const I*o,const I*count,const B*valid,const U*status,const B*pv,const U*ps,const I*entry,const B*st,const B*ld,const B*rr,B*candidate,B*legal,I*prev,float*features){I b=batch_id(),j=lane_id();if(j>=M)return;I z=b*M+j,base=b*M;const I*a=o+z*21,*s=a+7;I broad=0,ok=0,p=imax(0,j-1);
 if(mode==0){const I*pp=o+(base+p)*21;broad=j>0&&j<count[b]&&count[b]<=M&&valid[b]&&!status[b]&&pv[b]&&!ps[b]&&h[z*8]==67&&h[(base+p)*8]==67&&pp[0]==3&&pp[7]==1&&a[0]==1&&s[0]==3;ok=broad&&st[base+p]&&ld[z]&&h[(base+p)*8+1]==h[z*8+1]&&!entry[z]&&ncc_dev_e7_eq(pp,s);}
 else if(mode==3){broad=rr[z]&&ncc_dev_e7_eq(a,s);ok=broad&&!entry[z]&&a[2]==64;p=j;}
 else {broad=mode==1?ld[z]:st[z];const I*t=mode==1?s:a;I f=h[z*8+1];if(broad&&!entry[z])for(I gap=1;gap<=8;gap++){I raw=j-gap;if(raw<0)break;I k=base+raw;const I*u=o+k*21,*v=u+7;if(!st[k]||h[k*8+1]!=f||!ncc_dev_e7_eq(u,t)||(mode==1&&gap==1)||(mode==2&&entry[k]))continue;I pass=1;for(I mid=1;mid<gap;mid++){I q=base+j-mid;const I*ma=o+q*21,*mb=ma+7,*mem=st[q]?ma:mb;I disjoint=mem[5]+mem[2]/8<=t[5]||mem[5]>=t[5]+t[2]/8;I baseok=h[q*8+1]==f&&!entry[q];if(mode==1){if(!baseok||!(rr[q]||ld[q]||(st[q]&&disjoint))||((rr[q]||ld[q])&&ma[1]==v[1]))pass=0;}else if(!baseok||!(rr[q]||((st[q]||ld[q])&&disjoint)))pass=0;}if(pass){ok=1;p=raw;break;}}}
 candidate[z]=broad;legal[z]=ok;prev[z]=p;const I*pp=o+(base+p)*21;ncc_dev_e7_feature(pp,pp+7,a,s,mode==2,features+z*24);
}
/* Original collect abstains on more than 4096 broad candidates even in lookup. */
void ncc_e7_cap(I M,I K,const I*prefix,B*candidate,B*legal){I b=batch_id(),j=lane_id();if(j<M&&prefix[b*M+M-1]>K){candidate[b*M+j]=0;legal[b*M+j]=0;}}
void ncc_e7_bind(I M,I mode,const B*take,const I*prev,I*dest,I*src,I*deleted,I*stats){I b=batch_id(),j=lane_id();if(j>=M)return;I z=b*M+j;dest[z]=j*3+1;src[z]=prev[z]*3+1;if(!take[z])return;if(mode<2)ncc_ptx_atomic_add_u64((unsigned long long*)(stats+b*4+mode),1);else{I d=mode==2?prev[z]:j;ncc_ptx_atomic_or_u64((unsigned long long*)(deleted+b*M+d),1);}}
void ncc_e7_update_meta(I M,const B*take,B*ld,B*rr){I b=batch_id(),j=lane_id();if(j<M&&take[b*M+j]){ld[b*M+j]=0;rr[b*M+j]=1;}}
void ncc_e7_delete_mask(I M,I mode,const I*deleted,B*mask,I*dest,I*stats){I b=batch_id(),j=lane_id();if(j>=M)return;I z=b*M+j;mask[z]=deleted[z]!=0;dest[z]=j;if(mask[z])ncc_ptx_atomic_add_u64((unsigned long long*)(stats+b*4+mode),1);}
