#include "legacy/e17_history/native_e2/device.h"
/* Original R6 contract, bounded per-function packet. No change to bank/model. */
#define CAP 64
static I scalar(I op,I w){return op==128||op==12||op==(w==32?47:60)||op==(w==32?52:65)||op==(w==32?53:66)||(op>=(w==32?54:67)&&op<=(w==32?59:72))||(op>=94&&op<=96);}
void ncc_bn_r6_meta(I O,I V,I F,const I*count,const I*h,const I*a,const I*owner,const I*bank,const I*width,const I*begin,const I*end,const U*prod,const U*ms,const U*rs,I*meta){I f=batch_id();if(lane_id()||f>=F)return;I *m=meta+f*3;m[0]=m[1]=m[2]=0;if(prod[0]||ms[0]||rs[0]||count[0]<1||count[0]>O)return;I lo=O,hi=0,k=-1,w=0,ok=1,argc=0,ret=0,regs=0;for(I j=0;j<count[0];j++){const I*p=h+j*16,*q=a+j*14;if(p[5]!=f)continue;lo=imin(lo,j);hi=imax(hi,j+1);if(k<0)k=p[4];if(k!=p[4])ok=0;if(p[0]==12){ret++;if(p[11]!=-1||q[0]!=1||q[2]!=5||q[3]!=0)ok=0;}else {I d=p[11];if(d<0||d>=V||owner[d]!=f||bank[d]||width[d]!=p[1]||begin[d]!=j||end[d]<j||end[d]>=count[0]){ok=0;continue;}if(!w)w=p[1];if(p[1]!=w||(w!=32&&w!=64)||!scalar(p[0],w)||q[0]!=1||q[1]!=d)ok=0;if(p[0]==128){argc++;if(q[2]!=5||(q[3]!=6&&q[3]!=7))ok=0;else regs|=1LL<<q[3];}else if(p[0]==(w==32?47:60)){if(q[2]!=4)ok=0;}else if(!(p[10]&64)||q[2]!=1||((p[0]==(w==32?52:65)||p[0]==(w==32?53:66))?q[4]!=0:q[4]!=1))ok=0;}
 for(I z=0;z<7;z++){I kind=q[z*2],v=q[z*2+1];if(kind==1){if(v<0||v>=V||owner[v]!=f||bank[v]||begin[v]>j||end[v]<j)ok=0;}else if(kind!=0&&kind!=4&&kind!=5)ok=0;}}
 if(!ok||argc!=2||regs!=192||ret!=1||hi<=lo||hi-lo>CAP||h[(hi-1)*16]!=12)return;
 for(I j=lo;j<hi;j++)if(h[j*16+5]!=f)return;
 m[0]=lo;m[1]=hi-lo;m[2]=w;}
void ncc_bn_r6_pack(I O,I V,const I*meta,const I*h,const I*a,const I*home,const I*begin,const I*end,I*ph,I*pa,I*valid,I*hh,I*bb,I*ee,I*active,I*width,I*map){I f=batch_id(),j=lane_id();if(j>=CAP)return;I z=f*CAP+j,lo=meta[f*3],n=meta[f*3+1],w=meta[f*3+2];I *p=ph+z*16,*q=pa+z*14;for(I t=0;t<16;t++)p[t]=0;for(I t=0;t<14;t++)q[t]=0;valid[z]=active[z]=0;hh[z]=-2;bb[z]=0x7fffffffffffffffLL;ee[z]=0;width[z]=0;map[z]=-1;if(j>=n)return;const I *src=h+(lo+j)*16,*args=a+(lo+j)*14;for(I t=0;t<16;t++)p[t]=src[t];for(I t=0;t<14;t++)q[t]=args[t];I d=src[11];p[2]=j;p[4]=p[5]=0;p[11]=d<0?-1:j;for(I t=0;t<7;t++)if(q[2*t]==1)q[2*t+1]=begin[q[2*t+1]]-lo;valid[z]=1;if(d>=0){active[z]=1;hh[z]=home[d];bb[z]=begin[d]-lo;ee[z]=end[d]-lo;width[z]=w;map[z]=d;}}
/* Original R6 cost/legality gate runs before this commit. Each eligible value
 * has one unique defining row and one output writer. */
void ncc_bn_r6_commit(I V,const I*map,const I*choice,I*home,I*stats){I f=batch_id(),j=lane_id();if(j>=CAP)return;I z=f*CAP+j,d=map[z];if(d<0||d>=V)return;I x=choice[z];if(x!=home[d]){home[d]=x;ncc_ptx_atomic_add_u64((unsigned long long*)stats+1,1);}if(!j)ncc_ptx_atomic_add_u64((unsigned long long*)stats,1);}
/* E7 native row edits can change regional boundary assumptions. Only the
 * affected functions are withheld from the later regional byte splice. */
void ncc_bn_changed(I M,I F,const I*n,const I*oldh,const I*olda,const I*h,const I*a,const unsigned char*valid,I*changed){I j=lane_id();if(j>=M||j>=n[0]||!valid[0])return;I f=oldh[j*8+1];if(f<0||f>=F)return;I diff=0;for(I t=0;t<8;t++)diff|=oldh[j*8+t]!=h[j*8+t];for(I t=0;t<21;t++)diff|=olda[j*21+t]!=a[j*21+t];if(diff)ncc_ptx_atomic_or_u64((unsigned long long*)changed+f,1);}
void ncc_bn_mask_region(I Q,I F,const I*meta,const I*changed,I*length){I q=lane_id();if(q>=Q||!length[q])return;I f=meta[q*7+1];if(f<0||f>=F||changed[f])length[q]=0;}
/* Protect exactly the SSA identities consumed by generated region graphs,
 * including constants and leaves. Other same-function definitions may be
 * eliminated by the existing independent R11 certificate. */
void ncc_bn_protect(I S,I Q,I C,const I*reason,const int*count,const I*ids,const I*length,I*guard){I q=lane_id();if(q>=Q||reason[q]!=1||length[q]<=0)return;int n=count[q];if(n<1||n>C)return;for(int k=0;k<n-1;k++){I v=ids[q*C+k];if(v>=0&&v<S)ncc_ptx_atomic_or_u64((unsigned long long*)guard+v,1);}}
void ncc_bn_defuse_guard(I O,I S,const I*count,const I*h,const I*guard,I*cert,I*bind,I*stats){I j=lane_id();if(j>=O||j>=count[0])return;I row=h[j*16+2],d=h[j*16+11];if(row>=0&&row<S&&d>=0&&d<S&&!guard[row]&&!guard[d])return;I had=0;for(I k=0;k<6;k++){had|=cert[j*6+k]!=0;cert[j*6+k]=0;bind[j*6+k]=-1;}if(had)ncc_ptx_atomic_add_u64((unsigned long long*)stats+1,~0ull);}
