/* Literal D5 sparse chart closure. Separate kernel barriers replace the
 * original cooperative grid barrier; fact IDs may differ, sets may not. */
#include "legacy/e17_history/native_e2/device.h"
#define K5 413
#define NCC_FACT
#include "chart_fact.h"
#undef NCC_FACT
void ncc_e2_chart_validate(I T,const I*tc,const I*terms,const unsigned char*scope,const U*status,I*ctl){I b=batch_id(),i=lane_id(),n=tc[b];if(i>=T)return;if(status[b]||n<1||n>T||(i<n&&(terms[b*(T+1)+i]<478||terms[b*(T+1)+i]>=577||scope[b*T+i]>3)))ncc_ptx_atomic_or_u64((unsigned long long*)(ctl+6*b+3),4);}
void ncc_e2_chart_seeds(I T,I C,I H,const I*tc,const I*accept,I*fs,unsigned long long*keys,I*ctl){I b=batch_id(),r=lane_id(),p=r/K5,z=r%K5;if(r>=(T+1)*K5||p>tc[b]||!accept[z])return;ncc_dev_e3_emit(p,z,p,-1,T,H,C,ctl+6*b,fs+5*C*b,keys+H*b);}
void ncc_e2_chart_seeds_root(I T,I C,I H,const I*tc,const I*accept,I*fs,unsigned long long*keys,I*ctl){I b=batch_id(),r=lane_id(),p=r/K5,z=r%K5;if(r>=(T+1)*K5||p>tc[b]||!accept[z])return;ncc_dev_e3_emit(p,z,p,tc[b],T,H,C,ctl+6*b,fs+5*C*b,keys+H*b);}
void ncc_e2_chart_snapshot(I B,I C,I*ctl){I b=lane_id();if(b>=B)return;I*v=ctl+6*b;if(v[3]||v[4])return;if(v[0]>C){v[3]=1;return;}v[5]=v[0];if(v[1]==v[5])v[4]=1;}
void ncc_e2_chart_index(I T,I C,I*fs,I*fwd,I*rev,const I*ctl){ncc_e2_chart_index_fact(batch_id(),lane_id(),T,C,fs,fwd,rev,ctl);}
static void ncc_dev_e3_propagate(I T,I C,I H,const I*terms,const unsigned char*scope,const I*state,const I*cp,const I*cr,const I*rp,const I*rr,const I*tp,const I*tr,const I*fwd,const I*rev,I*fs,unsigned long long*keys,I*ctl,I logical){ncc_dev_e3_propagate_fact(batch_id(),lane_id(),T,C,H,terms,scope,state,cp,cr,rp,rr,tp,tr,fwd,rev,fs,keys,ctl,logical);}
void ncc_e2_chart_propagate(I T,I C,I H,const I*terms,const unsigned char*scope,const I*state,const I*cp,const I*cr,const I*rp,const I*rr,const I*tp,const I*tr,const I*fwd,const I*rev,I*fs,unsigned long long*keys,I*ctl){ncc_dev_e3_propagate(T,C,H,terms,scope,state,cp,cr,rp,rr,tp,tr,fwd,rev,fs,keys,ctl,-1);}
void ncc_e2_chart_propagate_root(I T,I C,I H,const I*terms,const unsigned char*scope,const I*state,const I*cp,const I*cr,const I*rp,const I*rr,const I*tp,const I*tr,const I*fwd,const I*rev,I*fs,unsigned long long*keys,I*ctl,const I*tc){ncc_dev_e3_propagate(T,C,H,terms,scope,state,cp,cr,rp,rr,tp,tr,fwd,rev,fs,keys,ctl,tc[batch_id()]);}
void ncc_e2_chart_advance(I B,I*ctl){I b=lane_id();if(b>=B)return;I*v=ctl+6*b;if(v[3]||v[4])return;v[1]=v[5];v[2]++;if(v[0]==v[1])v[4]=1;}
void ncc_e2_chart_finish(I B,I*ctl){I b=lane_id();if(b>=B)return;I*v=ctl+6*b;if(!v[3]&&!v[4])v[3]=2;}
