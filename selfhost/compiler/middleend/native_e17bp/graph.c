/* K5 bridge from the certified E10 ABI. Exact modular polynomial proof for
 * homogeneous two-input DAGs, total degree <=4. No probabilistic proofs.
 * Unsupported expressions are rejected, not evaluated by a host fallback. */
#include "legacy/e17_history/native_e2/device.h"
#include "../../b3/ops.h"
typedef unsigned long long W;
#define G 197
#define CS 5
#define OP 69
#define OUT 165
#define D 5
#define P 25
static I ncc_dev_bp_op(int o){switch(o){case OP_add:return 3;case OP_sub:return 4;case OP_mul:return 5;case OP_and:return 6;case OP_or:return 7;case OP_xor:return 8;case OP_shl:return 9;case OP_lshr:return 10;case OP_ashr:return 11;default:return 0;}}
static int ncc_dev_bp_b3(I o){switch(o){case 3:return OP_add;case 4:return OP_sub;case 5:return OP_mul;case 6:return OP_and;case 7:return OP_or;case 8:return OP_xor;case 9:return OP_shl;case 10:return OP_lshr;case 11:return OP_ashr;default:return 0;}}
void ncc_bp_pack(int B,int C,const int*op,const int*width,const I*value,const int*refs,const int*count,const U*eligible,I*graph,I*valid){I b=lane_id();if(b>=B)return;I*g=graph+b*G;for(int j=0;j<G;j++)g[j]=0;valid[b]=0;if(!eligible[b]||C<2||C>32)return;int n=count[b],w=width[b*C];if(n<2||n>C||(w!=32&&w!=64))return;const int*o=op+b*C,*r=refs+b*C*2;const I*v=value+b*C;int live[32],map[32],na=0,nc=0,nn=0;for(int i=0;i<32;i++){live[i]=0;map[i]=-1;}if(o[n-1]!=OP_ret||r[(n-1)*2]<0||r[(n-1)*2]>=n-1)return;live[r[(n-1)*2]]=1;for(int i=n-2;i>=0;i--){if(o[i]==OP_arg){if(v[i]<0||v[i]>1)return;map[i]=(int)v[i];if(na<=v[i])na=(int)v[i]+1;}if(!live[i]||o[i]==OP_arg||o[i]==OP_const)continue;if(!ncc_dev_bp_op(o[i]))return;for(int k=0;k<2;k++){int j=r[2*i+k];if(j<0||j>=i)return;live[j]=1;}}for(int i=0;i<n-1;i++)if(live[i]&&o[i]==OP_const){W x=(W)v[i];if(w==32)x&=0xffffffffULL;int k=0;while(k<nc&&(W)g[CS+k]!=x)k++;if(k==nc)g[CS+nc++]=(I)x;map[i]=na+k;}for(int i=0;i<n-1;i++)if(live[i]&&o[i]!=OP_arg&&o[i]!=OP_const){I k=ncc_dev_bp_op(o[i]);if(!k||map[r[2*i]]<0||map[r[2*i+1]]<0)return;g[OP+3*nn]=k;g[OP+3*nn+1]=map[r[2*i]];g[OP+3*nn+2]=map[r[2*i+1]];map[i]=na+nc+nn++;}if(na+nc+nn>=C||map[r[2*(n-1)]]<0)return;g[0]=w;g[1]=na;g[2]=nc;g[3]=nn;g[4]=1;g[OUT]=map[r[2*(n-1)]];valid[b]=1;}
/* Independent proof. Every coefficient is in Z/(2^w); no signed overflow.
 * A shift by a constant is multiplication by 2^k. Reject bitwise and
 * right shifts unless both operands are constant (then evaluate exactly). */
static int ncc_dev_bp_poly(const I*g,W*s){I w=g[0],a=g[1],c=g[2],n=g[3];if((w!=32&&w!=64)||a<0||a>2||c<0||n<0||a+c+n>31||g[4]!=1||g[OUT]<0||g[OUT]>=a+c+n)return 0;W mask=w==32?0xffffffffULL:~0ULL;for(int j=0;j<32*P;j++)s[j]=0;for(int j=0;j<a;j++)s[j*P+(j?1:D)]=1;for(int j=0;j<c;j++)s[(a+j)*P]=(W)g[CS+j]&mask;for(int j=0;j<n;j++){I i=a+c+j,o=g[OP+3*j],l=g[OP+3*j+1],r=g[OP+3*j+2];if(l<0||r<0||l>=i||r>=i||o<3||o>11)return 0;W*x=s+l*P,*y=s+r*P,*z=s+i*P;if(o==3||o==4){for(int k=0;k<P;k++)z[k]=(o==3?x[k]+y[k]:x[k]-y[k])&mask;}else if(o==5){for(int u=0;u<P;u++)if(x[u])for(int v=0;v<P;v++)if(y[v]){W t=(x[u]*y[v])&mask;if(!t)continue;int p=u/D+v/D,q=u%D+v%D;if(p+q>=D)return 0;z[p*D+q]=(z[p*D+q]+t)&mask;}}else {int xc=1,yc=1;for(int k=1;k<P;k++){xc=xc&&!x[k];yc=yc&&!y[k];}if(o==9&&yc&&y[0]<(W)w){for(int k=0;k<P;k++)z[k]=(x[k]<<y[0])&mask;}else if(xc&&yc){W xx=x[0],yy=y[0];if(o==6)z[0]=xx&yy;else if(o==7)z[0]=xx|yy;else if(o==8)z[0]=xx^yy;else if(yy<(W)w&&(o==10||o==11)){z[0]=xx>>yy;if(o==11&&yy&&(xx&(1ULL<<(w-1))))z[0]|=mask^(mask>>yy);}else return 0;z[0]&=mask;}else return 0;}}return 1;}
#include "bdd.h"
void ncc_bp_proof(I B,I C,const I*base,const I*valid,const I*candidate,const I*ok,I*proved,W*scratch,int*bdd){I b=batch_id(),j=lane_id();if(b>=B||j>=C)return;I q=b*C+j;proved[q]=0;if(!valid[b]||!ok[q])return;const I*g=base+b*G,*h=candidate+q*G;if(g[0]!=h[0]||g[1]!=h[1])return;W*s=scratch+q*64*P;if(ncc_dev_bp_poly(g,s)&&ncc_dev_bp_poly(h,s+32*P)){int same=1;for(int k=0;k<P;k++)same=same&&s[g[OUT]*P+k]==s[(32+h[OUT])*P+k];if(same){proved[q]=1;return;}}proved[q]=ncc_dev_bp_bdd(g,h,bdd+q*BP_BDD_WORDS);}

/* Select first compatible frozen neural proposal in original rank order.
 * Root search is a bounded first-match subset of the historical search. */
void ncc_bp_root_pick(I B,I K,const I*valid,const I*ids,const I*match,I*root,I*tid){I b=lane_id();if(b>=B)return;root[b]=-1;tid[b]=0;if(!valid[b])return;for(I j=0;j<32;j++)for(I k=0;k<K;k++){I q=(b*32+j)*K+k;if(match[q]&&ids[q]>0){root[b]=j;tid[b]=ids[q];return;}}}
void ncc_bp_region_pick(I B,I K,const I*valid,const I*ids,const I*match,I*tid){I b=lane_id();if(b>=B)return;tid[b]=0;if(!valid[b])return;for(I k=0;k<K;k++)if(match[b*K+k]&&ids[b*K+k]>0){tid[b]=ids[b*K+k];return;}}
/* Convert the selected, independently proved graph back to R19. Caller
 * pre-copies the baseline graph. Invalid/oversize selections leave it intact. */
void ncc_bp_unpack(int B,int C,const I*g,const I*valid,int*op,int*width,I*value,int*refs,int*count){I b=lane_id();if(b>=B||!valid[b]||C<2||C>32)return;g+=b*G;I w=g[0],a=g[1],c=g[2],n=g[3],t=a+c+n;if((w!=32&&w!=64)||a<0||a>2||c<0||n<0||t<1||t>=C||g[4]!=1||g[OUT]<0||g[OUT]>=t)return;for(I j=0;j<n;j++){I q=g[OP+3*j],l=g[OP+3*j+1],r=g[OP+3*j+2];if(!ncc_dev_bp_b3(q)||l<0||r<0||l>=a+c+j||r>=a+c+j)return;}op+=b*C;width+=b*C;value+=b*C;refs+=b*C*2;for(I j=0;j<C;j++){op[j]=0;width[j]=(int)w;value[j]=0;refs[2*j]=refs[2*j+1]=-1;if(j<a){op[j]=OP_arg;value[j]=j;}else if(j<a+c){op[j]=OP_const;value[j]=g[CS+j-a];}else if(j<t){I k=j-a-c;op[j]=ncc_dev_bp_b3(g[OP+3*k]);refs[2*j]=(int)g[OP+3*k+1];refs[2*j+1]=(int)g[OP+3*k+2];}else if(j==t){op[j]=OP_ret;refs[2*j]=(int)g[OUT];}}count[b]=(int)t+1;}
/* Exact generated byte-size gate: never replace a baseline R19 body with
 * a longer or empty learned candidate. One lane per byte; metadata separate. */
void ncc_bp_bytes(int B,int C,const int*base,const int*alt,const unsigned char*src,unsigned char*dst){I q=lane_id(),cap=C*64;if(q>=B*cap)return;I b=q/cap;if(alt[b]>0&&alt[b]<=cap&&base[b]>alt[b])dst[q]=src[q];}
void ncc_bp_lengths(int B,int C,int*base,int*br,int*bk,const int*alt,const int*ar,const int*ak){I b=lane_id();if(b<B&&alt[b]>0&&alt[b]<=C*64&&base[b]>alt[b]){base[b]=alt[b];br[b]=ar[b];bk[b]=ak[b];}}
void ncc_bp_changed(int B,const I*original,const I*graph,I*valid){I b=lane_id();if(b>=B||!valid[b])return;I same=1;for(int j=0;j<G;j++)same=same&&(original[b*G+j]==graph[b*G+j]);if(same)valid[b]=0;}
