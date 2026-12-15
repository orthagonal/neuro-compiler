/* Literal D5 forest expand5 / combos5 / compute5. Frontier waves and
 * immutable readiness snapshots replace cooperative grid barriers.
 * All fact IDs and root path counts remain on the device. */
#include "legacy/e17_history/native_e2/device.h"
#define FK 413
#define FL 15
#define NCC_FACT
#include "forest_fact.h"
#undef NCC_FACT
/* ctl: root, edge_count, error, reachable_count, resolved_count, raw_count.
 * root missing=2, capacity=1, incomplete/cycle=4. */
void ncc_e4_forest_seed(I B,I T,I C,I root,const I*tc,const I*chartctl,const I*fs,const I*heads,I*ctl,I*seen){I b=lane_id();if(b>=B)return;I*v=ctl+6*b;for(I j=0;j<6;j++)v[j]=0;v[0]=-1;v[5]=-1;if(chartctl[6*b+3]||!chartctl[6*b+4]){v[2]=4;return;}I r=ncc_dev_e4_find(T,heads+b*(T+1)*FK,fs+5*b*C,0,root,tc[b]);v[0]=r;if(r<0)v[2]=2;else seen[b*C+r]=1;}
void ncc_e4_forest_expand(I T,I C,I E,const I*chartctl,const I*terms,const unsigned char*scope,const I*accept,const I*state,const I*term,const I*ptr,const I*choices,const I*fs,const I*heads,const I*old,I*seen,I*expanded,I*head,I*edges,I*ctl){ncc_e4_forest_expand_fact(batch_id(),lane_id(),T,C,E,chartctl,terms,scope,accept,state,term,ptr,choices,fs,heads,old,seen,expanded,head,edges,ctl);}
void ncc_e4_forest_reach_check(I C,const I*chartctl,const I*seen,const I*expanded,I*ctl){I b=batch_id(),i=lane_id();if(i<C&&i<chartctl[6*b]&&seen[b*C+i]&&!expanded[b*C+i])ncc_ptx_atomic_or_u64((unsigned long long*)(ctl+6*b+2),4);}
void ncc_e4_forest_reduce(I C,I E,I limit,const I*chartctl,const I*expanded,const I*head,const I*edges,const I*kind,const I*role,const I*old,I*ready,I*summary,I*ctl){ncc_e4_forest_reduce_fact(batch_id(),lane_id(),C,E,limit,chartctl,expanded,head,edges,kind,role,old,ready,summary,ctl);}
void ncc_e4_forest_finish(I B,I C,const I*summary,I*ctl){I b=lane_id();if(b>=B)return;I*v=ctl+6*b;if(!v[2]&&v[3]!=v[4])v[2]=4;if(!v[2]&&v[0]>=0)v[5]=summary[FL*(b*C+v[0])];}
/* D5 occurrence-tree traceback. One lane per occurrence, rank selection
 * contracts terminal chains; separate fork waves and list-rank doubling.
 * Candidate status is raw structural eligibility, NOT lexical validity. */
void ncc_e4_trace_seed(I B,I R,I C,I limit,const I*forestctl,I*ctl,I*task){I slot=lane_id();if(slot>=B*R)return;I b=slot/R,r=slot%R,*v=ctl+5*slot;for(I j=0;j<5;j++)v[j]=0;const I*f=forestctl+6*b;if(f[2]||f[5]>=limit){v[3]=-3;return;}if(r>=f[5])return;v[0]=1;v[3]=1;I*t=task+9*C*slot;t[0]=f[0];t[1]=r;t[2]=0;t[3]=-1;t[4]=0;for(I j=5;j<9;j++)t[j]=-1;}
void ncc_e4_trace_snapshot(I slots,I*ctl){I s=lane_id();if(s<slots&&ctl[5*s+3]==1)ctl[5*s+2]=ctl[5*s];}
void ncc_e4_trace_wave(I R,I C,I E,I F,I T,I limit,const I*tc,const I*heads,const I*edges,const I*summary,const I*kind,const I*role,I*ctl,I*task){I slot=batch_id(),j=lane_id(),b=slot/R;I*v=ctl+5*slot;if(j>=C||v[3]!=1||j<v[1]||j>=v[2])return;I*ts=task+9*C*slot,*t=ts+9*j;const I*h=heads+b*F,*e=edges+4*b*E,*s=summary+FL*b*F;I id=t[0],rank=t[1],l=t[2],a=-3,ch=-1,rest=-1,pair=-1;for(I step=0;step<=tc[b];step++){a=-3;for(I k=h[id];k>=0&&a==-3;k=e[4*k+3]){I ea=e[4*k],ek=ea>=0?kind[ea]:-1,er=ea>=0?role[ea]:-1;for(I m=0;m<3&&a==-3;m++)for(I r=0;r<FL;r++){I p=ncc_dev_e4_pair(ea,ek,er,l,m,r);if(p<0)continue;I w=ncc_dev_e4_weight(limit,s,e[4*k+1],e[4*k+2],p);if(rank<w){a=ea;ch=e[4*k+1];rest=e[4*k+2];pair=p;break;}rank-=w;}}if(a==-3){ncc_ptx_atomic_or_u64((unsigned long long*)(v+4),1);return;}if(a!=-2)break;id=rest;l=pair%FL;}if(a==-2){ncc_ptx_atomic_or_u64((unsigned long long*)(v+4),1);return;}if(a==-1){t[5]=-1;return;}I k=(I)ncc_ptx_atomic_add_u64((unsigned long long*)v,2);if(k>C-2){ncc_ptx_atomic_or_u64((unsigned long long*)(v+4),2);return;}I weight=ncc_dev_e4_lane(s,rest,pair%FL);if(weight<=0){ncc_ptx_atomic_or_u64((unsigned long long*)(v+4),1);return;}t[5]=a;t[6]=k;t[7]=k+1;I*x=ts+9*k,*y=x+9;x[0]=ch;x[1]=rank/weight;x[2]=pair/FL;x[3]=j;x[4]=0;x[5]=-1;x[6]=-1;x[7]=-1;x[8]=2*(k+1);y[0]=rest;y[1]=rank%weight;y[2]=pair%FL;y[3]=t[3];y[4]=t[4]+1;y[5]=-1;y[6]=-1;y[7]=-1;y[8]=2*j+1;}
void ncc_e4_trace_advance(I slots,I*ctl){I i=lane_id();if(i>=slots)return;I*v=ctl+5*i;if(v[3]==1){if(v[4])v[3]=-2;else v[1]=v[2];}}
void ncc_e4_trace_complete(I slots,I*ctl){I i=lane_id();if(i>=slots)return;I*v=ctl+5*i;if(v[3]==1&&v[0]!=v[1])v[3]=-4;}
void ncc_e4_trace_rank_init(I C,const I*ctl,const I*task,I*out){I s=batch_id(),i=lane_id();if(i>=2*C)return;I*z=out+4*C*s+2*i;z[0]=-1;z[1]=0;if(ctl[5*s+3]!=1||i>=2*ctl[5*s])return;const I*t=task+9*C*s+9*(i/2);if(i&1)z[0]=t[8];else{z[0]=t[5]>=0?2*t[6]:i+1;z[1]=t[5]>=0;}}
void ncc_e4_trace_rank_step(I C,const I*ctl,const I*src,I*dst){I s=batch_id(),i=lane_id();if(i>=2*C)return;const I*a=src+4*C*s,*x=a+2*i;I*y=dst+4*C*s+2*i;I p=x[0],w=x[1];if(ctl[5*s+3]==1&&p>=0){w+=a[2*p+1];p=a[2*p];}y[0]=p;y[1]=w;}
void ncc_e4_trace_emit(I R,I C,I F,I NC,const I*tc,const I*fs,const I*kind,const I*role,const I*task,const I*rank,I*ctl,I*rows,I*states){I s=batch_id(),j=lane_id(),b=s/R;I*v=ctl+5*s;const I*a=rank+4*C*s,*t=task+9*C*s;I total=a[1];int ok=v[3]==1&&a[0]==-1&&total>=0&&total<NC;if(j==0){states[s]=ok?total+1:v[3]==1?-2:v[3];if(ok){I*z=rows+6*NC*s;z[0]=kind[177];z[1]=0;z[2]=tc[b];z[3]=-1;z[4]=0;z[5]=role[177];}}if(!ok||j>=C||j>=v[0]||t[9*j+5]<0)return;const I*x=t+9*j,*f=fs+5*b*F;I row=1+total-a[4*j+1],owner=x[3]<0?0:1+total-a[4*x[3]+1],id=t[9*x[6]],*z=rows+6*(NC*s+row);z[0]=kind[x[5]];z[1]=f[5*id];z[2]=f[5*id+2];z[3]=owner;z[4]=x[4];z[5]=role[x[5]];}
