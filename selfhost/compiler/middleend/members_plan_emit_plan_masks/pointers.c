/* E37 expressions.py object-pointer propagation. Deliberately excludes
 * function-designator/indirect-call, sizeof, rank-two arrays and literals
 * not yet ported. This is a type-analysis stage, not a Plan certificate. */
#include "pointer_ops.h"
void ncc_e17e_pointer_seed(I N,const I*nodes,const I*types,const I*refs,const I*reference,const I*arrays,I*info,I*ty,U*status){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,base=b*N;I*d=info+14*o;if(!d[0])return;I k=d[1],rb=reference[3*o+1],j=base+imax(rb,0),callee=base+d[4],cb=reference[3*callee+1],ct=base+imax(cb,0);const I*t=types+9*o,*r=types+9*j,*ar=arrays+8*j;
 if(k==14){int fn=rb>=0&&nodes[9*j]==21,ref=rb>=0&&refs[2*o+1];if(ref){d[9]=refs[2*o];d[13]=0;if(ar[0]){if(ar[1]&&ar[6]==1&&r[2]&&r[5]<7)d[9]=ncc_dev_e17e_pointer_to(r[1]);else d[13]=1;}}if(fn){/* direct call callee only; reference return type matches oracle */I p=nodes[9*o+4],po=base+imax(p,0);d[13]=!(p>=0&&nodes[9*po]==6&&info[14*po+4]==i);}if(!ref&&!fn)d[13]=1;}
 if(k==6){if(nodes[9*callee]==14&&cb>=0&&nodes[9*ct]==21&&types[9*ct+2]){d[9]=types[9*ct+1];d[13]=0;}}
 if(k==1||k==28)d[13]=0;
 if(k==4&&(ncc_dev_e17e_ptr(t[1])||ncc_dev_e17e_fp(t[1])))d[13]=0;
 if(k==37&&(d[2]==482||d[2]==487))d[13]=0;
 ty[o]=d[9];if(d[13])ncc_ptx_atomic_or_u32(status+b,1);}
void ncc_e17e_child(I N,const I*info,const I*ty,I*base,I*arrow){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*d=info+14*o;base[o]=ty[b*N+d[4]];arrow[o]=d[2]==496;}
/* Apply precisely the pointer-dependent overrides in the original order,
 * after scalar propagation from the same immutable previous snapshot. */
void ncc_e17e_pointer_step(I N,const I*info,const I*zero,const I*ty,const I*member,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,base=b*N;const I*d=info+14*o;if(!d[0])return;I k=d[1],op=d[2],ar=d[3],x=base+d[4],y=base+d[5],z=base+d[6],l=ty[x],r=ty[y],h=ty[z],t=d[7],n=out[o];int pl=ncc_dev_e17e_ptr(l),pr=ncc_dev_e17e_ptr(r),ph=ncc_dev_e17e_ptr(h),fl=ncc_dev_e17e_fp(l),fr=ncc_dev_e17e_fp(r),fh=ncc_dev_e17e_fp(h),il=ncc_dev_e17e_int(l),ir=ncc_dev_e17e_int(r);int condp=(pr||fr)&&(r==h||(ncc_dev_e17e_int(h)&&zero[z])),condo=(ph||fh)&&ir&&zero[y];
 if(k==12&&ar==3&&(ncc_dev_e17e_scalar(l)||pl||fl)&&(condp||condo))n=condp?r:h;
 if(k==2&&ar==2&&(op==483||op==574)&&(ncc_dev_e17e_scalar(l)||l>=16)&&(ncc_dev_e17e_scalar(r)||r>=16))n=6;
 if((k==2||k==9)&&ar==2&&(op==507||k==9)&&(ncc_dev_e17e_conv(r,l,zero[y])>=0||(l>=16&&l==r)||(k==9&&(op==491||op==495)&&pl&&ir)))n=l;
 if(k==4&&ar==1&&d[8]&&(ncc_dev_e17e_explicit(l,t,zero[x])>=0||(t==0&&(l==0||ncc_dev_e17e_scalar(l)||pl||fl))||(l>=16&&t==l)))n=t;
 if(k==37&&ar==1&&op==478&&(ncc_dev_e17e_scalar(l)||l>=16))n=6;
 if(k==37&&ar==1&&(op==490||op==494)&&(ncc_dev_e17e_scalar(l)||pl))n=l;
 I pt=l>=16777216?l-16777216:l>=1048576?1048576-l:l-16;
 if(((k==37&&ar==1&&op==487&&l>=16)||(k==1&&ar==2&&l>=16&&ir))&&(ncc_dev_e17e_scalar(pt)||ncc_dev_e17e_ptr(pt)||ncc_dev_e17e_fp(pt)||pt< -1))n=pt;
 I pct=l==16||r==16?16:pl||fl?l:r;int eq=(pl||pr||fl||fr)&&ncc_dev_e17e_conv(l,pct,zero[x])>=0&&ncc_dev_e17e_conv(r,pct,zero[y])>=0&&(op==508||op==479);
 if(k==2&&ar==2&&(eq||(l>=16&&l==r&&(op==508||op==479||op==503||op==506||op==509||op==510))))n=6;
 if(k==2&&ar==2&&l>=16&&ir&&(op==489||op==493))n=l;
 if(k==2&&ar==2&&il&&r>=16&&op==489)n=r;
 if(k==2&&ar==2&&l>=16&&l==r&&op==493)n=8;
 if(k==37&&op==482&&ar==1&&(ncc_dev_e17e_scalar(l)||pl||fl||l< -1))n=ncc_dev_e17e_pointer_to(l);
 if(k==28)n=member[2*o+1];out[o]=n;}
void ncc_e17e_pointer_output(I N,const I*info,const I*ty,I*rows,U*status){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*d=info+14*o;I*p=rows+8*o;if(!d[0])return;I t=ty[o],l=ty[b*N+d[4]];if(d[1]==37&&d[3]==1&&d[2]==478&&l>=16){p[3]=32;p[4]=l;}/* Record values are not resolved in E37's public boolean field. */if(t<0&&t>=-1)ncc_ptx_atomic_or_u32(status+b,2);}
