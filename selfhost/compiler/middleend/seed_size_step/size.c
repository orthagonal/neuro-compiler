/* Exact E37 sizeof expression subset, using already qualified layout rows. */
#include "compiler/middleend/members_plan_emit_plan_masks/pointer_ops.h"
static I ncc_dev_e17ab_cl(I x,I n){return imin(imax(x,0),n-1);}
static I ncc_dev_e17ab_size(I t){return t==2||t==3?1:t==4||t==5?2:t==6||t==7||t==10?4:t==8||t==9||t==11?8:0;}
void ncc_e17ab_size(I N,I M,I T,const I*ac,const I*nodes,const I*desc,const I*cst,const I*decl,const I*types,const I*ref,const I*arrays,const I*layout,const I*lit,const I*info,const I*q,I*out,I*anc,const I*mtab,const I*msize,const I*mcount,const I*tc,const I*index,const I*keys,const I*perm,const I*unique){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,base=b*N;const I*a=nodes+9*base,*d=info+14*base,*t=types+9*base,*r=ref+3*base,*ar=arrays+8*base,*l=layout+11*base,*x=d+14*i,*ty=t+9*i;I k=x[1],p=a[9*i+4],c=x[4],obj=q[base+c],rb=r[3*obj+1],binding=imax(rb,0),ptrnode=q[base+d[14*obj+4]],pb=r[3*ptrnode+1],ptrbind=imax(pb,0),pt=t[9*ptrbind+1],el=ncc_dev_e17e_pointee(pt);I ss=ty[5]>0||ncc_dev_e17e_fp(ty[4])?8:ncc_dev_e17ab_size(ty[4]);if(ty[4]<-1&&ty[5]==0){I ai=-500000-ty[4];ss=ai>=0&&ai<1024&&ai<mcount[b]?msize[b*1024+ai]:ty[4]>=-N?l[11*ncc_dev_e17ab_cl(-ty[4]-1,N)+2]:0;}int sok=k==36&&decl[11*o+2]&&ty[0]==1&&ss>0;I ck=cst[6*(b*M+ncc_dev_e17ab_cl(desc[4*o],M))];int expr=i<ac[b]&&k==36&&ck==69&&x[3]==1;int named=expr&&a[9*obj]==14&&rb>=0&&l[11*binding+8];I es=ncc_dev_e17e_ptr(el)?8:ncc_dev_e17ab_size(el);if(el< -1){I ai=-500000-el;es=ai>=0&&ai<1024&&ai<mcount[b]?msize[b*1024+ai]:el>=-N?l[11*ncc_dev_e17ab_cl(-el-1,N)+2]:0;}I extent=ar[8*ptrbind+7];int arr_element=a[9*ptrbind]!=31&&ar[8*ptrbind]&&ar[8*ptrbind+1]&&ar[8*ptrbind+6]==1&&extent>0&&l[11*ptrbind+8]&&l[11*ptrbind+9]>0&&l[11*ptrbind+9]%extent==0;I derefsize=arr_element?l[11*ptrbind+9]/extent:es;int deref=expr&&a[9*obj]==37&&d[14*obj+2]==487&&d[14*obj+3]==1&&a[9*ptrnode]==14&&pb>=0&&(arr_element||(ncc_dev_e17e_ptr(pt)&&es>0&&(!ar[8*ptrbind]||a[9*ptrbind]==31)));I subidx=q[base+d[14*obj+5]],tok=ncc_dev_e17ab_cl(a[9*subidx+1],T),bound=ar[8*ptrbind+1]&&ar[8*ptrbind+6]==1,subsize=bound?l[11*ptrbind+9]/imax(ar[8*ptrbind+7],1):es;int sub=expr&&a[9*obj]==1&&d[14*obj+3]==2&&a[9*ptrnode]==14&&pb>=0&&(bound||(ncc_dev_e17e_ptr(pt)&&!ar[8*ptrbind]))&&subsize>0&&a[9*subidx]==26&&lit[7*(b*T+tok)+2];/* A member operand does not undergo array-to-pointer conversion in sizeof.
 * Resolve the field through the existing owner-qualified member index. Only
 * a named, statically typed base is admitted by this early (pre-wave) pass. */
 I member_size=0;
 if(expr&&a[9*obj]==28&&d[14*obj+3]==1&&a[9*ptrnode]==14&&pb>=0&&pb<N&&t[9*ptrbind]==1){
  I op=d[14*obj+2],rec=op==496?ncc_dev_e17e_pointee(pt):op==497?pt:-1,owner=-rec-1;
  const I *ix=index+5*base,*query=ix+5*obj,*ks=keys+base,*pr=perm+base;
  if(rec<-1&&owner<N&&query[0]){I key=owner*(tc[b]+1)+query[1],lo=0,hi=N;
   while(lo<hi){I mid=lo+(hi-lo)/2;if(ks[mid]<key)lo=mid+1;else hi=mid;}
   if(lo<N&&ks[lo]==key&&unique[base+lo]){I field=pr[lo];if(field>=0&&field<N&&ix[5*field+4]&&l[11*field+4])member_size=l[11*field+6];}
  }
 }
 out[3*o]=sok||named||deref||sub||member_size>0;out[3*o+1]=member_size>0?member_size:sub?subsize:deref?derefsize:named?l[11*binding+9]:ss;out[3*o+2]=named||deref||sub||member_size>0;anc[o]=i<ac[b]&&p>=0&&k!=36?ncc_dev_e17ab_cl(p,N):i;}
