/* XR5: learned literal-edge transactions. Source/target IDs remain stable.
 * No host inspection of graph data. Shared semantic helpers also compile for
 * CPU differential qualification; CPU is NOT a production execution path. */
#include <stdint.h>
#include <stdio.h>
#ifdef XR5_CPU
#include <string.h>
#define D static inline
#define K extern "C"
static int cpu_lane;
D int lane(){return cpu_lane;}
D int add(int*p,int v){int o=*p;*p+=v;return o;}
D int cas(int*p,int o,int v){int a=*p;if(a==o)*p=v;return a;}
D int amax(int*p,int v){int o=*p;if(v>o)*p=v;return o;}
D int bor(int*p,int v){int o=*p;*p|=v;return o;}
D int load(const int*p){return *p;}
D float fp(uint32_t u){float v;memcpy(&v,&u,4);return v;}
#define BANK_CONST static const
#else
#define D static __device__ __forceinline__
#define K extern "C" __global__
D int lane(){return blockIdx.x*blockDim.x+threadIdx.x;}
D int add(int*p,int v){return atomicAdd(p,v);}
D int cas(int*p,int o,int v){return atomicCAS(p,o,v);}
D int amax(int*p,int v){return atomicMax(p,v);}
D int bor(int*p,int v){return atomicOr(p,v);}
D int load(const int*p){return atomicAdd((int*)p,0);}
D float fp(uint32_t u){return __uint_as_float(u);}
#define BANK_CONST static __device__ __constant__
#endif
#include "generated/bank.inc"
typedef long long I;typedef unsigned char B;
enum {BAD_HEADER=1,BAD_ORDER=2,BAD_ROWS=4,BAD_EDGES=8,BAD_REACH=16,BAD_USES=32,BAD_PHI=64,BAD_META=128};
/* workspace layout: rank[C]; term[K], last[K], number[K], seen[2K],
 * choice[K], old[K], next[K], entry[F], bad[1], stats[8]. */
D int valid(I i,I n){return i>=0&&i<n;}
D int terminal(I op){return op==40||op==41||op==42||op==82;}
D int ports(I op){return op==41?2:op==40?1:0;}
D int rowok(I i,const I*c,const I*r,const B*l,I fn,I bl){return valid(i,c[0])&&l[i]&&r[7*i+2]==bl&&r[7*i+3]==fn;}
D int pure(I i,const I*r,const I*a,const I*t,const I*m,const I*call,int arity){if(m[i]!=-1||call[i]!=-1||t[2*i]!=-1||t[2*i+1]!=-1||r[7*i+1]<2||r[7*i+1]>9)return 0;for(int j=0;j<32;j++)if(j<arity?a[32*i+j]<0:a[32*i+j]!=-1)return 0;return 1;}
D int literal(I i,const I*c,const I*r,const I*a,const I*t,const I*m,const I*call,const B*l,I fn,I bl,const int*rank,int before,uint64_t*value){if(!rowok(i,c,r,l,fn,bl)||rank[i]<0||rank[i]>=before||r[7*i]!=3||!pure(i,r,a,t,m,call,0))return 0;int w=8<<((r[7*i+1]-2)/2);uint64_t v=(uint64_t)r[7*i+5];*value=w==64?v:v&((1ULL<<w)-1);return 1;}
D int normalized(I i,const I*c,const I*r,const I*a,const I*t,const I*m,const I*call,const B*l,const int*rank){I fn=r[7*i+3],bl=r[7*i+2],j=a[32*i];if(r[7*i+1]!=0||m[i]!=-1||call[i]!=-1||!rowok(j,c,r,l,fn,bl)||rank[j]<0||rank[j]>=rank[i])return 2;for(int z=1;z<32;z++)if(a[32*i+z]!=-1)return 2;uint64_t v;if(literal(j,c,r,a,t,m,call,l,fn,bl,rank,rank[i],&v))return v<=1?(int)v:2;if(r[7*j]==32&&pure(j,r,a,t,m,call,1)&&literal(a[32*j],c,r,a,t,m,call,l,fn,bl,rank,rank[j],&v))return v==0;return 2;}
#include "../graph.h"
#include "../generated/ssa.inc"
#include "../generated/branch.inc"
D int neural(int feature){float z;int k=ssa_predict(branch_features[feature],&z);return z>0&&k>=100&&k<=101?k-100:-1;}
D int selected_port(int proposal,int condition){return proposal>=0&&proposal<2&&XR5_TABLE[proposal*2]==condition?XR5_TABLE[proposal*2+1]:-1;}
K void ncc_xr5_init(I C,I N,I F,int*rank,int*term,int*last,int*number,int*seen,int*choice,int*old,int*next,int*entry,int*bad,int*stats){int i=lane();if(i<C)rank[i]=-1;if(i<N){term[i]=last[i]=choice[i]=-1;number[i]=seen[2*i]=seen[2*i+1]=old[i]=next[i]=0;}if(i<F)entry[i]=-1;if(i==0)*bad=0;if(i<8)stats[i]=0;}
K void ncc_xr5_header(I C,I E,I N,I F,I G,I P,const I*c,const unsigned*prod,int*bad){if(lane())return;if(*prod||c[0]<1||c[0]>C||c[1]<0||c[1]>c[0]||c[2]<1||c[2]>N||c[3]<0||c[3]>E||c[0]!=c[1]+c[3]||c[4]<0||c[4]>P||c[5]<0||c[5]>G||c[7]<1||c[7]>F)*bad=BAD_HEADER;}
K void ncc_xr5_rank(I C,I E,const I*c,const I*order,int*rank,int*bad){int i=lane();if(i>=C||load(bad))return;if(i<c[1]){if(cas(rank+i,-1,i)!=-1)bor(bad,BAD_ORDER);}else if(i<c[0]){I j=order[i-c[1]];if(j<c[1]||j>=c[0]||cas(rank+j,-1,i)!=-1)bor(bad,BAD_ORDER);}}
K void ncc_xr5_index(I C,I N,I F,const I*c,const I*r,const I*blocks,const B*live,const B*reach,const int*rank,int*term,int*last,int*number,int*entry,int*bad){int i=lane();if(load(bad))return;if(i<c[2]){I f=blocks[4*i];if(!valid(f,c[7])){bor(bad,BAD_ROWS);return;}if(blocks[4*i+2]&&cas(entry+f,-1,i)!=-1)bor(bad,BAD_ROWS);}if(i>=C)return;if(i>=c[0]){if(live[i])bor(bad,BAD_ROWS);return;}if(rank[i]<0){bor(bad,BAD_ORDER);return;}if(!live[i])return;I b=r[7*i+2],f=r[7*i+3];if(!valid(b,c[2])||!valid(f,c[7])||blocks[4*b]!=f||!reach[b]){bor(bad,BAD_META);return;}add(number+b,1);amax(last+b,rank[i]);if(terminal(r[7*i])&&cas(term+b,-1,i)!=-1)bor(bad,BAD_ROWS);}
K void ncc_xr5_edges(I G,const I*c,const I*r,const I*t,const I*blocks,const I*edges,const int*term,int*seen,int*bad){int i=lane();if(i>=G||load(bad)||i>=c[5])return;I x=edges[2*i],y=edges[2*i+1];if(!valid(x,c[2])||!valid(y,c[2])||blocks[4*x]!=blocks[4*y]||term[x]<0||term[y]<0){bor(bad,BAD_EDGES);return;}I z=term[x];int n=ports(r[7*z]);int j=(n>=1&&t[2*z]==y)?0:(n==2&&t[2*z+1]==y)?1:-1;if(j<0||cas(seen+2*x+j,0,1)!=0)bor(bad,BAD_EDGES);}
K void ncc_xr5_propose(I N,const I*c,const I*r,const I*a,const I*t,const I*m,const I*call,const I*blocks,const B*l,const int*rank,const int*term,const int*last,const int*number,const int*seen,const int*entry,int*choice,int*bad,int*stats){int b=lane();if(b>=N||load(bad)||b>=c[2]||!number[b])return;I i=term[b],f=blocks[4*b];if(i<0||rank[i]!=last[b]||entry[f]<0||!number[entry[f]]){bor(bad,BAD_ROWS);return;}int n=ports(r[7*i]);for(int j=0;j<2;j++){I y=t[2*i+j];if(j<n){if(!valid(y,c[2])||blocks[4*y]!=f||!number[y]||!seen[2*b+j]||(j==1&&y==t[2*i])){bor(bad,BAD_EDGES);return;}}else if(y!=-1||seen[2*b+j]){bor(bad,BAD_EDGES);return;}}if(n!=2)return;add(stats,1);int value=normalized(i,c,r,a,t,m,call,l,rank);int id=neural(value);if(id<0)return;add(stats+1,1);int port=selected_port(id,value);if(port<0){add(stats+2,1);return;}choice[b]=port;}
D int propagate(I b,const I*c,const I*r,const I*t,const int*term,const int*choice,int*reach,int edited){if(!load(reach+b)||term[b]<0)return 0;I i=term[b];int n=ports(r[7*i]),changed=0;for(int j=0;j<n;j++){if(edited&&choice[b]>=0&&j!=choice[b])continue;I y=t[2*i+j];if(valid(y,c[2]))changed|=(bor(reach+y,1)==0);}return changed;}
#ifndef XR5_CPU
/* Each CTA owns one function. All block reachability bits are exclusively
 * owned by that function, so CTAs cannot race across function boundaries.
 * Monotonic atomic wavefront; convergence entirely on-device. */
K void ncc_xr5_reach(I N,I F,const I*c,const I*r,const I*t,const I*blocks,const int*term,const int*number,const int*choice,const int*entry,int*old,int*next,int*bad){int f=blockIdx.x,j=threadIdx.x;if(f>=F||f>=c[7])return;__shared__ int changed,stop;if(j==0){stop=load(bad)||entry[f]<0;if(!stop&&number[entry[f]])old[entry[f]]=next[entry[f]]=1;else stop=1;}__syncthreads();if(stop)return;for(int k=0;k<=N;k++){if(j==0)changed=0;__syncthreads();for(I b=j;b<c[2];b+=blockDim.x)if(blocks[4*b]==f&&number[b]){int d=propagate(b,c,r,t,term,choice,old,0)|propagate(b,c,r,t,term,choice,next,1);if(d)atomicOr(&changed,1);}__syncthreads();int again=changed;__syncthreads();if(!again)break;if(k==N&&j==0)bor(bad,BAD_REACH);}}
#else
K void ncc_xr5_reach(I N,I F,const I*c,const I*r,const I*t,const I*blocks,const int*term,const int*number,const int*choice,const int*entry,int*old,int*next,int*bad){int f=lane();if(f>=F||load(bad)||f>=c[7]||entry[f]<0||!number[entry[f]])return;old[entry[f]]=next[entry[f]]=1;for(int k=0;k<=N;k++){int changed=0;for(I b=0;b<c[2];b++)if(blocks[4*b]==f&&number[b])changed|=propagate(b,c,r,t,term,choice,old,0)|propagate(b,c,r,t,term,choice,next,1);if(!changed)break;if(k==N)bor(bad,BAD_REACH);}}
#endif
D int keep_edge(I x,I y,const I*r,const I*t,const int*term,const int*choice,const int*next){if(!next[x]||!next[y]||term[x]<0)return 0;I i=term[x];int n=ports(r[7*i]);for(int j=0;j<n;j++)if(t[2*i+j]==y&&(choice[x]<0||choice[x]==j))return 1;return 0;}
D int use_ok(I v,I i,const I*c,const I*r,const B*l,const int*next,const int*rank){return valid(v,c[0])&&l[v]&&r[7*v+3]==r[7*i+3]&&next[r[7*v+2]]&&(r[7*v+2]!=r[7*i+2]||rank[v]<rank[i]);}
K void ncc_xr5_validate(I C,I N,I P,const I*c,const I*r,const I*a,const I*t,const I*m,const I*phi,const B*l,const int*rank,const int*term,const int*number,const int*choice,const int*old,const int*next,int*bad,int*stats){int i=lane();if(load(bad))return;if(i<c[2]){if((number[i]>0)!=bool(old[i])||(next[i]&&!old[i])){bor(bad,BAD_REACH);return;}if(old[i]&&!next[i])add(stats+4,1);if(next[i]&&choice[i]>=0)add(stats+3,1);}if(i>=C||i>=c[0]||!l[i])return;I b=r[7*i+2];if(!next[b]){add(stats+5,1);return;}if(choice[b]>=0&&term[b]==i)return;for(int j=0;j<33;j++){I v=j==32?m[i]:a[32*i+j];if(v< -1||(v>=0&&!use_ok(v,i,c,r,l,next,rank))){bor(bad,BAD_USES);return;}}if(r[7*i]!=6)return;/* Exact predecessor coverage of retained live phi. */int expected=0,actual=0;for(I x=0;x<c[2];x++)if(keep_edge(x,b,r,t,term,choice,next))expected++;for(I j=0;j<c[4];j++)if(phi[3*j]==i){I x=phi[3*j+1],v=phi[3*j+2];if(!valid(x,c[2])||!valid(v,c[0])){bor(bad,BAD_PHI);return;}if(!keep_edge(x,b,r,t,term,choice,next))continue;if(!l[v]||r[7*v+3]!=r[7*i+3]||!next[r[7*v+2]]||(r[7*i+1]!=1&&r[7*i+1]!=r[7*v+1])||(r[7*v+2]==x&&rank[v]>=rank[term[x]])){bor(bad,BAD_PHI);return;}for(I k=0;k<j;k++)if(phi[3*k]==i&&phi[3*k+1]==x){bor(bad,BAD_PHI);return;}actual++;}if(!expected||actual!=expected)bor(bad,BAD_PHI);}
K void ncc_xr5_flags(I G,I P,const I*c,const I*r,const I*t,const I*edges,const I*phi,const int*term,const int*choice,const int*next,int*flags,int*bad){int j=lane();if(j>=G+P)return;flags[j]=0;if(load(bad))return;if(j<G){if(j<c[5])flags[j]=keep_edge(edges[2*j],edges[2*j+1],r,t,term,choice,next);return;}I i=j-G;if(i>=c[4])return;I x=phi[3*i],p=phi[3*i+1],v=phi[3*i+2];if(!valid(x,c[0])||!valid(p,c[2])||!valid(v,c[0])||r[7*x]!=6||!valid(r[7*x+2],c[2])){bor(bad,BAD_PHI);return;}I b=r[7*x+2];/* Original phi must belong to an original edge. */I tr=term[p];if(tr<0||!((ports(r[7*tr])>=1&&t[2*tr]==b)||(ports(r[7*tr])==2&&t[2*tr+1]==b))){bor(bad,BAD_PHI);return;}flags[j]=keep_edge(p,b,r,t,term,choice,next);}
K void ncc_xr5_scan(I M,I step,const int*in,int*out){int j=lane();if(j<M)out[j]=in[j]+(j>=step?in[j-step]:0);}
K void ncc_xr5_clear_output(I G,I P,I*edges,I*phi){int i=lane();if(i<G){edges[2*i]=edges[2*i+1]=-1;}if(i<P){phi[3*i]=phi[3*i+1]=phi[3*i+2]=-1;}}
D int prefix(const int*scan,I n){return n>0?scan[n-1]:0;}
K void ncc_xr5_pack(I G,I P,const I*edges,const I*phi,const int*flags,const int*scan,const int*bad,I*e2,I*p2){int j=lane();if(j>=G+P||load(bad)||!flags[j])return;if(j<G){int q=scan[j]-1;e2[2*q]=edges[2*j];e2[2*q+1]=edges[2*j+1];}else{I i=j-G;int q=scan[j]-prefix(scan,G)-1;for(int k=0;k<3;k++)p2[3*q+k]=phi[3*i+k];}}
K void ncc_xr5_commit_rows(I C,I N,const I*c,I*r,I*a,I*t,B*l,B*active,B*reach,const int*term,const int*choice,const int*old,const int*next,const int*bad,const int*stats){int i=lane();if(load(bad)||!stats[3])return;if(i<N&&i<c[2]&&old[i]&&!next[i])reach[i]=0;if(i>=C||i>=c[0])return;I b=r[7*i+2];if(!valid(b,c[2]))return;if(old[b]&&!next[b]){l[i]=active[i]=0;return;}if(l[i]&&next[b]&&term[b]==i&&choice[b]>=0){I keep=t[2*i+choice[b]];r[7*i]=40;t[2*i]=keep;t[2*i+1]=-1;for(int j=0;j<32;j++)a[32*i+j]=-1;}}
K void ncc_xr5_commit_meta(I G,I P,I*c,I*edges,I*phi,const I*e2,const I*p2,const int*scan,const int*bad,int*stats){int i=lane();if(load(bad)||!stats[3])return;if(i<G)for(int k=0;k<2;k++)edges[2*i+k]=e2[2*i+k];if(i<P)for(int k=0;k<3;k++)phi[3*i+k]=p2[3*i+k];if(!i){int ge=prefix(scan,G),ph=prefix(scan,G+P)-ge;stats[6]=(int)c[5]-ge;stats[7]=(int)c[4]-ph;c[5]=ge;c[4]=ph;}}
K void ncc_xr5_report(const int*bad,const int*s){if(!lane())printf("XR5 CFG: status=%d eligible=%d neural=%d rejected_id=%d committed=%d dead_blocks=%d dead_rows=%d edges_removed=%d phi_removed=%d\n",*bad,s[0],s[1],s[2],*bad?0:s[3],*bad?0:s[4],*bad?0:s[5],s[6],s[7]);}

#ifdef XR5_CPU
extern "C" void xr5_set_lane(int i){cpu_lane=i;}
#endif
