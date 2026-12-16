/* R6 generalized live binding. Original locator/selector and opcode bank;
 * independent full-function interval certificate. No host data inspection.
 * The research length model is not valid outside its original scalar ABI;
 * this extension guards tied-copy reduction, not total machine-code length. */
#include "legacy/e17_history/native_e2/device.h"
#define TILE 64
/* r6/experiment.py: resident_cpu.pack on the frozen 509-region corpus.
 * Largest original graph = 20 nodes + return, so O = 21 for training. */
#define R6_TRAIN_ROWS 21
static int reg(I x){return x==3||x==12||x==13||x==14||x==15||x==6||x==7;}
static int legal_reg(I x,I win){return reg(x)&&(win||x!=6&&x!=7);}
static int binding(I V,const I*h,const I*a,const I*owner,const I*bank,const I*width,I*d,I*s){
 *d=h[11];*s=a[3];return (h[10]&64)&&a[0]==1&&a[2]==1&&a[1]==*d&&*d>=0&&*d<V&&*s>=0&&*s<V&&*d!=*s&&owner[*d]==h[5]&&owner[*s]==h[5]&&!bank[*d]&&!bank[*s]&&(width[*d]==32||width[*d]==64)&&width[*d]==width[*s]&&h[1]==width[*d];
}
/* Recover one stable, device-resident sequence of MIR rows per function.
 * Blocks may interleave functions in global MIR order. Use the resident block
 * offsets to compute exclusive function-local row ranks, then scatter.
 * Each function begins at a 64-row boundary. No host count or graph readback. */
void ncc_bw_r6_counts(I O,I K,I F,const I*counts,const I*count,const I*blocks,const I*off,const U*prod,const U*ms,const U*rs,I*length){
 I f=lane_id();if(f>=F)return;length[f]=0;I nb=counts[2],nf=counts[7],n=count[0];
 if(prod[0]||ms[0]||rs[0]||nb<0||nb>K||nf<0||nf>F||f>=nf||n<0||n>O||off[0]!=0||off[nb]!=n)return;
 I sum=0;for(I k=0;k<nb;k++){I a=off[k],b=off[k+1],owner=blocks[4*k];if(a<0||b<a||b>n||owner<0||owner>=nf)return;if(owner==f)sum+=b-a;}length[f]=sum;
}
void ncc_bw_r6_tilebase(I F,const I*length,I*base){I f=lane_id();if(f>=F)return;I sum=0;for(I i=0;i<f;i++)sum+=(length[i]+TILE-1)/TILE;base[f]=sum;}
void ncc_bw_r6_blockbase(I K,I F,const I*counts,const I*blocks,const I*off,const I*length,I*prefix){I k=lane_id();if(k>=K)return;prefix[k]=-1;I nb=counts[2];if(nb<0||nb>K||k>=nb)return;I f=blocks[4*k];if(f<0||f>=F||length[f]<=0)return;I n=0;for(I i=0;i<k;i++)if(blocks[4*i]==f)n+=off[i+1]-off[i];prefix[k]=n;}
void ncc_bw_r6_scatter(I O,I K,I F,I slots,const I*counts,const I*count,const I*h,const I*blocks,const I*off,const I*length,const I*base,const I*prefix,I*map,I*inverse){I j=lane_id();if(j>=O||j>=count[0])return;I k=h[j*16+4],f=h[j*16+5];if(k<0||k>=K||k>=counts[2]||f<0||f>=F||blocks[4*k]!=f||prefix[k]<0||j<off[k]||j>=off[k+1])return;I pos=prefix[k]+j-off[k],dest=base[f]*TILE+pos;if(pos>=0&&pos<length[f]&&dest>=0&&dest<slots){map[dest]=j;inverse[j]=pos;}}
/* Original 142 features and training normalization. The execution tile is 64. Only the graph
 * extraction changes: short functions now occupy one complete packet even
 * when their rows cross an arbitrary unit-global tile boundary. */
void ncc_bw_r6_features(I O,I V,I offset,const I*map,const I*inverse,const I*count,const I*h,const I*a,const I*owner,const I*bank,const I*width,const I*home,const I*begin,const I*end,const U*prod,const U*ms,const U*rs,float*features,I*mask){
 I b=batch_id(),z=lane_id();if(z>=TILE*142)return;I slot=z/142,k=z%142,j=map[(offset+b)*TILE+slot],d=-1,s=-1;int ok=!prod[0]&&!ms[0]&&!rs[0]&&count[0]>=0&&count[0]<=O&&j>=0&&j<count[0]&&binding(V,h+j*16,a+j*14,owner,bank,width,&d,&s);float x=0;
 if(ok){I de=end[d],sb=begin[s];ok=de>=0&&de<count[0]&&sb>=0&&sb<count[0]&&h[de*16+5]==h[j*16+5]&&h[sb*16+5]==h[j*16+5]&&inverse[de]>=0&&inverse[sb]>=0&&inverse[j]>=0;}
 if(ok){I op=h[j*16],dd=home[d],ss=home[s];if(k<136)x=k==imax(0,imin(135,op));else if(k==136)x=end[s]==j;else if(k==137)x=dd>=0;else if(k==138)x=ss>=0;else if(k==139)x=dd==ss;else if(k==140)x=(float)(inverse[end[d]]-inverse[j])/R6_TRAIN_ROWS;else x=(float)(inverse[j]-inverse[begin[s]])/R6_TRAIN_ROWS;if(x>1)x=1;if(x< -1)x=-1;}
 features[b*TILE*142+z]=x;if(!k)mask[b*TILE+slot]=ok;
}
/* Proposal eligibility uses the original top-four site and top-four bank
 * choices. All lifetime and home checks read a single pre-commit snapshot. */
void ncc_bw_r6_propose(I O,I V,I F,I K,I W,I win,I offset,const I*map,const I*length,const I*base,const I*count,const I*h,const I*a,const I*owner,const I*bank,const I*width,const I*begin,const I*end,const U*lo,const I*home,const I*ids,const I*anchors,const I*mask,const I*table,I*gain){
 I b=batch_id(),slot=lane_id();if(slot>=TILE)return;I j=map[(offset+b)*TILE+slot],z=b*TILE+slot;if(j<0||j>=O||j>=count[0])return;I f=h[j*16+5];if(f<0||f>=F)return;gain[j]=0;if(!mask[z])return;
 I d,s;if(!binding(V,h+j*16,a+j*14,owner,bank,width,&d,&s))return;I dd=home[d],ss=home[s],block=h[j*16+4],op=h[j*16];if((dd!=-1&&!legal_reg(dd,win))||!legal_reg(ss,win)||dd==ss||begin[d]!=j||begin[s]>=j||end[s]!=j||block<0||block>=K||(lo[block*W+s/32]&(1u<<(s%32))))return;
 int site=0,choice=0;for(I t=0;t<4;t++){site|=anchors[b*4+t]==slot;I id=ids[z*4+t];if(id>=0&&id<15)choice|=table[id]==op;}if(!site||!choice)return;
 /* Inclusive CFG interval hulls cover PHI edge uses and calls. Only the
  * exact dying tied source can share the new destination at its endpoint. */
 for(I v=0;v<V;v++)if(v!=d&&v!=s&&owner[v]==f&&!bank[v]&&home[v]==ss&&begin[d]<=end[v]&&begin[v]<=end[d])return;
 /* Frame records are assigned after R6, so moving a spilled destination into a
  * certified dead source register does not invalidate an existing frame.
  * Original tied-copy gain. Do not break an already-coalesced edge, so the
  * broader adapter never trades one known copy against another. */
 I g=0;for(I k=0;k<length[f];k++){I i=map[base[f]*TILE+k];if(i<0||i>=count[0]||h[i*16+5]!=f)return;I x,y;if(!binding(V,h+i*16,a+i*14,owner,bank,width,&x,&y))continue;I hx=home[x],hy=home[y],nx=x==d?ss:hx,ny=y==d?ss:hy;if(hx==hy&&nx!=ny)return;g+=(hx!=hy)-(nx!=ny);}
 if(g>0)gain[j]=g;
}
/* One deterministic independent transaction per function per round. All
 * candidates in a function were certified against the same home snapshot. */
void ncc_bw_r6_commit(I O,I V,I F,const I*count,const I*h,const I*a,const I*gain,const I*map,const I*length,const I*base,I*home,I*stats){I f=lane_id();if(f>=F||count[0]<0||count[0]>O)return;I best=-1,g=0;for(I k=0;k<length[f];k++){I j=map[base[f]*TILE+k];if(j<0||j>=count[0]||h[j*16+5]!=f)return;if(gain[j]>g){best=j;g=gain[j];}}if(best<0)return;I d=h[best*16+11],s=a[best*14+3];if(d<0||d>=V||s<0||s>=V)return;home[d]=home[s];ncc_ptx_atomic_add_u64((unsigned long long*)stats+1,1);}
