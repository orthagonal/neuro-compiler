/* Literal scalar subset of E37 expressions.py. Synchronous per-node lanes. */
#include "legacy/e17_history/native_e2/device.h"
static I ncc_dev_e17c_cl(I x,I n){return imin(imax(x,0),n-1);}
static int ncc_dev_e17c_scalar(I t){return t>=2&&t<=11;}
static int ncc_dev_e17c_int(I t){return t>=2&&t<=9;}
static I ncc_dev_e17c_promote(I t){return ncc_dev_e17c_int(t)&&t<6?6:t;}
static int ncc_dev_e17c_candidate(I k){return k==1||k==2||k==4||k==6||k==8||k==9||k==12||k==14||k==19||k==26||k==28||k==30||k==34||k==36||k==37;}
static void ncc_dev_e17c_bin(I op,I l,I r,I*out){I ct=imax(ncc_dev_e17c_promote(l),ncc_dev_e17c_promote(r)),c=-1,f=-1;int shift=op==504||op==511;if(shift)ct=ncc_dev_e17c_promote(l);int u=(ct&1)!=0,fp=l>=10||r>=10,cmp=0;
 if(op==489){c=7;f=45;}if(op==493){c=8;f=46;}if(op==487){c=9;f=47;}if(op==499){c=10+u;f=48;}if(op==480)c=12+u;if(op==482)c=14;if(op==572)c=15;if(op==522)c=16;if(op==504)c=17;if(op==511)c=18+u;
 if(op==508){c=20;f=50;cmp=1;}if(op==479){c=21;f=51;cmp=1;}if(op==503){c=22+4*u;f=52;cmp=1;}if(op==506){c=23+4*u;f=53;cmp=1;}if(op==509){c=24+4*u;f=54;cmp=1;}if(op==510){c=25+4*u;f=55;cmp=1;}if(fp)c=f;int ok=ncc_dev_e17c_scalar(l)&&ncc_dev_e17c_scalar(r)&&c>=0&&(!shift||!fp);out[0]=ok?(cmp?6:ct):-1;out[1]=ok?ct:-1;out[2]=ok?c:-1;}
/* candidate,kind,op,arity,x,y,z,decl type,legacy,base,zero leaf,literal,imm,unsupported */
void ncc_e17c_seed(I N,I T,const I*ac,const I*nodes,const I*terms,const I*first,const I*next,const I*arity,const I*types,const I*refs,const I*reference,const I*arrays,const I*literal,I*info,I*q,I*ty){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*a=nodes+9*o;I k=a[0],tok=ncc_dev_e17c_cl(a[1],T),op=terms[b*(T+1)+tok],x=imax(first[o],0),y=imax(next[b*N+x],0),z=imax(next[b*N+y],0),ar=arity[o];int c=i<ac[b]&&ncc_dev_e17c_candidate(k);const I*t=types+9*o,*l=literal+7*(b*T+tok);I base=-1,imm=0;int lit=0,zero=0,bad=0;I rb=reference[3*o+1];
 if(c){if(k==14){if(refs[2*o+1])base=refs[2*o];if(rb<0||!ncc_dev_e17c_scalar(base)||arrays[8*(b*N+imax(rb,0))]||nodes[9*(b*N+imax(rb,0))]==43)bad=1;}
 if(k==26){if(l[2]){base=l[3];imm=l[4];lit=1;zero=imm==0;}else bad=1;}
 if(k==8){if(op==514)base=6;if(l[5]){imm=l[6];lit=1;zero=imm==0;}else bad=1;}
 if(k==1||k==6||k==19||k==28||k==34||k==36)bad=1;
 if(k==4&&!ncc_dev_e17c_scalar(t[1])&&t[1]!=0)bad=1;
 if(k==37&&(op==482||op==487))bad=1;}
 I*d=info+14*o;d[0]=c;d[1]=k;d[2]=op;d[3]=ar;d[4]=x;d[5]=y;d[6]=z;d[7]=t[1];d[8]=t[2];d[9]=base;d[10]=zero;d[11]=lit;d[12]=imm;d[13]=bad;q[o]=c&&k==30&&ar==1?x:i;ty[o]=base;}
void ncc_e17c_jump(I N,const I*q,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;out[b*N+i]=q[b*N+q[b*N+i]];}
void ncc_e17c_zero(I N,const I*info,const I*q,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;out[o]=info[14*o]&&info[14*(b*N+q[o])+10];}
void ncc_e17c_step(I N,const I*info,const I*ty,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*d=info+14*o;if(!d[0]){out[o]=-1;return;}I k=d[1],op=d[2],ar=d[3],l=ty[b*N+d[4]],r=ty[b*N+d[5]],h=ty[b*N+d[6]],t=d[7],n=d[9],v[3];ncc_dev_e17c_bin(op,l,r,v);int sl=ncc_dev_e17c_scalar(l),sr=ncc_dev_e17c_scalar(r),il=ncc_dev_e17c_int(l);
 if(k==2&&ar==2&&v[2]>=0)n=v[0];
 if(k==12&&ar==3&&sl&&sr&&ncc_dev_e17c_scalar(h))n=imax(ncc_dev_e17c_promote(r),ncc_dev_e17c_promote(h));
 if(k==30&&ar==1&&(l>=0||l< -1))n=l;
 if(k==2&&ar==2&&op==492&&l>=0&&r>=0)n=r;
 if(k==2&&ar==2&&(op==483||op==574)&&sl&&sr)n=6;
 if((k==2||k==9)&&ar==2&&(op==507||k==9)&&sl&&sr)n=l;
 if(k==4&&ar==1&&d[8]&&sl&&(ncc_dev_e17c_scalar(t)||t==0))n=t;
 if(k==37&&ar==1&&(op==489||op==493||op==576)&&sl&&(op!=576||il))n=ncc_dev_e17c_promote(l);
 if(k==37&&ar==1&&op==478&&sl)n=6;
 if(k==37&&ar==1&&(op==490||op==494)&&sl)n=l;out[o]=n;}
/* candidate,type,resolved,opcode,left_cast,right_cast,immediate,null.
 * Status 1 missing seed, 2 unresolved, 4 non-scalar; not a Plan certificate. */
void ncc_e17c_output(I N,const I*info,const I*zero,const I*ty,I*rows,U*status){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*d=info+14*o;I k=d[1],op=d[2],ar=d[3],l=ty[b*N+d[4]],r=ty[b*N+d[5]],t=ty[o],v[3];ncc_dev_e17c_bin(op,l,r,v);I code=-1,lc=-1,rc=-1;int c=d[0];if(c&&k==2&&ar==2&&v[2]>=0&&t==v[0]){code=v[2];lc=rc=v[1];}if(c&&d[11])code=3;if(c&&k==37&&ar==1&&ncc_dev_e17c_scalar(l)&&(op==493||op==576)&&t==ncc_dev_e17c_promote(l)&&(op!=576||ncc_dev_e17c_int(l))){code=op==576?31:l>=10?49:30;lc=ncc_dev_e17c_promote(l);}if(c&&k==37&&ar==1&&op==478&&ncc_dev_e17c_int(l)){code=32;lc=l;}
 I*p=rows+8*o;p[0]=c;p[1]=c?t:-1;p[2]=c&&t>=0;p[3]=code;p[4]=lc;p[5]=rc;p[6]=d[12];p[7]=zero[o];U bad=(d[13]?1:0)|(c&&t<0?2:0)|(c&&t>=0&&t!=0&&!ncc_dev_e17c_scalar(t)?4:0);if(bad)ncc_ptx_atomic_or_u32(status+b,bad);}
/* E37 scalar_plan.dfs_ranks: Euler-tour pointer doubling. */
void ncc_e17c_dfs_seed(I N,const I*ac,const I*nodes,const I*first,const I*next,I*q,I*dist){I b=batch_id(),i=lane_id();if(i>2*N)return;I o=b*(2*N+1)+i,j=i/2;int active=i<2*N&&j<ac[b];I p=-1,f=-1,n=-1;if(active){p=nodes[9*(b*N+j)+4];f=first[b*N+j];n=next[b*N+j];}q[o]=!active?2*N:(i%2==0?(f>=0?2*f:i+1):(n>=0?2*n:p>=0?2*p+1:2*N));dist[o]=active;}
void ncc_e17c_dfs_step(I N,const I*q,const I*dist,I*next,I*out){I b=batch_id(),i=lane_id();if(i>2*N)return;I o=b*(2*N+1)+i,j=b*(2*N+1)+q[o];next[o]=q[j];out[o]=dist[o]+dist[j];}
void ncc_e17c_dfs_output(I N,const I*ac,const I*dist,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*(2*N+1)+2*i;out[2*(b*N+i)]=2*ac[b]-dist[o];out[2*(b*N+i)+1]=2*ac[b]-dist[o+1];}
