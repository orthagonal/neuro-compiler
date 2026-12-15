/* Restricted inline boundary adapter, not a new optimizer. The R19 code
 * stream is trusted output of E11; only its final RET is removed. E2 homes
 * are callee-saved GPRs or private RBP-relative spill slots. All expanded
 * nodes must be exclusive, contiguous, same-block pure scalar definitions.
 * Existing machine row identities remain intact for branch relaxation. */
#include "legacy/e17_history/native_e2/device.h"
#include "../../b3/ops.h"
typedef unsigned char Byte;
static int ncc_dev_e12_op(int x){return x==OP_add||x==OP_sub||x==OP_mul||x==OP_and||x==OP_or||x==OP_xor||x==OP_shl||x==OP_lshr||x==OP_ashr;}
static void ncc_dev_e12_min(I*p,I x){unsigned long long a=(unsigned long long)*p;while(a>(unsigned long long)x){unsigned long long z=ncc_ptx_atomic_cas_u64((unsigned long long*)p,a,(unsigned long long)x);if(z==a)return;a=z;}}
static void ncc_dev_e12_max(I*p,I x){unsigned long long a=(unsigned long long)*p;while(a<(unsigned long long)x){unsigned long long z=ncc_ptx_atomic_cas_u64((unsigned long long*)p,a,(unsigned long long)x);if(z==a)return;a=z;}}
static int ncc_dev_e12_home(I h){return h==3||h==12||h==13||h==14||h==15;}
static int ncc_dev_e12_pop(I x){int n=0;while(x){n++;x&=x-1;}return n;}
/* result and candidate slots have the same stable E11 slot indices. */
void ncc_e12_zero(I N,I*out){I j=lane_id();if(j<N)out[j]=0;}
void ncc_e12_scatter(I Q,int C,int G,const U*eligible,const I*slot,const Byte*code,const int*len,I*outlen,Byte*out){I j=lane_id();if(j>=G||!eligible[j])return;I q=slot[j];int n=len[j],s=C*64;if(q<0||q>=Q||n<1||n>s||code[j*s+n-1]!=195)return;outlen[q]=n;for(int k=0;k<n;k++)out[q*s+k]=code[j*s+k];}
void ncc_e12_init(I S,I M,I*first,I*last,I*targeted,I*winner){I j=lane_id();if(j<S){first[j]=M;last[j]=0;}if(j<M){targeted[j]=0;winner[j]=0;}}
/* Existing E2 lowerer records physical task id in header[2], whose source
 * row is phys_header[2]. Use half-open min/max; no count read by host. */
void ncc_e12_map(I S,I M,I N,I H,const I*mc,const I*pc,const I*h,const I*ph,const I*target,const Byte*valid,I*first,I*last,I*targeted){I j=lane_id();if(j>=M||!valid[0]||mc[0]<0||mc[0]>M||pc[0]<0||pc[0]>H||j>=mc[0])return;I t=target[j];if(t>=0&&t<mc[0])ncc_ptx_atomic_or_u64((unsigned long long*)(targeted+t),1);I p=h[j*8+2];if(p<0||p>=N||p>=pc[0])return;I s=ph[p*16+2];if(s<0||s>=S)return;ncc_dev_e12_min(first+s,j);ncc_dev_e12_max(last+s,j+1);}
/* Boundary MOVs only; no optimization decisions beyond profitability. */
static int ncc_dev_e12_rr(Byte*p,int w,int d,int s){int n=0,rex=64+(w==64)*8+(s>=8)*4+(d>=8);if(rex!=64)p[n++]=rex;p[n++]=137;p[n++]=192+8*(s&7)+(d&7);return n;}
static int ncc_dev_e12_mem(Byte*p,int w,int r,I off,int store){int n=0,rex=64+(w==64)*8+(r>=8)*4;int small=off>=-128&&off<=127;if(rex!=64)p[n++]=rex;p[n++]=store?137:139;p[n++]=(small?64:128)+8*(r&7)+5;p[n++]=(Byte)off;if(!small){p[n++]=(Byte)(off>>8);p[n++]=(Byte)(off>>16);p[n++]=(Byte)(off>>24);}return n;}
static int ncc_dev_e12_mov(Byte*p,int w,int r,I home,I rec,I total,int store){if(ncc_dev_e12_home(home))return store?ncc_dev_e12_rr(p,w,(int)home,r):ncc_dev_e12_rr(p,w,r,(int)home);return ncc_dev_e12_mem(p,w,r,rec-total,store);}
static int ncc_dev_e12_location(I v,I S,I f,int w,I total,const I*home,const I*record,const I*owner,const I*bank,const I*width){if(v<0||v>=S||owner[v]!=f||bank[v]||width[v]!=w)return 0;return ncc_dev_e12_home(home[v])||(home[v]==-1&&record[v]>=0&&record[v]+w/8<=total);}
/* Candidate status: 0 absent, 1 accepted for conflict selection, 2 shared
 * or cross-block, 3 bad range, 4 unsafe boundary, 5 not profitable.
 * 6 malformed R19 byte stream. No code written until winner selection. */
static void ncc_dev_e12_propose(int win,I S,I M,I N,I H,I F,int C,const I*mc,const I*pc,const I*h,const I*ph,const I*ll,const I*sl,const I*target,const I*symbol,const I*targeted,const Byte*valid,const I*first,const I*last,const I*rows,const I*home,const I*record,const I*owner,const I*bank,const I*width,const I*frame,const I*saved,const int*op,const int*count,const I*ids,const I*leaf,const I*reason,const I*meta,const I*keep,const I*clen,const Byte*code,I*proposal,Byte*body){
 I q=lane_id();if(q>=3*S)return;I*out=proposal+q*5;for(int j=0;j<5;j++)out[j]=0;if(!valid[0]||reason[q]!=1||!clen[q])return;
 I f=meta[q*7+1],block=meta[q*7+2],root=q/3;int n=count[q]-1,w=width[root];I stride=C*64,bs=stride+32;const I*id=ids+q*C;const int*o=op+q*C;const I*k=keep+q*C;Byte*p=body+q*bs;
 if(f<0||f>=F||n<2||n>=C||id[n-1]!=root||(w!=32&&w!=64)){out[0]=4;return;}
 if(meta[q*7+6]){out[0]=2;return;}I lo=M,hi=0;int ops=0;
 for(int j=0;j<n;j++)if(ncc_dev_e12_op(o[j])){I v=id[j];if(k[j]){out[0]=2;return;}if(v<0||v>=S||rows[v*7+2]!=block||rows[v*7+3]!=f||first[v]>=last[v]){out[0]=3;return;}lo=imin(lo,first[v]);hi=imax(hi,last[v]);ops++;}
 if(!ops||lo>=hi||hi>mc[0]||hi!=last[root]){out[0]=3;return;}I old=0;
 for(I j=lo;j<hi;j++){const I*z=h+j*8;I task=z[2];if(task<0||task>=N||task>=pc[0]||task>=H||z[0]<0||z[1]!=f||target[j]>=0||symbol[j]>=0||(j!=lo&&targeted[j])||ll[j]!=sl[j]||ll[j]<0||ll[j]>15){out[0]=3;return;}const I*t=ph+task*16;I v=t[2];int ok=0;for(int m=0;m<n;m++)if(ncc_dev_e12_op(o[m])&&id[m]==v)ok=1;if(!ok||t[4]!=block||t[5]!=f){out[0]=3;return;}old+=ll[j];}
 /* E2 flags only live inside SSA bundles; disallow boundary consumers. */
 if(hi<mc[0]){I pnext=h[hi*8+2];if(pnext>=0&&pnext<pc[0]&&(ph[pnext*16+14]&(1LL<<32))){out[0]=4;return;}}
 I total=(frame[f]+8*ncc_dev_e12_pop(saved[f])+15)/16*16;if(total<0||total>2147483647||!ncc_dev_e12_location(root,S,f,w,total,home,record,owner,bank,width)||(win&&!ncc_dev_e12_home(home[root]))){out[0]=4;return;}
 int bytes=0;for(int j=0;j<2;j++){I v=leaf[q*2+j];if(v<0)continue;if(!ncc_dev_e12_location(v,S,f,w,total,home,record,owner,bank,width)||(win&&!ncc_dev_e12_home(home[v]))||first[v]>=last[v]||last[v]>lo){out[0]=4;return;}/* Restrict to same-block definitions or entry argument/constant homes. */
 if(rows[v*7+2]!=block&&rows[v*7]!=OP_arg&&rows[v*7]!=OP_const){out[0]=4;return;}
 if(j){I u=leaf[q*2];if(u<0||(home[u]>=0&&home[u]==home[v])||(home[u]<0&&home[v]<0&&record[u]==record[v])){out[0]=4;return;}}
 bytes+=ncc_dev_e12_mov(p+bytes,w,win?(j?2:1):(j?6:7),home[v],record[v],total,0);}
 I len=clen[q];if(len<1||len>stride||code[q*stride+len-1]!=195){out[0]=6;return;}for(I j=0;j<len-1;j++)p[bytes++]=code[q*stride+j];bytes+=ncc_dev_e12_mov(p+bytes,w,0,home[root],record[root],total,1);
 out[1]=lo;out[2]=hi;out[3]=bytes;out[4]=old;if(bytes>=old||bytes>15*(hi-lo)){out[0]=5;return;}out[0]=1;
}
void ncc_e12_propose(I S,I M,I N,I H,I F,int C,const I*mc,const I*pc,const I*h,const I*ph,const I*ll,const I*sl,const I*target,const I*symbol,const I*targeted,const Byte*valid,const I*first,const I*last,const I*rows,const I*home,const I*record,const I*owner,const I*bank,const I*width,const I*frame,const I*saved,const int*op,const int*count,const I*ids,const I*leaf,const I*reason,const I*meta,const I*keep,const I*clen,const Byte*code,I*proposal,Byte*body){ncc_dev_e12_propose(0,S,M,N,H,F,C,mc,pc,h,ph,ll,sl,target,symbol,targeted,valid,first,last,rows,home,record,owner,bank,width,frame,saved,op,count,ids,leaf,reason,meta,keep,clen,code,proposal,body);}
void ncc_ca_win_propose(I S,I M,I N,I H,I F,int C,const I*mc,const I*pc,const I*h,const I*ph,const I*ll,const I*sl,const I*target,const I*symbol,const I*targeted,const Byte*valid,const I*first,const I*last,const I*rows,const I*home,const I*record,const I*owner,const I*bank,const I*width,const I*frame,const I*saved,const int*op,const int*count,const I*ids,const I*leaf,const I*reason,const I*meta,const I*keep,const I*clen,const Byte*code,I*proposal,Byte*body){ncc_dev_e12_propose(1,S,M,N,H,F,C,mc,pc,h,ph,ll,sl,target,symbol,targeted,valid,first,last,rows,home,record,owner,bank,width,frame,saved,op,count,ids,leaf,reason,meta,keep,clen,code,proposal,body);}

/* Stable parallel conflict resolution: every machine row votes for highest
 * byte savings then lowest source slot. A transaction wins only if every
 * row agrees. No partial writes; losing overlapping candidates stay intact. */
void ncc_e12_vote(I Q,const I*proposal,I*winner){I q=lane_id();if(q>=Q||proposal[5*q]!=1)return;const I*p=proposal+5*q;I key=(p[4]-p[3])*(Q+1)+Q-q;for(I j=p[1];j<p[2];j++)ncc_dev_e12_max(winner+j,key);}
void ncc_e12_apply(I Q,int C,const I*proposal,const I*winner,const Byte*body,I*ll,I*sl,Byte*wide,Byte*shorter,I*chosen){I q=lane_id();if(q>=Q)return;chosen[q]=0;const I*p=proposal+q*5;if(p[0]!=1)return;I key=(p[4]-p[3])*(Q+1)+Q-q;for(I j=p[1];j<p[2];j++)if(winner[j]!=key)return;chosen[q]=1;I stride=64*C+32;for(I j=p[1];j<p[2];j++){I at=15*(j-p[1]),n=p[3]-at;if(n<0)n=0;if(n>15)n=15;ll[j]=sl[j]=n;for(I k=0;k<n;k++){Byte v=body[q*stride+at+k];wide[j*15+k]=shorter[j*15+k]=v;}}}
