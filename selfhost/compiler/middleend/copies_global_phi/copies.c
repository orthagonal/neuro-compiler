#include "legacy/e17_history/native_e2/device.h"
/* G2C original 8-copy acyclic schedule and 145-parameter gain head.
 * Each lane certifies one independent edge block. No layout/CFG changes. */
#define W 8
static int locok(I x){return (x>=0&&x<16&&x!=4&&x!=5&&x!=10&&x!=11)||(x>=32&&(x-32)%8==0);}
static I location(I h,I r){return h>=0?h:r+32;}
static int oldrow(const I*h,const I*a,I j,I op,I d,I s,I w,I block,I fn){const I*p=h+16*j,*q=a+14*j;return p[0]==op&&p[1]==w&&p[2]==-1&&p[4]==block&&p[5]==fn&&p[11]==(d>=32?-1:d)&&p[10]==(op==132?1:2)&&q[0]==(d>=32?13:2)&&q[1]==(d>=32?d-32:d)&&q[2]==(s>=32?13:2)&&q[3]==(s>=32?s-32:s)&&!(q[4]|q[5]|q[6]|q[7]|q[8]|q[9]|q[10]|q[11]|q[12]|q[13]);}
static void newrow(I*h,I*a,I j,I op,I d,I s,I w){I*p=h+16*j,*q=a+14*j;p[0]=op;p[1]=w;p[11]=d>=32?-1:d;p[10]=op==132?1:op==133?2:0;p[14]=p[15]=0;for(I k=0;k<14;k++)q[k]=0;q[0]=d>=32?13:2;q[1]=d>=32?d-32:d;q[2]=s>=32?13:2;q[3]=s>=32?s-32:s;}
static int net_take(const float*w,const float*x){float sum=w[144];for(int j=0;j<16;j++){float z=w[112+j];for(int k=0;k<7;k++)z+=w[j*7+k]*x[k];sum+=w[128+j]*(z>0?z:0);}return sum>0;}
void ncc_bo_copy_broad(I K,I G,const I*c,const I*off,const unsigned char*valid,const U*status,I*n){I e=lane_id();if(e<G&&e<c[5]&&valid[0]&&!status[0]&&off[K+e+1]-off[K+e]>2)ncc_ptx_atomic_add_u64((unsigned long long*)n,1);}
void ncc_bo_copy_edges(I C,I V,I K,I G,I P,I R,I F,I H,const I*c,const I*rows,const I*phi,const I*edges,const I*home,const I*owner,const I*bank,const I*width,const I*record,const I*frame,const unsigned char*mask,const I*off,const I*functions,const I*count,const unsigned char*valid,const U*status,const I*broad,const float*net,I*h,I*a,I*dead){
 I e=lane_id();if(e>=G||e>=c[5]||!valid[0]||status[0]||*broad>256||c[4]<0||c[4]>P)return;I block=K+e,lo=off[block],hi=off[block+1],fn=functions[block];if(lo<0||hi>H||hi>*count||hi-lo<=2||fn<0||fn>=F)return;
 I d[W],s[W],w[W],tmp[W],order[W],n=0;I pred=edges[2*e],dest=edges[2*e+1];
 for(I k=0;k<c[4];k++){if(!mask[k])continue;I dv=phi[3*k],sv=phi[3*k+2];if(dv<0||dv>=C||sv<0||sv>=C)return;if(phi[3*k+1]!=pred||rows[7*dv+2]!=dest)continue;if(mask[k]!=1)return;if(n>=W||owner[dv]!=fn||owner[sv]!=fn||bank[dv]||bank[sv]||width[dv]!=width[sv]||(width[dv]!=32&&width[dv]!=64))return;I dh=home[dv],sh=home[sv],dr=record[dv],sr=record[sv],tr=record[V+C+k];if(dh< -1||sh< -1||dh>=16||sh>=16||(dh<0&&(dr<0||dr+8>frame[fn]))||(sh<0&&(sr<0||sr+8>frame[fn]))||tr<0||tr+8>frame[fn])return;d[n]=location(dh,dr);s[n]=location(sh,sr);w[n]=width[dv];tmp[n]=tr+32;if(!locok(d[n])||!locok(s[n])||tmp[n]%8||(d[n]==s[n]&&d[n]<32&&w[n]==32))return;n++;}
 if(n<2)return;I md=0,ms=0,mm=0,same=0,deps=0,w32=0;for(I j=0;j<n;j++){md+=d[j]>=32;ms+=s[j]>=32;mm+=d[j]>=32&&s[j]>=32;same+=d[j]==s[j];w32+=w[j]==32;for(I k=0;k<n;k++){if(tmp[j]==d[k]||tmp[j]==s[k]||(j!=k&&(tmp[j]==tmp[k]||d[j]==d[k])))return;deps+=j!=k&&d[j]==s[k];}}
 I pos=lo;for(I j=0;j<n;j++){if(s[j]>=32){if(pos>=hi-1||!oldrow(h,a,pos++,132,10,s[j],w[j],block,fn))return;}if(pos>=hi-1||!oldrow(h,a,pos++,133,tmp[j],s[j]>=32?10:s[j],w[j],block,fn))return;}
 for(I j=0;j<n;j++){if(pos>=hi-1||!oldrow(h,a,pos++,132,d[j]>=32?10:d[j],tmp[j],w[j],block,fn))return;if(d[j]>=32){if(pos>=hi-1||!oldrow(h,a,pos++,133,d[j],10,w[j],block,fn))return;}}
 if(pos!=hi-1||h[16*pos]!=10||h[16*pos+2]!=-1||h[16*pos+4]!=block||h[16*pos+5]!=fn||a[14*pos]!=3||a[14*pos+1]!=dest)return;
 I rem=(1LL<<n)-1,nn=0;for(I t=0;t<n;t++){I ready=0;for(I j=0;j<n;j++)if(rem&(1LL<<j)){I ok=1;for(I k=0;k<n;k++)if(k!=j&&(rem&(1LL<<k))&&d[j]==s[k])ok=0;if(ok){ready|=1LL<<j;order[nn++]=j;}}if(!ready)break;rem&=~ready;}if(rem)return;
 I countnew=0;for(I j=0;j<n;j++)if(d[j]!=s[j])countnew+=1+(d[j]>=32&&s[j]>=32);if(countnew>=hi-lo-1)return;
 float f[7]={(float)n/8,(float)md/n,(float)ms/n,(float)mm/n,(float)same/n,(float)deps/n,(float)w32/n};if(!net_take(net,f))return;
 pos=lo;for(I k=0;k<n;k++){I j=order[k];if(d[j]==s[j])continue;if(s[j]>=32&&d[j]>=32){newrow(h,a,pos++,132,10,s[j],w[j]);newrow(h,a,pos++,133,d[j],10,w[j]);}else newrow(h,a,pos++,s[j]>=32?132:d[j]>=32?133:134,d[j],s[j],w[j]);}for(I j=pos;j<hi-1;j++)dead[j]=1;
}
void ncc_bo_copy_compact(I H,const I*n,const I*dead,const I*prefix,const I*h,const I*a,I*oh,I*oa){I j=lane_id();if(j>=H||j>=*n||dead[j])return;I z=j-prefix[j];for(I k=0;k<16;k++)oh[16*z+k]=h[16*j+k];for(I k=0;k<14;k++)oa[14*z+k]=a[14*j+k];}
void ncc_bo_copy_offsets(I H,I blocks,const I*prefix,I*off,I*n){I j=lane_id();if(j<=blocks){I x=off[j];if(x>=0&&x<=H)off[j]=x-(x?prefix[x-1]:0);}if(!j)*n-=prefix[H-1];}
