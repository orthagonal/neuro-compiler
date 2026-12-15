/* Literal D5 per-region ambiguity fallback. Original GPU path uses
 * one worker per region; D5.13 cooperative unique-trace path is separate.
 * Event and topology scratch arrays are flattened 64-bit tensors. */
#include "decode.h"
#define K(i) x[6*(i)]
#define B(i) x[6*(i)+1]
#define E(i) x[6*(i)+2]
#define P(i) x[6*(i)+3]
#define R(i) x[6*(i)+5]
static void ncc_dev_e5b_push(I*ev,I i,I sc,I tm,I nm,I td,I order){I*v=ev+5*i;v[0]=sc;v[1]=nm;v[2]=tm;v[3]=order;v[4]=td;}
static I ncc_dev_e5b_cmp(const I*a,const I*b){for(I i=0;i<4;i++)if(a[i]!=b[i])return a[i]<b[i]?-1:1;return 0;}
static void ncc_dev_e5b_swap(I*e,I a,I b){for(I i=0;i<5;i++){I v=e[5*a+i];e[5*a+i]=e[5*b+i];e[5*b+i]=v;}}
static void ncc_dev_e5b_sift(I*e,I p,I n){while(2*p+1<n){I c=2*p+1;if(c+1<n&&ncc_dev_e5b_cmp(e+5*c,e+5*(c+1))<0)c++;if(ncc_dev_e5b_cmp(e+5*p,e+5*c)>=0)break;ncc_dev_e5b_swap(e,p,c);p=c;}}
static void ncc_dev_e5b_sort(I*e,I n){for(I i=n/2-1;i>=0;i--)ncc_dev_e5b_sift(e,i,n);for(I i=n-1;i>0;i--){ncc_dev_e5b_swap(e,0,i);ncc_dev_e5b_sift(e,0,i);}}
static I ncc_dev_e5b_lookup(const I*ev,I n,I sc,I name,I time){I lo=0,hi=n;while(lo<hi){I m=lo+(hi-lo)/2;const I*v=ev+5*m;if(v[0]<sc||(v[0]==sc&&(v[1]<name||(v[1]==name&&v[2]<=time))))lo=m+1;else hi=m;}if(lo&&ev[5*(lo-1)]==sc&&ev[5*(lo-1)+1]==name)return ev[5*(lo-1)+4];return -1;}
static I ncc_dev_e5b_core_parent(I k){return k==23||k==1||k==28||k==63;}
static I ncc_dev_e5b_scope_kind(I k){return k==81||k==38||k==18||k==37||k==40||k==45||k==78||k==89||k==29;}
static I ncc_dev_e5b_binary(I k){return k==8||k==6||k==16||k==19;}
static I ncc_dev_e5b_prepare_scope(const I *x,I n,I t,I *mem){
 I *end=mem,*root=end+n,*name=root+n,*decl=name+n,*first=decl+n,*scope=first+n,*suffix=scope+n,*selected=suffix+n,*ct=selected+n,*op=ct+n;
 for(I i=0;i<n;i++){
  if(x[i*6+1]<0||x[i*6+2]<x[i*6+1]||x[i*6+2]>t||x[i*6+3]>=i||x[i*6+3]<-1||(!i&&P(i)!=-1)||(i&&P(i)<0)||(i&&B(i)<B(i-1)))return 0;
  I p=P(i),k=K(i);if(p>=0&&(B(i)<B(p)||E(i)>E(p)))return 0;
  end[i]=i+1;name[i]=t;decl[i]=first[i]=suffix[i]=n;selected[i]=-1;
  root[i]=p>=0&&ncc_dev_e5b_core_parent(K(p))&&(ncc_dev_e5b_core_parent(k)||k==24)?root[p]:i;
  scope[i]=p<0?-1:ncc_dev_e5b_scope_kind(K(p))?p:scope[p];
 }
 for(I i=n-1;i>=0;i--){I p=P(i);if(p>=0){if(end[i]>end[p])end[p]=end[i];first[p]=i;}}
 for(I i=0;i<n;i++){I k=K(i),p=P(i);if(k==24&&B(i)<name[root[i]])name[root[i]]=B(i);if(p>=0&&!ncc_dev_e5b_core_parent(K(p))&&ncc_dev_e5b_core_parent(k)&&decl[p]==n)decl[p]=i;if(k==40&&p>=0&&ncc_dev_e5b_core_parent(K(p))&&suffix[root[p]]==n)suffix[root[p]]=i;}
 return 1;
}
static void ncc_dev_e5b_check_operators(const I *x,I n,I t,const I *prec,const I*terms,I *mem,unsigned char *bad){
 I *end=mem,*root=end+n,*name=root+n,*decl=name+n,*first=decl+n,*scope=first+n,*suffix=scope+n,*selected=suffix+n,*ct=selected+n,*op=ct+n;
 I c=-1;for(I j=0;j<t;j++){while(c+1<n&&B(c+1)<=j)c++;I u=c;while(u>=0&&E(u)<=j)u=P(u);if(u>=0&&B(u)<=j){ct[u]++;if(prec[terms[j]]>op[u])op[u]=(I)prec[terms[j]];}}
 for(I i=0;i<n;i++){I k=K(i);op[i]=k==19?3:ncc_dev_e5b_binary(k)&&ct[i]==1?op[i]:0;bad[3*i]=ncc_dev_e5b_binary(k)&&!op[i];}
 for(I i=0;i<n;i++){I p=P(i);if(p>=0&&op[i]>0&&op[p]>0&&!(op[p]==3&&R(i)==23)){I ar=op[p]==2||op[p]==3;bad[3*i+1]=op[i]<op[p]||(op[i]==op[p]&&(ar?(R(i)==18||R(i)==7):R(i)==21));}
  if(p>=0&&K(i)==16&&(K(p)==32||(K(p)==12&&R(i)==1)))bad[3*i+1]=1;
  if(K(i)==38){I ds=decl[i]<n?decl[i]:n-1;I s=suffix[ds];if(s<n)selected[s]=i;}}
 }
static I ncc_dev_e5b_collect_events(const I *x,I n,I t,const I *spell,const I *terms,I *mem,I *ev){
 I *end=mem,*root=end+n,*name=root+n,*decl=name+n,*first=decl+n,*scope=first+n,*suffix=scope+n,*selected=suffix+n,*ct=selected+n,*op=ct+n;
 I ne=0;
 for(I i=0;i<n;i++){
  I k=K(i),p=P(i),ds=decl[i]<n?decl[i]:n-1,ename=name[ds],time=end[ds],td=0;
  I param=k==61||k==62;
  if(k==62||k==31){ename=B(i);time=end[i];}if(k==38)time=i;
  if(k==48){I spec=first[p>=0?p:0];if(spec>=n)spec=n-1;for(I j=B(spec);j<E(spec);j++)td|=terms[j]==565;}
  if((param||k==48||k==31||k==38)&&ename<t&&scope[i]>=0){ncc_dev_e5b_push(ev,ne,scope[i],time,spell[ename],td,i);ne++;}
  if(param&&p>=0&&K(p)==40&&selected[p]>=0&&ename<t){I fn=selected[p],fd=decl[fn]<n?decl[fn]:n-1;ncc_dev_e5b_push(ev,ne,fn,end[fd],spell[ename],0,n+i);ne++;}
 }
 return ne;
}
static I ncc_dev_e5b_validate_scope_node5(const I*x,I n,I t,const I*spell,const unsigned char*imported,unsigned char*bad,I*mem,const I*ev,I ne,I i){
 I *end=mem,*scope=mem+5LL*n;
  I k=K(i);if((k==85||k==44)&&B(i)<E(i)&&B(i)<t){I sc=scope[i],v=-1,d=0;while(sc>=0&&d<128){if(v<0)v=ncc_dev_e5b_lookup(ev,ne,sc,spell[B(i)],i);sc=scope[sc];d++;}if(v<0)v=imported[B(i)]!=0;bad[3*i+2]=v!=(k==85)||sc>=0;}
  /* C17 6.7.6.3p11: when an identifier in a parameter declaration
   * could be a typedef name or a parameter name, prefer the typedef.
   * A pure identifier-list consisting solely of visible typedef names is
   * the ambiguous case; do not reject mixed ordinary-name K&R lists here. */
  if(k==40){I count=0,alltd=1,other=0;
   for(I j=i+1;j<end[i];j=end[j]){if(P(j)!=i){other=1;break;}if(K(j)==62){I sc=scope[i],v=-1,d=0;while(sc>=0&&d++<128){if(v<0)v=ncc_dev_e5b_lookup(ev,ne,sc,spell[B(j)],i);sc=scope[sc];}if(v<0)v=imported[B(j)]!=0;count++;if(v!=1)alltd=0;}else if(K(j)!=60)other=1;}
   if(count&&alltd&&!other)bad[3*i+2]=1;
  }
 return !(bad[3*i]||bad[3*i+1]||bad[3*i+2]);
}
static I ncc_dev_e5b_local5(const I*x,I n,I*mem){
 I*end=mem,*named=mem+10LL*n,*open=mem+11LL*n;
 for(I i=n-1;i>=0;--i){I k=K(i),nm=k==24,oi=0,then=-1,els=-1,last=-1,types=0,td=0;
  for(I j=i+1;j<end[i];j=end[j]){if(P(j)!=i)return 0;I q=K(j),r=R(j);last=j;if(ncc_dev_e5b_core_parent(k))nm|=named[j];if(r==22)then=j;if(r==13)els=j;
   if(k==31&&r==24&&(q==16||q==6))return 0;
   if(q==85||q==84||q==76||q==86||q==30||q==7){types++;td|=q==85;}
  }
  if((k==23&&!nm)||(k==1&&nm))return 0;
  if((k==22||k==71)&&td&&types>1)return 0;
  if(k==45){oi=els<0||K(els)==60||open[els];if(els>=0&&K(els)!=60&&then>=0&&open[then])return 0;}
  else if(k==89||k==37||k==78||k==53||k==13||k==26)oi=last>=0&&open[last];
  named[i]=nm;open[i]=oi;
 }return 1;
}
static I ncc_dev_e5b_validate(const I*x,I n,I t,const I*spell,const I*terms,const I*prec,const unsigned char*imported,I*mem,I*ev,unsigned char*bad){for(I i=0;i<12*n;i++)mem[i]=0;for(I i=0;i<3*n;i++)bad[i]=0;if(!ncc_dev_e5b_prepare_scope(x,n,t,mem))return -1;if(!ncc_dev_e5b_local5(x,n,mem))return 0;ncc_dev_e5b_check_operators(x,n,t,prec,terms,mem,bad);I ne=ncc_dev_e5b_collect_events(x,n,t,spell,terms,mem,ev);ncc_dev_e5b_sort(ev,ne);for(I i=0;i<n;i++)if(!ncc_dev_e5b_validate_scope_node5(x,n,t,spell,imported,bad,mem,ev,ne,i))return 0;return 1;}
/* Snapshot readiness before any worker writes its status. Region status:
 * 0 pending, 1 unique, 2 no valid tree, 3 nonunique, 5 cap, 6 decode, 7 topology. */
void ncc_e5b_ready(I T,const I*regionctl,const I*regions,const I*regionof,const I*prior,const I*state,I*ready){I b=batch_id(),j=lane_id();if(j>=T)return;I base=b*T;ready[base+j]=0;if(j>=regionctl[b]||state[base+j])return;const I*v=regions+5*(base+j);for(I p=v[2];p<v[3];p++){I prev=prior[base+p];if(prev>=0&&state[base+regionof[base+prev]]!=1)return;}ready[base+j]=1;}
void ncc_e5b_bind(I T,const I*regionof,const I*prior,const I*ready,const unsigned char*imported,unsigned char*binding){I b=batch_id(),j=lane_id();if(j>=T)return;I base=b*T,reg=regionof[base+j];if(reg<0||!ready[base+reg])return;I p=prior[base+j];binding[base+j]=p>=0?binding[base+p]:imported[base+j];}
/* All ranks of one independent ready region, scratch reused. No CPU
 * selection or fallback. The original D5 ambiguous-worker algorithm. */
void ncc_e5b_solve(I T,I C,I Ecap,I lim,I stride,I sk,const I*regionctl,const I*regions,const I*ready,const I*fs,const I*heads,const I*edges,const I*summary,const I*kind,const I*role,const I*terms,const I*spell,const I*prec,unsigned char*binding,I*chosen,I*rows,I*ordinals,I*stacks,I*memory,I*events,unsigned char*badrows,I*state,I*nodes,I*attempts){I b=batch_id(),j=lane_id();if(j>=T)return;I base=b*T;if(j>=regionctl[b]||!ready[base+j])return;const I*v=regions+5*(base+j),*f=fs+5*b*C,*h=heads+b*C,*e=edges+4*b*Ecap,*sums=summary+FL*b*C;I begin=v[2],t=v[3]-begin,off=stride*(base+begin),nc=stride*t,sc=sk*t,total=ncc_dev_e5b_count(v[0],v[1],lim,kind,sums);I*out=chosen+6*off,*x=rows+6*off,*ord=ordinals+off,*st=stacks+4*sk*(base+begin),*mem=memory+12*off,*ev=events+10*off;const I*tt=terms+b*(T+1)+begin,*sp=spell+b*(T+1)+begin;unsigned char*bad=badrows+3*off,*im=binding+base+begin;I n=0,stat=2;nodes[base+j]=0;attempts[base+j]=0;if(total>=lim){state[base+j]=5;return;}for(I rank=0;rank<total;rank++){attempts[base+j]++;I k=ncc_dev_e5b_decode_region(lim,nc,sc,rank,v,f,h,e,sums,kind,role,x,ord,st);if(k<0){state[base+j]=6;return;}I ok=ncc_dev_e5b_validate(x,k,t,sp,tt,prec,im,mem,ev,bad);if(ok<0){state[base+j]=7;return;}if(!ok)continue;if(!n){n=k;for(I i=0;i<6*k;i++)out[i]=x[i];stat=1;}else{I eq=k==n;for(I i=0;i<6*k&&eq;i++)if(out[i]!=x[i])eq=0;if(!eq){state[base+j]=3;return;}}}if(stat==1){if(!ncc_dev_e5b_prepare_scope(out,n,t,mem)){state[base+j]=7;return;}I ne=ncc_dev_e5b_collect_events(out,n,t,sp,tt,mem,ev);ncc_dev_e5b_sort(ev,ne);for(I p=0;p<t;p++){I x0=ncc_dev_e5b_lookup(ev,ne,0,sp[p],n+1);if(x0>=0)im[p]=(unsigned char)x0;}}nodes[base+j]=n;state[base+j]=stat;}
void ncc_e5b_layout(I Bcap,I T,I NC,const I*tc,const I*regionctl,const I*regstatus,const I*state,const I*nodes,const I*kind,const I*role,I*offset,I*rows,I*count,I*status){I b=lane_id();if(b>=Bcap)return;I base=b*T;count[b]=0;status[b]=regstatus[b];if(regstatus[b]!=1)return;I n=1;for(I j=0;j<regionctl[b];j++){if(state[base+j]!=1){status[b]=state[base+j]==2?2:4;return;}offset[base+j]=n;n+=nodes[base+j]-1;if(n>NC){status[b]=4;return;}}I*x=rows+6*b*NC;x[0]=kind[177];x[1]=0;x[2]=tc[b];x[3]=-1;x[4]=0;x[5]=role[177];count[b]=n;status[b]=1;}
void ncc_e5b_pack(I T,I stride,I NC,const I*regionof,const I*regions,const I*nodes,const I*offset,const I*status,const I*chosen,I*rows){I b=batch_id(),lane=lane_id();if(lane>=T*stride||status[b]!=1)return;I base=b*T,reg=regionof[base+lane/stride];if(reg<0)return;I begin=regions[5*(base+reg)+2],j=lane-stride*begin;if(j<1||j>=nodes[base+reg])return;I off=offset[base+reg];const I*x=chosen+6*(stride*base+lane);I*d=rows+6*(b*NC+off+j-1);d[0]=x[0];d[1]=x[1]+begin;d[2]=x[2]+begin;d[3]=x[3]==0?0:off+x[3]-1;d[4]=x[3]==0?reg:x[4];d[5]=x[5];}
