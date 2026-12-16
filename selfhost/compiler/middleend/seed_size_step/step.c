/* Original E37 type-propagation overrides not in the E17u scalar/object path. */
#include "compiler/middleend/members_plan_emit_plan_masks/pointer_ops.h"
static I ncc_dev_e17ab_promote(I t){return t>=2&&t<6?6:t;}
void ncc_e17ab_step(I N,const I*info,const I*extra,const I*ty,const I*fp,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*d=info+14*o;if(!d[0])return;I k=d[1],op=d[2],ar=d[3],x=b*N+d[4],y=b*N+d[5],z=b*N+d[6],l=ty[x],r=ty[y],h=ty[z];int fl=ncc_dev_e17e_fp(l);I v=out[o];if(k==12&&ar==3&&(ncc_dev_e17e_ptr(l)||fl)&&ncc_dev_e17e_scalar(r)&&ncc_dev_e17e_scalar(h))v=imax(ncc_dev_e17ab_promote(r),ncc_dev_e17ab_promote(h));if(k==37&&ar==1&&fl&&(op==487||(op==482&&extra[4*x+1])))v=l;if(k==6&&fl&&!extra[4*o])v=fp[34*(b*256+l-2097152)];out[o]=v;}
void ncc_e17ab_complete(I N,const I*info,const I*ty,U*bad){I b=batch_id(),i=lane_id();if(i<N){I o=b*N+i;if(info[14*o]&&ty[o]<0)ncc_ptx_atomic_or_u32(bad+b,1);}}
