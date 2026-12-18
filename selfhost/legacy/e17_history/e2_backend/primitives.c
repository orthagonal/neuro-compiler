/* GPU lane implementations of stable sort, inclusive scan and gather used by
 * the original F-series bindings. Fixed launch widths depend on capacity only. */
#include "compiler/shared/device_abi/device.h"
void ncc_e2_fill(I N,I value,I *out){I b=batch_id(),j=lane_id();if(j<N)out[b*N+j]=value;}
void ncc_e2_fill_u(I N,U value,U *out){I b=batch_id(),j=lane_id();if(j<N)out[b*N+j]=value;}
void ncc_e2_iota(I N,I *out){I b=batch_id(),j=lane_id();if(j<N)out[b*N+j]=j;}
/* Merge each adjacent sorted run, scatter at lower/upper bound in opposite
 * run. Unique output index even with ties (left run precedes right run). */
void ncc_e2_merge(I N,I width,const I *keys,const I *perm,I *next,I *np){I b=batch_id(),j=lane_id();if(j>=N)return;I base=b*N;I start=j/(2*width)*(2*width),mid=imin(start+width,N),end=imin(start+2*width,N);I left=j<mid,lo=left?mid:start,hi=left?end:mid;I key=keys[base+j];while(lo<hi){I m=lo+(hi-lo)/2;I v=keys[base+m];if(v<key||(!left&&v==key))lo=m+1;else hi=m;}I dest=left?j+lo-mid:j-mid+lo;next[base+dest]=key;np[base+dest]=perm[base+j];}
void ncc_e2_gather(I N,const I *source,const I *perm,I *out){I b=batch_id(),j=lane_id();if(j<N)out[b*N+j]=source[b*N+perm[b*N+j]];}
/* Snapshot Hillis-Steele scan; mode 0=sum,1=max,2=reverse min. */
void ncc_e2_scan(I N,I step,int mode,const I *in,I *out){I b=batch_id(),j=lane_id();if(j>=N)return;I k=b*N+j,v=in[k];if(mode==2){if(j+step<N)v=imin(v,in[k+step]);}else if(j>=step)v=mode?imax(v,in[k-step]):v+in[k-step];out[k]=v;}
void ncc_e2_exclusive(I N,const I *scan,I *out){I b=batch_id(),j=lane_id();if(j<=N)out[b*(N+1)+j]=j?scan[b*N+j-1]:0;}
void ncc_e2_block_offsets(I C,I K,const I *sorted,const I *offset,I *block){I b=batch_id(),j=lane_id();if(j>K)return;I key=j*(C+1),lo=0,hi=C;while(lo<hi){I mid=lo+(hi-lo)/2;if(sorted[b*C+mid]<key)lo=mid+1;else hi=mid;}block[b*(K+1)+j]=offset[b*(C+1)+lo];}
void ncc_e2_first_last(I K,const I *offset,I *first,I *last){I b=batch_id(),j=lane_id();if(j<K){first[b*K+j]=offset[b*(K+1)+j];last[b*K+j]=imax(first[b*K+j],offset[b*(K+1)+j+1]-1);}}
void ncc_e2_call_flags(I O,const I *count,const I *h,I *flags){I b=batch_id(),j=lane_id();if(j<O){I z=h[(b*O+j)*16];flags[b*O+j]=j<count[b]&&z>=7&&z<=9;}}
void ncc_e2_ra_valid(I B,const U *producer,const U *mir,const U *status,unsigned char *valid){I j=lane_id();if(j<B)valid[j]=!producer[j]&&!mir[j]&&!status[j];}
void ncc_e2_ra_counts(I B,const I *counts,I *out){I j=lane_id();if(j<B){out[3*j]=counts[8*j+5];out[3*j+1]=counts[8*j+4];out[3*j+2]=counts[8*j+2];}}
void ncc_e2_edge_offsets(I G,I P,I T,const I *sorted,const I *offset,I *out){I b=batch_id(),j=lane_id();if(j>G)return;I key=j*3*(P+1),lo=0,hi=T;while(lo<hi){I mid=lo+(hi-lo)/2;if(sorted[b*T+mid]<key)lo=mid+1;else hi=mid;}out[b*(G+1)+j]=offset[b*(T+1)+lo];}
void ncc_e2_active_blocks(I K,I G,const I *rcount,const I *active,unsigned char *out){I b=batch_id(),j=lane_id();if(j<K+G)out[b*(K+G)+j]=j<K?j<rcount[3*b+2]:active[b*G+j-K]!=0;}
/* Machine lowering metadata. Every scatter is atomic or disjoint. */
static void ncc_dev_e2_minword(I*p,I x){unsigned long long old=*(unsigned long long*)p;while(x<(I)old){unsigned long long seen=ncc_ptx_atomic_cas_u64((unsigned long long*)p,old,(unsigned long long)x);if(seen==old)break;old=seen;}}
void ncc_e2_machine_counts(I B,const I*counts,I*nf){I j=lane_id();if(j<B)nf[j]=counts[8*j+7];}
void ncc_e2_machine_entry(I K,I F,const I*counts,const I*blocks,const unsigned char*valid,I*entry){I b=batch_id(),j=lane_id();if(j<K&&valid[b]&&j<counts[8*b+2]){I f=blocks[(b*K+j)*4];if(f>=0&&f<F&&blocks[(b*K+j)*4+2])ncc_dev_e2_minword(entry+b*F+f,j);}}
void ncc_e2_machine_first(I N,I H,I F,const I*count,const I*h,const unsigned char*valid,I*first){I b=batch_id(),j=lane_id();if(j<N&&valid[b]&&j<count[b]){I f=h[(b*H+j)*16+5];if(f>=0&&f<F)ncc_dev_e2_minword(first+b*F+f,j);}}
void ncc_e2_machine_first_block(I N,I H,I K,I F,const I*first,const I*h,I*entry,I*firstblock){I b=batch_id(),f=lane_id();if(f<F){I j=first[b*F+f];firstblock[b*F+f]=j<N?h[(b*H+j)*16+4]:-1;if(entry[b*F+f]==K)entry[b*F+f]=-1;}}
void ncc_e2_machine_ranges(I N,I T,I F,const I*keys,const I*offsets,I*out,I*count){I b=batch_id(),j=lane_id();if(j>F)return;I key=j*(N+1),lo=0,hi=T;while(lo<hi){I mid=lo+(hi-lo)/2;if(keys[b*T+mid]<key)lo=mid+1;else hi=mid;}out[b*(F+1)+j]=offsets[b*(T+1)+lo];if(!j)count[b]=offsets[b*(T+1)+T];}
void ncc_e2_machine_sentinel(I B,I N,const I*physical_count,const I*count,I*rowmap,const unsigned char*valid){I b=lane_id();if(b<B&&valid[b]&&physical_count[b]>=0&&physical_count[b]<=N)rowmap[b*(N+1)+physical_count[b]]=count[b];}
void ncc_e2_machine_blockmap(I N,I K,const I*blockoff,const I*rowmap,I*blockmap){I b=batch_id(),j=lane_id();if(j<K){I k=blockoff[b*(K+1)+j];blockmap[b*K+j]=k>=0&&k<=N?rowmap[b*(N+1)+k]:-1;}}
void ncc_e2_fill_bytes(I N,unsigned char v,unsigned char*out){I b=batch_id(),j=lane_id();if(j<N)out[b*N+j]=v;}
