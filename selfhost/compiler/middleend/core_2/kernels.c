/* Live R11 scheduling bridge. Original bank permutations, with whole-source-row ownership checks. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
static void text(B*d,I*n,const char*s){while(*s)d[(*n)++]=(B)*s++;}
static void dec(B*d,I*n,I x){B buf[24];int k=0;do{buf[k++]=(B)('0'+x%10);x/=10;}while(x);while(k)d[(*n)++]=buf[--k];}
static int phys(I x){return x==1||x==2||x==6||x==7||x==8||x==9;}
static void render(B*d,I*n,const I*h,const I*a){*n=0;text(d,n,"%");dec(d,n,h[11]);text(d,n,h[1]==32?":gr32 = COPY $":":gr64 = COPY $");I p=a[3];switch(p){case 1:text(d,n,h[1]==32?"ecx":"rcx");break;case 2:text(d,n,h[1]==32?"edx":"rdx");break;case 6:text(d,n,h[1]==32?"esi":"rsi");break;case 7:text(d,n,h[1]==32?"edi":"rdi");break;case 8:text(d,n,h[1]==32?"r8d":"r8");break;case 9:text(d,n,h[1]==32?"r9d":"r9");break;}}
static int arg(const I*h,const I*a,I C,I V){if(h[0]!=128||(h[1]!=32&&h[1]!=64)||h[2]<0||h[2]>=C||h[3]||h[4]<0||h[5]<0||h[10]!=8||h[11]<0||h[11]>=V||h[14]||h[15]||a[0]!=1||a[1]!=h[11]||a[2]!=5||!phys(a[3]))return 0;for(int j=4;j<14;j++)if(a[j])return 0;return 1;}
/* Search the existing monotonic row offset map. All instructions belonging to
 * a row must be contained in a window, and permutations must preserve row contiguity. */
static I owner(I C,const I*offset,const I*order,I j,I src){I lo=0,hi=C;while(lo<hi){I m=(lo+hi)/2;if(offset[m+1]<=j)lo=m+1;else hi=m;}return lo<C&&offset[lo]<=j&&offset[lo+1]>j&&order[lo]==src?lo:-1;}
/* Native MIR representation adapter. Exact bank match and independent dependency
 * certification are separate. Unsupported LLVM register classes/opcodes are barriers. */
#define FL (1LL<<32)
static int vreg(B*d,I*n,I id,I w){if(id<0||(w!=32&&w!=64))return 0;text(d,n,"%");dec(d,n,id);text(d,n,w==32?":gr32":":gr64");return 1;}
static void signednum(B*d,I*n,I v){unsigned long long x=(unsigned long long)v;if(v<0){text(d,n,"-");x=0-x;}B z[24];int k=0;do{z[k++]=(B)('0'+x%10);x/=10;}while(x);while(k)d[(*n)++]=z[--k];}
/* Access set: one virtual write, at most two virtual reads; fixed input
 * register and flags are separate alias domains. */
typedef struct {I w,r0,r1,flags,pr;} Acc;
static int tailzero(const I*a,int start){for(int k=start;k<14;k++)if(a[k])return 0;return 1;}
static int rvr(I v,I V){return v>=0&&v<V;}
static int adapt(B*d,I*n,const I*h,const I*a,I C,I V,Acc*z){*n=0;*z=(Acc){-1,-1,-1,0,-1};I op=h[0],w=h[1];if(h[2]<0||h[2]>=C||h[4]<0||h[5]<0||(w!=32&&w!=64))return 0;
 if(arg(h,a,C,V)){render(d,n,h,a);z->w=h[11];z->pr=a[3];return 1;}
 if(h[10]||h[14]||(h[15]&&h[15]!=FL))return 0;
 if(op==1||op==47||op==60||op==13||op==14){if(h[15]||!rvr(h[11],V)||a[0]!=1||a[1]!=h[11]||!vreg(d,n,h[11],w))return 0;z->w=h[11];
  if(op==1){if(a[2]!=1||!rvr(a[3],V)||!tailzero(a,4)||h[12]!=h[6])return 0;text(d,n," = COPY ");z->r0=a[3];return vreg(d,n,a[3],w);}
  if(op==47||op==60){if(a[2]!=4||!tailzero(a,4)||(op==47&&w!=32)||(op==60&&(w!=64||a[3]<-2147483648LL||a[3]>2147483647LL)))return 0;text(d,n,op==47?" = MOV32ri ":" = MOV64ri32 ");signednum(d,n,a[3]);return 1;}
  if(op==14){if(w!=64||a[2]!=1||a[4]!=1||a[6]!=4||!rvr(a[3],V)||!rvr(a[5],V)||!tailzero(a,8)||(a[7]!=1&&a[7]!=2&&a[7]!=4&&a[7]!=8))return 0;z->r0=a[3];z->r1=a[5];text(d,n," = LEA64r ");if(!vreg(d,n,a[3],64))return 0;text(d,n,", ");signednum(d,n,a[7]);text(d,n,", ");if(!vreg(d,n,a[5],64))return 0;text(d,n,", 0, $noreg");return 1;}
  if(w!=64||a[2]!=1||a[4]!=4||!rvr(a[3],V)||!tailzero(a,6))return 0;z->r0=a[3];text(d,n," = LEA64r ");if(!vreg(d,n,a[3],64))return 0;text(d,n,", 1, $noreg, ");signednum(d,n,a[5]);text(d,n,", $noreg");return 1;}
 if(op==50||op==51||op==63||op==64){if(w!=(op==50||op==51?32:64)||h[11]!=-1||h[15]!=FL||a[0]!=1||!rvr(a[1],V)||!tailzero(a,4))return 0;int imm=op==51||op==64;if((imm&&a[2]!=4)||(!imm&&(a[2]!=1||!rvr(a[3],V))))return 0;z->r0=a[1];z->r1=imm?-1:a[3];z->flags=1;text(d,n,op==50?"CMP32rr ":op==51?"CMP32ri ":op==63?"CMP64rr ":"CMP64ri32 ");if(!vreg(d,n,a[1],w))return 0;text(d,n,", ");if(imm)signednum(d,n,a[3]);else if(!vreg(d,n,a[3],w))return 0;text(d,n,", implicit-def $eflags");return 1;}
 return 0;}
static int independent(Acc a,Acc b){return !(a.w>=0&&(a.w==b.w||a.w==b.r0||a.w==b.r1))&&!(b.w>=0&&(b.w==a.r0||b.w==a.r1))&&!(a.flags&&b.flags);}
static int whole_rows(I C,I j,I N,const I*off,const I*u){if(u[0]<0||u[N-1]>=C||off[u[0]]!=j||off[u[N-1]+1]!=j+N)return 0;/* Singleton rows may be separated by empty rows. Their permutation preserves all offsets. */
 int singleton=1;for(int k=0;k<N;k++)if(off[u[k]+1]-off[u[k]]!=1)singleton=0;
 if(singleton)return 1;for(int k=1;k<N;k++)if(u[k]!=u[k-1]&&u[k]!=u[k-1]+1)return 0;return 1;}
static int perm_rows(I N,const I*u,const I*v){for(int k=0;k<N;k++){int first=1;for(int l=0;l<k;l++)if(u[v[l]]==u[v[k]])first=0;if(!first){if(!k||u[v[k-1]]!=u[v[k]]||v[k-1]+1!=v[k])return 0;}else if(v[k]&&u[v[k]-1]==u[v[k]])return 0;}return 1;}
void ncc_bb_clear(I*stats){if(!batch_id()&&lane_id()<4)stats[lane_id()]=0;}
void ncc_bb_prepare(I C,I O,I V,I N,const I*count,const U*prod,const U*mir,const I*h,const I*a,const I*order,const I*off,const I*perm,I*cnt,I*len,B*raw,float*extra,I*cert,I*owners,I*stats){I site=batch_id();if(lane_id())return;I b=site/O,j=site%O;cnt[site]=0;for(int k=0;k<N;k++){len[site*N+k]=0;owners[site*N+k]=-1;}for(int k=0;k<8;k++)extra[site*8+k]=0;for(int k=0;k<18;k++)cert[site*18+k]=0;
 if(prod[b]||mir[b]||count[b]<N||count[b]>O||j+N>count[b])return;Acc z[4];const I*p=h+site*16;
 for(int k=0;k<N;k++){const I*q=p+k*16,*x=a+(site+k)*14;if(q[4]!=p[4]||q[5]!=p[5]||!adapt(raw+(site*N+k)*192,len+site*N+k,q,x,C,V,z+k))return;I u=owner(C,off+b*(C+1),order+b*C,j+k,q[2]);if(u<0)return;owners[site*N+k]=u;}
 const I*u=owners+site*N;if(!whole_rows(C,j,N,off+b*(C+1),u))return;
 int any=0;for(int id=1;id<18;id++){const I*v=perm+id*4;int seen=0,ok=1;for(int k=0;k<N;k++){if(v[k]<0||v[k]>=N||(seen&(1<<v[k]))){ok=0;break;}seen|=1<<v[k];}for(int k=N;k<4;k++)if(v[k]!=-1)ok=0;if(!ok||!perm_rows(N,u,v))continue;for(int k=0;k<N;k++)for(int l=k+1;l<N;l++)if(v[k]>v[l]&&!independent(z[v[k]],z[v[l]]))ok=0;cert[site*18+id]=ok;any|=ok;}
 if(!any)return;cnt[site]=N;extra[site*8]=(float)N/16.0f;ncc_ptx_atomic_add_u64((unsigned long long*)stats,1);}
void ncc_bb_propose(I O,I N,const I*cnt,const I*compatible,const I*ids,const U*status,I*proposal,I*stats){I b=batch_id(),j=lane_id();if(j>=O)return;I s=b*O+j;proposal[s]=0;if(cnt[s]!=N||status[s])return;int any=0;for(int k=1;k<18;k++)any|=compatible[s*18+k]!=0;if(any)ncc_ptx_atomic_add_u64((unsigned long long*)stats+1,1);for(int k=0;k<4;k++){I id=ids[s*4+k];if(id>0&&id<18){proposal[s]=id;ncc_ptx_atomic_add_u64((unsigned long long*)stats+2,1);break;}}}
/* Parallel prefix of finite cooldown-state transducers. Each proposal
 * consumes N rows if the incoming cooldown is zero. Function composition
 * is associative; its exclusive prefix exactly reproduces leftmost greedy
 * selection for both two- and four-row bank windows. */
static int cooldown(I f,int v){return (int)((f>>(2*v))&3);}
void ncc_bb_pick_init(I O,I N,const I*proposal,I*out){I b=batch_id(),j=lane_id();if(j>=O)return;I q=b*O+j,f=0;for(int k=0;k<N;k++){I v=k?k-1:proposal[q]?N-1:0;f|=v<<(2*k);}out[q]=f;}
void ncc_bb_pick_compose(I O,I N,I step,const I*in,I*out){I b=batch_id(),j=lane_id();if(j>=O)return;I q=b*O+j,f=in[q];if(j>=step){I prev=in[q-step],result=0;for(int k=0;k<N;k++)result|=(I)cooldown(f,cooldown(prev,k))<<(2*k);f=result;}out[q]=f;}
void ncc_bb_pick(I O,I N,const I*proposal,const I*prefix,I*pick){I b=batch_id(),j=lane_id();if(j>=O)return;I q=b*O+j;pick[q]=(!j||!cooldown(prefix[q-1],0))?proposal[q]:0;}
void ncc_bb_apply(I C,I O,I N,const I*pick,const I*owners,const I*perm,I*h,I*a,I*order,I*off,I*stats){I b=batch_id(),j=lane_id();if(j+N>O)return;I s=b*O+j,id=pick[s];if(id<=0||id>=18)return;I u[4],v[4],hh[64],aa[56];const I*p=perm+id*4;for(int k=0;k<N;k++){u[k]=owners[s*N+k];if(u[k]<0||u[k]>=C||p[k]<0||p[k]>=N)return;v[k]=order[b*C+u[k]];for(int l=0;l<16;l++)hh[k*16+l]=h[(s+k)*16+l];for(int l=0;l<14;l++)aa[k*14+l]=a[(s+k)*14+l];}
 /* Each selected interval has disjoint complete rows. Do not write the end
  * offset, shared with the next interval, which is unchanged. */
 /* The immutable owner window proves singleton rows without reading offsets that an adjacent selected window may update. */
 int singleton=1;for(int k=1;k<N;k++)if(u[k]==u[k-1])singleton=0;
 I row=u[0];for(int k=0;k<N;k++){for(int l=0;l<16;l++)h[(s+k)*16+l]=hh[p[k]*16+l];for(int l=0;l<14;l++)a[(s+k)*14+l]=aa[p[k]*14+l];if(!k||u[p[k]]!=u[p[k-1]]){if(singleton){order[b*C+u[k]]=v[p[k]];}else{order[b*C+row]=v[p[k]];off[b*(C+1)+row]=j+k;row++;}}}ncc_ptx_atomic_add_u64((unsigned long long*)stats+3,1);}
