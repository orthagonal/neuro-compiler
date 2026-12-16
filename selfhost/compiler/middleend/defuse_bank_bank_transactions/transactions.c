/* Tensor operations from R11/qualify.py, generalize.py and R10/tensor_stack.py.
 * Input contracts are normalized MIR proof packets, not production ResidentMIR.
 * I is int64. No host count or decision reads. Caller validates capacities. */
#include "legacy/e17_history/native_e2/device.h"
void ncc_e13_substitute(I N,I R,const I*refs,const I*active,const I*dst,const I*src,const I*definition,const I*certified,I*out,I*live){
 I b=batch_id(),q=lane_id();if(q>=N*R)return;I j=q/R;I v=refs[b*N*R+q];I allow=certified[b]!=0;
 out[b*N*R+q]=(allow&&v==dst[b])?src[b]:v;
 if(q%R==0)live[b*N+j]=active[b*N+j]&&(!allow||j!=definition[b]);
}
void ncc_e13_schedule_init(I B,U*bad){I b=lane_id();if(b<B)bad[b]=0;}
void ncc_e13_schedule_inverse(I N,const I*perm,I*inv,U*bad){I b=batch_id(),i=lane_id();if(i>=N)return;I pos=-1,count=0;for(I j=0;j<N;j++)if(perm[b*N+j]==i){pos=j;count++;}inv[b*N+i]=pos;if(count!=1)ncc_ptx_atomic_or_u32(bad+b,1u);}
void ncc_e13_schedule_pairs(I N,I R,const I*read,const I*write,const I*valid,const I*inv,U*bad){
 I b=batch_id(),q=lane_id();if(q>=N*N)return;I i=q/N,j=q%N;if(i>=j||inv[b*N+i]<=inv[b*N+j])return;
 if(!valid[b*N+i]||!valid[b*N+j]){ncc_ptx_atomic_or_u32(bad+b,2u);return;}
 I x=(b*N+i)*R,y=(b*N+j)*R;
 for(I r=0;r<R;r++)if((write[x+r]&&(read[y+r]||write[y+r]))||(read[x+r]&&write[y+r])){ncc_ptx_atomic_or_u32(bad+b,4u);return;}
}
void ncc_e13_schedule_finish(I B,const U*bad,I*ok){I b=lane_id();if(b<B)ok[b]=bad[b]==0;}
/* R10 may-owner fixed point. One lane per block/byte/owner. A dense adjacency
 * is a storage representation of the same original src/dst edge tensor. */
void ncc_e13_stack_seed(I B,I N,I O,I*ins,I*reach){I q=lane_id();if(q<B*N*O)ins[q]=q<N*O&&q%O==0;if(q<B)reach[q]=q==0;}
void ncc_e13_stack_round(I B,I N,I O,const I*adj,const I*last,const I*old,const I*reach,I*next,I*nr){
 I q=lane_id();if(q>=B*N*O)return;I b=q/(N*O),j=q/O%N,o=q%O;I v=b==0&&o==0,rv=b==0;
 for(I p=0;p<B;p++)if(adj[p*B+b]&&reach[p]){I s=last[p*N+j];v=v||(s!=0?s==o:old[(p*N+j)*O+o]);rv=1;}
 next[q]=v;if(j==0&&o==0)nr[b]=rv;
}
void ncc_e13_stack_check(I B,I N,I O,const I*need,const I*ins,const I*reach,const I*localbad,U*bad){
 I q=lane_id();if(q>=B*N)return;I b=q/N;I count=0,req=0,missing=0;for(I o=0;o<O;o++){I k=q*O+o;count+=ins[k]!=0;req=req||need[k];missing=missing||(need[k]&&!ins[k]);}
 if(missing||(req&&count!=1)||!reach[b]||*localbad)ncc_ptx_atomic_or_u32(bad,1u);
}
/* Same two-layer MLP ReLU as archived R11. E8 dense/top kernels reused. */
void ncc_e13_relu(I R,I N,const float*x,float*y){I b=batch_id(),j=lane_id();if(b<R&&j<N){float v=x[b*N+j];y[b*N+j]=v>0?v:0;}}
void ncc_e13_mask(I R,I N,const float*x,const I*mask,float*y){I b=batch_id(),j=lane_id();if(b<R&&j<N)y[b*N+j]=mask[b*N+j]?x[b*N+j]:-1000000000.0f;}
void ncc_e13_positive(I R,const float*x,I*y){I j=lane_id();if(j<R)y[j]=x[j]>0.0f;}
/* R11's B[k][i:i+N] = [A[k][i+j] for j in perm], on the packed
 * instruction rows. Rejecting a permutation leaves the packet unchanged. */
void ncc_e13_schedule_apply(I N,I R,const I*rows,const I*perm,const I*ok,I*out){
 I b=batch_id(),q=lane_id();if(q>=N*R)return;I j=q/R,k=q%R;I p=ok[b]?perm[b*N+j]:j;if(p<0||p>=N)p=j;out[b*N*R+q]=rows[(b*N+p)*R+k];
}
