/* Live R13 exact-source adapter. Four original source graph contracts, not
 * arbitrary LLVM IR. Admission proves actual ResidentSSA corresponds to the
 * frozen graph, including memory token order, scalar stack privacy, reachable
 * block shape and edges. Original normalized matcher + neural selector must
 * return exactly an independently certified target. No sampled proof. */
#include "legacy/e17_history/native_e2/device.h"
#include "../../b3/ops.h"
typedef unsigned char B;
#define META 16
static I tywidth(I t){return t==6||t==7?32:t==8||t==9?64:0;}
static int scalarptr(I p,I t){return p==16+t||p==16777216+t;}
static int nargs(const I*a,I n,I x,I y){for(I k=0;k<32;k++)if(a[k]!=(k==0&&n>=1?x:k==1&&n>=2?y:-1))return 0;return 1;}
static int ntarget(const I*t,I a,I b){return t[0]==a&&t[1]==b;}
/* m: pattern, entry, ret, arg0, slot, store, load, memroot, literal,
 * cmp, branch, cbranch, memphi, b1, b2, arg1. */
void ncc_bw_r13_discover(I C,I K,I E,I G,I P,I F,const I*counts,const I*rows,const I*args,const I*mem,const I*targets,const I*order,const I*edges,const I*blocks,const I*phi,const B*live,const B*reach,const U*producer,I*meta){
 I f=lane_id();if(f>=F)return;I*m=meta+f*META;for(I j=0;j<META;j++)m[j]=-1;
 I n=counts[0],nl=counts[1],nb=counts[2],ne=counts[3],np=counts[4],ng=counts[5],nf=counts[7];if(*producer||f>=nf||nf>F||n<1||n>C||nl<0||ne<0||ne>E||nl+ne!=n||nb<1||nb>K||np<0||np>P||ng<0||ng>G)return;
 I entry=-1,bl[3]={-1,-1,-1},bc=0;for(I k=0;k<nb;k++)if(blocks[4*k]==f&&reach[k]){if(bc==3)return;bl[bc++]=k;if(blocks[4*k+2]){if(entry>=0)return;entry=k;}}
 if(entry<0||bc<1)return;
 I a0=-1,a1=-1,slot=-1,st=-1,ld=-1,rt=-1,root=-1,c=-1,cmp=-1,br=-1,cb=-1,mp=-1;
 I spos=-1,tpos=-1,lpos=-1,rpos=-1,apos=-1,a1pos=-1,cpos=-1,epos=-1,brpos=-1,cbpos=-1,mpos=-1;
 I nr=0;for(I j=0;j<n;j++){if(!live[j]||rows[7*j+3]!=f)continue;I b=rows[7*j+2];if(b<0||b>=nb||blocks[4*b]!=f||!reach[b])return;nr++;}
 I seen=0;for(I k=0;k<n;k++){I j=k<nl?k:order[k-nl];if(j<0||j>=n)return;if(!live[j]||rows[7*j+3]!=f)continue;seen++;
  const I*r=rows+7*j,*a=args+32*j,*t=targets+2*j;I op=r[0],type=r[1],b=r[2];if(op!=OP_br&&op!=OP_cbr&&!ntarget(t,-1,-1))return;
  if(op==OP_arg){if(b!=entry||!tywidth(type)||!nargs(a,0,0,0)||mem[j]!=-1)return;if(r[5]==0&&a0<0){a0=j;apos=k;}else if(r[5]==1&&a1<0){a1=j;a1pos=k;}else return;}
  else if(op==OP_mem_start){if(root>=0||type!=1||b!=entry||!nargs(a,0,0,0)||mem[j]!=-1)return;root=j;mpos=k;}
  else if(op==OP_alloca){if(slot>=0||r[5]!=1||!nargs(a,0,0,0))return;slot=j;spos=k;}
  else if(op==OP_store){if(st>=0||type!=1)return;st=j;tpos=k;}
  else if(op==OP_load){if(ld>=0||!tywidth(type))return;ld=j;lpos=k;}
  else if(op==OP_ret){if(rt>=0)return;rt=j;rpos=k;}
  else if(op==OP_const){if(c>=0||!tywidth(type)||!nargs(a,0,0,0)||mem[j]!=-1)return;c=j;cpos=k;}
  else if(op==OP_eq){if(cmp>=0||b!=entry||(type!=12&&type!=6&&type!=7))return;cmp=j;epos=k;}
  else if(op==OP_br){if(br>=0||!nargs(a,0,0,0)||t[1]!=-1)return;br=j;brpos=k;}
  else if(op==OP_cbr){if(cb>=0||b!=entry)return;cb=j;cbpos=k;}
  else if(op==OP_phi){if(mp>=0||type!=1||!nargs(a,0,0,0)||mem[j]!=-1)return;mp=j;}
  else return;
 }
 if(seen!=nr||a0<0||rt<0||apos<0)return;
 I aty=rows[a0*7+1],w=tywidth(aty),pattern=-1,b1=-1,b2=-1;
 /* Check every actual CFG edge for this function; no hidden successor or
  * predecessor may be silently dropped by the later transaction. */
 I ec=0;for(I j=0;j<ng;j++){I a=edges[2*j],b=edges[2*j+1];if(a<0||a>=nb||b<0||b>=nb||blocks[4*a]!=blocks[4*b])return;if(blocks[4*a]==f)ec++;}
 if(bc==1&&ec==0&&root>=0&&a1<0&&slot>=0&&st>=0&&ld>=0&&c<0&&cmp<0&&br<0&&cb<0&&mp<0){
  if(!scalarptr(rows[slot*7+1],aty)||rows[ld*7+1]!=aty||!nargs(args+st*32,2,slot,a0)||!nargs(args+ld*32,1,slot,0)||!nargs(args+rt*32,1,ld,0))return;
  if(mpos>=tpos||apos>=tpos||spos>=tpos||tpos>=lpos||lpos>=rpos||mem[st]!=root||mem[ld]!=st||(mem[rt]!=-1&&mem[rt]!=st&&mem[rt]!=ld&&mem[rt]!=root)||(mem[slot]!=-1&&mem[slot]!=root))return;
  pattern=w==64?0:1; /* original R13 136 / 155 */
 }else if(bc==2&&ec==1&&a1>=0&&w==64&&tywidth(rows[a1*7+1])==64&&slot<0&&st<0&&ld<0&&c>=0&&cmp<0&&br>=0&&cb<0&&mp<0){
  b1=targets[2*br];if(b1<0||b1>=nb||b1==entry||rows[br*7+2]!=entry||rows[rt*7+2]!=b1||!reach[b1]||blocks[b1*4]!=f||tywidth(rows[c*7+1])!=64||rows[c*7+5]!=-769974921742649141LL||!nargs(args+rt*32,1,c,0)||cpos>=rpos||apos>=rpos||a1pos>=rpos||brpos>=rpos||(mem[br]!=-1&&mem[br]!=root)||(mem[rt]!=-1&&mem[rt]!=root))return;
  I hit=0;for(I j=0;j<ng;j++)hit+=edges[2*j]==entry&&edges[2*j+1]==b1;if(hit!=1)return;pattern=2; /* original 241 */
 }else if(bc==3&&ec==3&&a1<0&&w==64&&slot<0&&st<0&&ld<0&&c>=0&&cmp>=0&&br>=0&&cb>=0){
  b1=targets[2*cb];b2=targets[2*cb+1];if(b1<0||b1>=nb||b2<0||b2>=nb||b1==b2||b1==entry||b2==entry||!reach[b1]||!reach[b2]||blocks[4*b1]!=f||blocks[4*b2]!=f||rows[br*7+2]!=b1||targets[2*br]!=b2||rows[rt*7+2]!=b2||rows[c*7+2]!=entry||tywidth(rows[c*7+1])!=64||rows[c*7+5]!=0||!nargs(args+cmp*32,2,a0,c)||!nargs(args+cb*32,1,cmp,0)||!nargs(args+rt*32,1,a0,0)||apos>=epos||cpos>=epos||epos>=cbpos||cbpos>=rpos||brpos>=rpos)return;
  if((mem[cmp]!=-1&&mem[cmp]!=root)||(mem[cb]!=-1&&mem[cb]!=root)||(mem[br]!=-1&&mem[br]!=root)||(mem[rt]!=-1&&mem[rt]!=root&&mem[rt]!=mp))return;
  I x=0,y=0,z=0;for(I j=0;j<ng;j++){I a=edges[2*j],b=edges[2*j+1];x+=a==entry&&b==b1;y+=a==entry&&b==b2;z+=a==b1&&b==b2;}if(x!=1||y!=1||z!=1)return;
  if(mp>=0&&rows[mp*7+2]!=b2)return;pattern=3; /* original 323 / cross 729 */
 }else return;
 /* Phi records of dead rows may be carried by the original finalizer. Live
  * memory phi is legal only if every incoming token is the same root and
  * exact predecessor coverage is present. Reject any cross-function use. */
 I p0=0,p1=0;for(I j=0;j<np;j++){I d=phi[3*j],p=phi[3*j+1],v=phi[3*j+2];if(d<0||d>=n||p<0||p>=nb||v<0||v>=n)return;if(rows[7*d+3]!=f){if(rows[7*v+3]==f)return;continue;}if(!live[d])continue;if(d!=mp||v!=root)return;p0+=p==entry;p1+=p==b1;if(p!=entry&&p!=b1)return;}
 if(mp>=0&&(root<0||p0!=1||p1!=1))return;
 for(I j=0;j<n;j++)if(live[j]&&rows[j*7+3]!=f){for(I k=0;k<32;k++){I x=args[j*32+k];if(x>=0&&(x>=n||rows[x*7+3]==f))return;}I x=mem[j];if(x>=0&&(x>=n||rows[x*7+3]==f))return;}
 m[0]=pattern;m[1]=entry;m[2]=rt;m[3]=a0;m[4]=slot;m[5]=st;m[6]=ld;m[7]=root;m[8]=c;m[9]=cmp;m[10]=br;m[11]=cb;m[12]=mp;m[13]=b1;m[14]=b2;m[15]=a1;
}
/* Exact normalized graph match has already proved the row binding. The
 * query/feature arrays are the verbatim historical serialization of that
 * graph, not a proxy or separately trained classifier. */
void ncc_bw_r13_queries(I F,I L,const I*meta,const I*query,const I*kind,const I*len,const float*features,I*q,I*k,I*n,float*f){I b=batch_id(),j=lane_id();if(b>=F)return;I p=meta[b*META];if(j<L){q[b*L+j]=p>=0?query[p*L+j]:0;k[b*L+j]=p>=0?kind[p*L+j]:0;}if(j<256)f[b*256+j]=p>=0?features[p*256+j]:0;if(!j)n[b]=p>=0?len[p]:-1;}
void ncc_bw_r13_gate(I F,I M,const I*meta,const I*choice,const I*out,const I*n,const I*expect,const I*len,const I*alt,const I*altlen,I*accepted){I f=lane_id();if(f>=F)return;accepted[f]=0;I p=meta[f*META];if(p<0||p>=4||choice[f]<0||n[f]<=0||n[f]>M)return;int a=n[f]==len[p],b=n[f]==altlen[p];for(I j=0;j<M;j++){a&=out[f*M+j]==expect[p*M+j];b&=out[f*M+j]==alt[p*M+j];}accepted[f]=a?1:b?2:0;}
/* Stable IDs: compact only edge/phi records for accepted CFG transactions.
 * In-place stable compaction is a single device transaction, never CPU. */
void ncc_bw_r13_tables(I F,I G,I P,I K,I C,I*counts,const I*rows,const I*blocks,const I*meta,const I*accepted,I*edges,I*phi){if(lane_id())return;I ng=counts[5],np=counts[4];if(ng<0||ng>G||np<0||np>P)return;I w=0;for(I j=0;j<ng;j++){I a=edges[2*j],f=a>=0&&a<K?blocks[4*a]:-1;if(f>=0&&f<F&&accepted[f]&&meta[f*META]>=2)continue;edges[2*w]=edges[2*j];edges[2*w+1]=edges[2*j+1];w++;}counts[5]=w;for(I j=w;j<ng;j++)edges[2*j]=edges[2*j+1]=-1;w=0;for(I j=0;j<np;j++){I d=phi[3*j],f=d>=0&&d<C?rows[7*d+3]:-1;if(f>=0&&f<F&&accepted[f]&&meta[f*META]>=2)continue;for(I t=0;t<3;t++)phi[3*w+t]=phi[3*j+t];w++;}counts[4]=w;for(I j=w;j<np;j++)for(I t=0;t<3;t++)phi[3*j+t]=-1;}
void ncc_bw_r13_rows(I C,I K,I F,const I*counts,I*rows,I*args,I*mem,B*live,B*active,const I*blocks,B*reach,const I*meta,const I*accepted){I j=lane_id();if(j<K&&j<counts[2]){I f=blocks[4*j];if(f>=0&&f<F&&accepted[f]&&meta[f*META]>=2&&j!=meta[f*META+1])reach[j]=0;}if(j>=C||j>=counts[0])return;I f=rows[7*j+3];if(f<0||f>=F||!accepted[f])return;const I*m=meta+f*META;I p=m[0];if(p<2){if(j==m[4]||j==m[5]||j==m[6]){live[j]=active[j]=0;}else if(j==m[2]){args[32*j]=m[3];if(mem[j]>=0)mem[j]=m[7];}return;}
 if(j==m[2]){rows[7*j+2]=m[1];if(mem[j]>=0)mem[j]=m[7];}
 else if(j==m[8]&&(p==2||(p==3&&accepted[f]==2))){rows[7*j+2]=m[1];}
 else if(j==m[9]&&p==3&&accepted[f]==2){rows[7*j+2]=m[1];}
 else if(j!=m[3]&&j!=m[7]&&j!=m[15])live[j]=active[j]=0;
}
