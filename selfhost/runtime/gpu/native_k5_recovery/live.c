#include "legacy/e17_history/native_e2/device.h"
#include "../../b3/ops.h"
#define G 197
#define CS 5
#define OP 69
#define OUT 165
#define INF 0x7fffffffffffffffLL
static I width(I t){return t>=2&&t<=9?8LL<<((t-2)/2):0;}
static I opmap(I o){switch(o){case OP_add:return 3;case OP_sub:return 4;case OP_mul:return 5;case OP_and:return 6;case OP_or:return 7;case OP_xor:return 8;case OP_shl:return 9;case OP_lshr:return 10;case OP_ashr:return 11;default:return 0;}}
static I inverse(I o){const I a[]={0,0,0,OP_add,OP_sub,OP_mul,OP_and,OP_or,OP_xor,OP_shl,OP_lshr,OP_ashr};return o>=3&&o<=11?a[o]:0;}
/* Recover literal bit patterns through a single explicit integer cast.
 * Never treat an arbitrary SSA value as a constant; source must be live,
 * integer, in the same function, and an actual OP_const row. */
static unsigned long long bitmask(I w){return w==64?~0ULL:(1ULL<<w)-1;}
static int literal(I v,I count,I fn,const I*rows,const I*args,const unsigned char*live,unsigned long long*out){
 if(v<0||v>=count||!live[v])return 0;const I*r=rows+7*v;I w=width(r[1]);if(!w||r[3]!=fn)return 0;
 if(r[0]==OP_const){*out=(unsigned long long)r[5]&bitmask(w);return 1;}
 if(r[0]!=OP_cast)return 0;I x=args[32*v];if(x<0||x>=count||!live[x])return 0;
 for(int k=1;k<32;k++)if(args[32*v+k]>=0)return 0;
 const I*t=rows+7*x;I sw=width(t[1]);if(!sw||t[3]!=fn||t[0]!=OP_const)return 0;
 unsigned long long a=(unsigned long long)t[5]&bitmask(sw);
 if(w>sw&&!(t[1]&1)&&(a&(1ULL<<(sw-1))))a|=~bitmask(sw);
 *out=a&bitmask(w);return 1;
}
/* Normalize explicitly typed finalized integer SSA, not C source expressions.
 * Signed/unsigned have the same fixed-width bitvector arithmetic here.
 * Shift count width may differ; only literal in-range counts are eligible. */
void ncc_k5_normal(I C,I E,I K,const I*cnt,const I*rows,const I*args,const unsigned char*live,const I*order,const U*status,I*norm,I*rank,I*keys){I j=lane_id();if(j>=C)return;I*z=norm+7*j;for(int i=0;i<7;i++)z[i]=0;keys[j]=INF;rank[j]=-1;if(*status||cnt[0]<0||cnt[0]>C||cnt[1]<0||cnt[1]>cnt[0]||cnt[3]<0||cnt[3]>E||cnt[1]+cnt[3]!=cnt[0]||cnt[2]<1||cnt[2]>K||j>=cnt[0])return;const I*r=rows+7*j;I w=width(r[1]);if(!live[j]||!w||!opmap(r[0])||r[2]<0||r[2]>=cnt[2])return;I x=args[32*j],y=args[32*j+1];if(x<0||y<0||x>=cnt[0]||y>=cnt[0]||!live[x]||!live[y])return;for(int k=2;k<32;k++)if(args[32*j+k]>=0)return;for(int k=0;k<2;k++){I a=args[32*j+k];const I*s=rows+7*a;unsigned long long val=0;int lit=literal(a,cnt[0],r[3],rows,args,live,&val),shift=k==1&&r[0]>=OP_shl&&r[0]<=OP_lshr;if(s[3]!=r[3]||!width(s[1])||(width(s[1])!=w&&!(shift&&lit)))return;if(shift&&lit&&val>=(unsigned long long)w)return;z[3+2*k]=lit?3:s[0]==OP_arg?1:2;z[4+2*k]=lit?(I)val:a;}z[0]=opmap(r[0]);z[1]=w;z[2]=2;}
void ncc_k5_rank(I C,I E,I K,const I*cnt,const I*rows,const I*order,const U*status,I*rank,I*keys){I j=lane_id();if(j>=C||*status||cnt[0]<0||cnt[0]>C||cnt[1]<0||cnt[1]>cnt[0]||cnt[3]<0||cnt[3]>E||cnt[1]+cnt[3]!=cnt[0]||cnt[2]<1||cnt[2]>K)return;I i=j<cnt[1]?j:j<cnt[0]?order[j-cnt[1]]:-1;if(i<0||i>=cnt[0])return;I b=rows[7*i+2];if(b<0||b>=cnt[2])return;rank[i]=j;keys[i]=b*(C+1)+j;}
void ncc_k5_blocks(I C,I K,const I*sorted,I*offset,I*row_block){I j=lane_id();if(j<C)row_block[j]=sorted[j]==INF?-1:sorted[j]/(C+1);if(j<=K){I lo=0,hi=C,key=j*(C+1);while(lo<hi){I m=lo+(hi-lo)/2;if(sorted[m]<key)lo=m+1;else hi=m;}offset[j]=lo;}}
/* Reverse-use CSR counts and scatter from all 32 operand lanes, memory and phi.
 * Phi users are represented by a negative sentinel (always outside a window). */
void ncc_k5_uses(I C,I P,const I*cnt,const I*args,const I*mem,const I*phi,const unsigned char*live,const U*status,I*degree,const I*offset,I*users,int scatter){I q=lane_id(),v=-1,u=-1;if(*status||cnt[0]<0||cnt[0]>C||cnt[4]<0||cnt[4]>P)return;if(q<C*33){I r=q/33,k=q%33;if(r>=cnt[0]||!live[r])return;v=k==32?mem[r]:args[32*r+k];u=r;}else{I p=q-C*33;if(p>=cnt[4])return;I dst=phi[3*p];if(dst<0||dst>=cnt[0]||!live[dst])return;v=phi[3*p+2];}if(v<0||v>=cnt[0])return;I slot=(I)ncc_ptx_atomic_add_u64((unsigned long long*)degree+v,1);if(scatter)users[offset[v]+slot]=u;}
/* SSA placement: use existing selected slots at or after every dependency,
 * preserve the old output deadlines, and leave unrelated instructions in place.
 * An external value used by an original ordinary operation in this block
 * already dominates the block if its definition is in another block (valid SSA
 * precondition). Its use never moves to a different block. Phi inputs remain
 * outside uses, never ordinary graph edges. Same-width signedness changes do
 * not change bitvector semantics; retain original row types and preserve the
 * exact output type when redirecting to an external row. */
static int available(const I*rows,const I*rank,I v,I slot){return rows[7*v+2]!=rows[7*slot+2]||rank[v]<rank[slot];}
void ncc_k5_plan(I B,I C,const I*base,const I*alt,const I*valid,const I*sr,const I*ik,const I*iv,const I*ov,const I*rows,const I*args,const I*rank,const unsigned char*live,const I*claimed,I*plans,I*ok){I q=lane_id();if(q>=B)return;ok[q]=0;I*p=plans+q*48;for(int j=0;j<48;j++)p[j]=-1;if(!valid[q])return;
 const I*g=base+q*G,*h=alt+q*G,*s=sr+q*8,*ids=iv+q*8,*outs=ov+q*4;I a=h[1],c=h[2],n=h[3],r=h[4],total=a+c+n,old=g[3];if(a!=g[1]||r!=g[4]||h[0]!=g[0]||a<1||a>8||c<0||n<0||total>32||r<2||r>4||old<3||old>8)return;
 I first=s[0];if(first<0||first>=C||rank[first]<0)return;I ty=rows[7*first+1],bl=rows[7*first+2],fn=rows[7*first+3],w=width(ty);I map[32],need[32]={0};for(int j=0;j<32;j++)map[j]=-1;
 for(int j=0;j<old;j++){I v=s[j];if(v<0||v>=C||claimed[v]||!live[v]||width(rows[7*v+1])!=w||rows[7*v+2]!=bl||rows[7*v+3]!=fn||(j&&rank[v]<=rank[s[j-1]]))return;}
 for(int j=0;j<a;j++){I v=ids[j];if(v<0||v>=C||claimed[v]==2||!live[v]||ik[q*8+j]<1||ik[q*8+j]>2||width(rows[7*v+1])!=w||rows[7*v+3]!=fn||rank[v]<0)return;map[j]=v;}
 for(int j=0;j<r;j++){I v=h[OUT+j];if(v<0||v>=total)return;need[v]=1;}I ops=0;for(I j=total-1;j>=a+c;j--)if(need[j]){const I*t=h+OP+3*(j-a-c);if(!inverse(t[0])||t[1]<0||t[2]<0||t[1]>=j||t[2]>=j)return;/* Existing MIR does not implement narrow shifts or 8-bit two-operand multiply. */if((w<32&&t[0]>=9)||(w==8&&t[0]==5))return;need[t[1]]=need[t[2]]=1;ops++;}
 I oldneed[32]={0},gb=g[1]+g[2],gn=gb+old,oldops=0;for(int j=0;j<r;j++)oldneed[g[OUT+j]]=1;for(I j=gn-1;j>=gb;j--)if(oldneed[j]){const I*t=g+OP+3*(j-gb);oldneed[t[1]]=oldneed[t[2]]=1;oldops++;}if(ops>=oldops)return;
 /* Exact bounded placement of at most eight required nodes in at most
  * eight old slots. State is a subset of materialized nodes, with a
  * predecessor/action per slot. This permits independent early outputs
  * before a later external input, holes, and mixed signedness slots. */
 I tasks[8],index[32],nt=0,deadline[32],type[32];for(int j=0;j<32;j++){index[j]=-1;deadline[j]=old-1;type[j]=-1;}
 for(int j=0;j<r;j++){I v=outs[j],z=h[OUT+j];if(v<0||v>=C)return;I d=0;while(d<old&&s[d]!=v)d++;if(d==old)return;if(d<deadline[z])deadline[z]=d;I t=rows[7*v+1];if(type[z]>=0&&type[z]!=t)return;type[z]=t;}
 /* Reuse immutable same-block literal rows (direct or cast), with exact
  * output type/deadline and earliest available definition. Original
  * selected nodes are arithmetic, never constants/casts. Exclude any row
  * rewritten in a previous tile, including the source of a cast. */
 unsigned long long mask=bitmask(w);
 for(I j=a;j<a+c;j++)if(need[j])for(I v=0;v<C;v++){
  if(!live[v]||claimed[v]==2||width(rows[7*v+1])!=w||rows[7*v+2]!=bl||rows[7*v+3]!=fn||rank[v]<0||rank[v]>=rank[s[old-1]]||(type[j]>=0&&(rows[7*v+1]!=type[j]||rank[v]>rank[s[deadline[j]]])))continue;
  if(rows[7*v]==OP_cast){I src=args[32*v];if(src<0||src>=C||claimed[src]==2)continue;}
  unsigned long long val;if(literal(v,C,fn,rows,args,live,&val)&&val==((unsigned long long)h[CS+j-a]&mask)&&(map[j]<0||rank[v]<rank[map[j]]))map[j]=v;
 }
 for(I j=0;j<total;j++)if(need[j]&&map[j]>=0&&type[j]>=0&&rows[7*map[j]+1]!=type[j]){if(j>=a&&j<a+c)map[j]=-1;else return;}
 int retry=0;
 placement:
 nt=0;for(int j=0;j<32;j++)index[j]=-1;
 for(I j=a;j<total;j++)if(need[j]&&map[j]<0){if(nt==old)return;tasks[nt]=j;index[j]=nt++;}
 short prev[9][256];for(int i=0;i<=old;i++)for(int k=0;k<(1<<nt);k++)prev[i][k]=-2;prev[0][0]=-1;
 for(int i=0;i<old;i++)for(int m=0;m<(1<<nt);m++)if(prev[i][m]!=-2){if(prev[i+1][m]==-2)prev[i+1][m]=-1;for(int t=0;t<nt;t++)if(!(m&(1<<t))){I j=tasks[t];if(i>deadline[j]||(type[j]>=0&&rows[7*s[i]+1]!=type[j]))continue;int good=1;if(j>=a+c){const I*op=h+OP+3*(j-a-c);for(int k=1;k<=2;k++){I v=op[k];if(index[v]>=0){if(!(m&(1<<index[v])))good=0;}else if(map[v]<0||!available(rows,rank,map[v],s[i]))good=0;}}int z=m|(1<<t);if(good&&prev[i+1][z]==-2)prev[i+1][z]=(short)t;}}
 int m=(1<<nt)-1;if(prev[old][m]==-2){if(retry++)return;int reused=0;for(I j=a;j<a+c;j++)if(map[j]>=0){map[j]=-1;reused=1;}if(reused)goto placement;return;}I used=nt;for(int i=(int)old-1;i>=0;i--){int t=prev[i+1][m];if(t>=0){map[tasks[t]]=s[i];m^=1<<t;}}if(m)return;
 for(int t=0;t<nt;t++){I j=tasks[t],i=0;while(i<old&&s[i]!=map[j])i++;if(i==old)return;I*d=p+5*i;if(j<a+c){d[0]=OP_const;d[3]=h[CS+j-a];}else{const I*op=h+OP+3*(j-a-c);d[0]=inverse(op[0]);d[1]=map[op[1]];d[2]=map[op[2]];if(d[1]<0||d[2]<0)return;}}
 for(int j=0;j<r;j++){I v=outs[j],dst=map[h[OUT+j]];if(dst<0||rows[7*dst+1]!=rows[7*v+1]||(rows[7*dst+2]==bl&&rank[dst]>rank[v]))return;p[40+j]=dst;}p[44]=used;ok[q]=1;}
static void minclaim(I*p,I q){unsigned long long old=*(unsigned long long*)p;while(q<(I)old){unsigned long long v=ncc_ptx_atomic_cas_u64((unsigned long long*)p,old,(unsigned long long)q);if(v==old)break;old=v;}}
/* Independent edits may share external reads, but no accepted writer may
 * overlap any other accepted writer or reader. Prior tiles use claimed=1 for
 * a read, 2 for a write. The original graph snapshot is immutable throughout. */
void ncc_k5_claim(I B,const I*base,const I*sr,const I*iv,const I*ok,I*owner,I*reader){I q=lane_id();if(q>=B||!ok[q])return;for(I i=0;i<base[q*G+3];i++)minclaim(owner+sr[q*8+i],q);for(I i=0;i<base[q*G+1];i++)minclaim(reader+iv[q*8+i],q);}
void ncc_k5_commit(I B,const I*base,const I*sr,const I*iv,const I*ov,const I*plan,const I*ok,const I*owner,const I*reader,I*claimed,I*written,I*rows,I*args,I*mem,unsigned char*live,I*alias,I*stats){I q=lane_id();if(q>=B||!ok[q])return;const I*g=base+q*G,*s=sr+8*q,*in=iv+8*q,*out=ov+4*q,*p=plan+48*q;I n=g[3],a=g[1],r=g[4],slots=p[44];for(int j=0;j<n;j++)if(owner[s[j]]!=q||reader[s[j]]<q)return;for(int j=0;j<a;j++)if(owner[in[j]]<q)return;for(int j=0;j<a;j++)ncc_ptx_atomic_cas_u64((unsigned long long*)claimed+in[j],0,1);for(int j=0;j<n;j++){I v=s[j];claimed[v]=2;written[v]=1;for(int k=0;k<32;k++)args[v*32+k]=-1;mem[v]=-1;const I*d=p+5*j;live[v]=d[0]>=0;if(live[v]){rows[7*v]=d[0];rows[7*v+4]=0;rows[7*v+5]=d[0]==OP_const?d[3]:0;rows[7*v+6]=0;if(d[0]!=OP_const){args[v*32]=d[1];args[v*32+1]=d[2];}}}for(int j=0;j<r;j++)alias[out[j]]=p[40+j];ncc_ptx_atomic_add_u64((unsigned long long*)stats+1,1);ncc_ptx_atomic_add_u64((unsigned long long*)stats+2,n-slots);}
/* Alias redirection must NOT touch new candidate operands: these already
 * refer to the new SSA row identities, not the previous definitions. */
void ncc_k5_redirect(I C,I P,const I*cnt,const I*alias,const I*written,I*args,I*mem,I*phi,const unsigned char*live){I q=lane_id();if(q<C&&q<cnt[0]&&live[q]&&!written[q]){for(int j=0;j<32;j++){I v=args[q*32+j];if(v>=0&&v<C&&alias[v]>=0)args[q*32+j]=alias[v];}I v=mem[q];if(v>=0&&v<C&&alias[v]>=0)mem[q]=alias[v];}if(q<P&&q<cnt[4]){I v=phi[3*q+2];if(v>=0&&v<C&&alias[v]>=0)phi[3*q+2]=alias[v];}}
/* Enumerate every matched (root,rank) pair in original top-k order. */
void ncc_k5_root_expand(I B,I C,I K,I start,const I*g,const I*valid,const I*ids,const I*match,I*copy,I*ok,I*root,I*tid){I q=lane_id();if(q>=B*C)return;I b=q/C,z=start+q%C,ix=b*32*K+z;ok[q]=valid[b]&&z<32*K&&match[ix]&&ids[ix]>0;root[q]=z/K;tid[q]=ok[q]?ids[ix]:0;for(int j=0;j<G;j++)copy[q*G+j]=g[b*G+j];}

void ncc_k5_changed(I B,const I*original,const I*best,const I*active,I*next){I q=lane_id();if(q>=B)return;next[q]=0;if(!active[q])return;for(int j=0;j<G;j++)if(original[q*G+j]!=best[q*G+j]){next[q]=1;return;}}
void ncc_k5_mask_graph(I B,const I*graph,const I*valid,I*out){I q=lane_id();if(q>=B)return;for(int j=0;j<G;j++)out[q*G+j]=valid[q]?graph[q*G+j]:0;}
