/* Literal K5A region lifting on normalized SSA tensors. One independent lane
 * per (block row, window size); no host reads of graph data or counts.
 * Input rows: opcode,width,arity,kind0,value0,kind1,value1 (I[7]);
 * kind 1 = argument identity, 2 = instruction row, 3 = literal bit pattern.
 * All instruction row IDs and argument identities are function-local. Users
 * CSR includes ALL instruction consumers, including non-arithmetic ones.
 * Block CSR uses ordered instruction IDs. Invalid lanes are never published.
 * GPU caller supplies capacity N*3 for N ordered block rows, not a packed count.
 */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned long long W;
#define G 197
#define CS 5
#define OP 69
#define OUT 165
#define STRIDE 7
static int eligible(const I*r,I width){return r[0]>=3&&r[0]<=11&&r[1]==width&&r[2]==2&&r[3]>=1&&r[3]<=3&&r[5]>=1&&r[5]<=3&&(r[0]<9||(r[5]==3&&(W)r[6]<(W)width));}
static int index_of(const I*x,int n,I v){for(int i=0;i<n;i++)if(x[i]==v)return i;return -1;}
static int extract_one(I q,I N,I R,I BC,const I*rows,const I*block_offsets,const I*block_rows,const I*row_block,const I*user_offsets,const I*users,I*g,I*sr,I*ik,I*iv,I*ov){if(q<0||q>=N*3)return 0;I p=q/3,b=row_block[p],n=q%3==0?3:q%3==1?5:8;for(int i=0;i<G;i++)g[i]=0;for(int i=0;i<8;i++)sr[i]=ik[i]=iv[i]=-1;for(int i=0;i<4;i++)ov[i]=-1;if(b<0||b>=BC||p<block_offsets[b]||p>=block_offsets[b+1])return 0;I first=block_rows[p];if(first<0||first>=R)return 0;I w=rows[first*STRIDE+1];if((w!=8&&w!=16&&w!=32&&w!=64)||!eligible(rows+first*STRIDE,w))return 0;int got=0;for(I j=p;j<block_offsets[b+1]&&got<n;j++){I id=block_rows[j];if(id<0||id>=R)return 0;if(eligible(rows+id*STRIDE,w))sr[got++]=id;}if(got!=n)return 0;int outn=0;for(int i=0;i<n;i++){I id=sr[i];for(I j=user_offsets[id];j<user_offsets[id+1];j++)if(index_of(sr,(int)n,users[j])<0){if(outn==4)return 0;ov[outn++]=id;break;}}if(outn<2)return 0;W mask=w==64?~0ULL:((1ULL<<w)-1);g[CS]=0;g[CS+1]=1;g[CS+2]=(I)mask;int na=0,nc=3,links=0;for(int i=0;i<n;i++){const I*r=rows+sr[i]*STRIDE;for(int k=0;k<2;k++){I kind=r[3+2*k],v=r[4+2*k];if(kind==2&&index_of(sr,(int)n,v)>=0){links++;continue;}if(kind==3){v=(I)((W)v&mask);if(index_of(g+CS,nc,v)<0)g[CS+nc++]=v;}else{int z=0;while(z<na&&(ik[z]!=kind||iv[z]!=v))z++;if(z==na){if(na==8)return 0;ik[na]=kind;iv[na++]=v;}}}}if(na<3||links<1||na+nc+n>32)return 0;I base=na+nc;for(int i=0;i<n;i++){const I*r=rows+sr[i]*STRIDE;g[OP+3*i]=r[0];for(int k=0;k<2;k++){I kind=r[3+2*k],v=r[4+2*k],ref=-1;int pos=kind==2?index_of(sr,(int)n,v):-1;if(pos>=0){if(pos>=i)return 0;ref=base+pos;}else if(kind==3)ref=na+index_of(g+CS,nc,(I)((W)v&mask));else{for(int z=0;z<na;z++)if(ik[z]==kind&&iv[z]==v){ref=z;break;}}if(ref<0)return 0;g[OP+3*i+1+k]=ref;}}for(int i=0;i<outn;i++)g[OUT+i]=base+index_of(sr,(int)n,ov[i]);g[0]=w;g[1]=na;g[2]=nc;g[3]=n;g[4]=outn;return 1;}
/* Same original extractor; count and gather use the identical device function. */
void ncc_k5_extract(I N,I R,I BC,const I*rows,const I*block_offsets,const I*block_rows,const I*row_block,const I*user_offsets,const I*users,I*graphs,I*valid,I*selected,I*input_kind,I*input_id,I*output_id){I q=lane_id();if(q>=N*3)return;valid[q]=extract_one(q,N,R,BC,rows,block_offsets,block_rows,row_block,user_offsets,users,graphs+q*G,selected+q*8,input_kind+q*8,input_id+q*8,output_id+q*4);}
void ncc_k5_count(I N,I R,I BC,const I*rows,const I*block_offsets,const I*block_rows,const I*row_block,const I*user_offsets,const I*users,I*valid){I q=lane_id();if(q>=N*3)return;I g[G],sr[8],ik[8],iv[8],ov[4];valid[q]=extract_one(q,N,R,BC,rows,block_offsets,block_rows,row_block,user_offsets,users,g,sr,ik,iv,ov);}
void ncc_k5_queue(I N,const I*valid,const I*prefix,I*queue,I*stats){I q=lane_id();if(q>=N)return;if(valid[q])queue[prefix[q]-1]=q;if(q==N-1)stats[0]=prefix[q];}
void ncc_k5_gather(I B,I start,I N,I R,I BC,const I*queue,const I*stats,const I*rows,const I*block_offsets,const I*block_rows,const I*row_block,const I*user_offsets,const I*users,I*graphs,I*valid,I*selected,I*input_kind,I*input_id,I*output_id){I q=lane_id();if(q>=B)return;I*g=graphs+q*G;valid[q]=0;for(int j=0;j<G;j++)g[j]=0;if(start+q>=stats[0])return;valid[q]=extract_one(queue[start+q],N,R,BC,rows,block_offsets,block_rows,row_block,user_offsets,users,g,selected+q*8,input_kind+q*8,input_id+q*8,output_id+q*4);}
void ncc_k5_gather_cursor(I B,const I*cursor,I N,I R,I BC,const I*queue,const I*stats,const I*rows,const I*block_offsets,const I*block_rows,const I*row_block,const I*user_offsets,const I*users,I*graphs,I*valid,I*selected,I*input_kind,I*input_id,I*output_id){I start=*cursor,q=lane_id();if(q>=B)return;I*g=graphs+q*G;valid[q]=0;for(int j=0;j<G;j++)g[j]=0;if(start+q>=stats[0])return;valid[q]=extract_one(queue[start+q],N,R,BC,rows,block_offsets,block_rows,row_block,user_offsets,users,g,selected+q*8,input_kind+q*8,input_id+q*8,output_id+q*4);}

#ifdef NCC_K5_CPU_QUALIFICATION
/* Execute exactly the device lanes in a serial test harness. */
void k5_set_lane(unsigned);
void k5_extract_batch(I N,I R,I BC,const I*rows,const I*block_offsets,const I*block_rows,const I*row_block,const I*user_offsets,const I*users,I*graphs,I*valid,I*selected,I*input_kind,I*input_id,I*output_id){for(I q=0;q<N*3;q++){k5_set_lane((unsigned)q);ncc_k5_extract(N,R,BC,rows,block_offsets,block_rows,row_block,user_offsets,users,graphs,valid,selected,input_kind,input_id,output_id);}}
#endif
#ifdef NCC_K5_CPU_QUALIFICATION
/* Test the exact device count/queue/gather kernels, not an alternative extractor. */
void k5_tiled_batch(I N,I R,I BC,const I*rows,const I*bo,const I*br,const I*rb,const I*uo,const I*us,I*valid,I*prefix,I*queue,I*stats,I*graphs,I*selected,I*ik,I*iv,I*ov,I*ok){I sum=0;for(I q=0;q<N*3;q++){k5_set_lane((unsigned)q);ncc_k5_count(N,R,BC,rows,bo,br,rb,uo,us,valid);prefix[q]=sum+=valid[q];}for(I q=0;q<N*3;q++){k5_set_lane((unsigned)q);ncc_k5_queue(N*3,valid,prefix,queue,stats);}for(I start=0;start<sum;start+=4){I b=sum-start<4?sum-start:4;for(I q=0;q<b;q++){k5_set_lane((unsigned)q);ncc_k5_gather_cursor(b,&start,N,R,BC,queue,stats,rows,bo,br,rb,uo,us,graphs+start*G,ok+start,selected+start*8,ik+start*8,iv+start*8,ov+start*4);}}}
#endif

/* Qualification entry only: prove the device loop visits each valid queue
 * position once, including a partial final tile. No production dependency. */
void ncc_k5_queue_probe(I capacity,I tile,const I*cursor,const I*stats,I*visits){I q=lane_id();if(q>=tile)return;I pos=*cursor+q;if(pos<0||pos>=capacity||pos>=stats[0])return;visits[pos]++;if(q==0)visits[capacity]++;}
