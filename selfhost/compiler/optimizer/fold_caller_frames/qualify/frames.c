/* Qualification only: actual C17 lowering and encoding, with a lane shim. */
#include "../../legacy/e17_history/e2_backend/lower_scalar.c"
#include "../../legacy/e17_history/e2_backend/encode.c"
#include "../../compiler/backend/x86_64/abi_coff_unwind/unwind.c"
static unsigned lane;
unsigned ncc_ptx_ctaid_x(void){return lane;}unsigned ncc_ptx_ctaid_y(void){return 0;}unsigned ncc_ptx_ntid_x(void){return 1;}unsigned ncc_ptx_tid_x(void){return 0;}
unsigned ncc_ptx_atomic_or_u32(unsigned*p,unsigned x){unsigned v=*p;*p|=x;return v;}
unsigned long long ncc_ptx_atomic_or_u64(unsigned long long*p,unsigned long long x){unsigned long long v=*p;*p|=x;return v;}
unsigned long long ncc_ptx_atomic_add_u64(unsigned long long*p,unsigned long long x){unsigned long long v=*p;*p+=x;return v;}
unsigned long long ncc_ptx_atomic_cas_u64(unsigned long long*p,unsigned long long e,unsigned long long x){unsigned long long v=*p;if(v==e)*p=x;return v;}
unsigned long long ncc_ptx_atomic_exch_u64(unsigned long long*p,unsigned long long x){unsigned long long v=*p;*p=x;return v;}
int frame_test(I bytes,I mask,B*out,B*uw,int fault){enum{M=96};I h[M*8]={0},a[M*21]={0},wl[4]={0},ws[5]={0,0,M,0,0},len[M]={0},off[M]={0};U err=0;I nf=1;
 ncc_dev_e2_l_prologue(h,a,wl,ws,&err,bytes,mask);I pro=ws[1];
 /* Intentionally clobber every saved SIMD register and every saved GPR. */
 for(int k=0;k<32;k++)if(mask&(1LL<<k)){if(k<16)ncc_dev_e2_w_p2(h,a,wl,ws,&err,X_mov,ncc_dev_e2_regd(k,64),0,2,0x12345678);else ncc_dev_e2_w_p2(h,a,wl,ws,&err,X_pxor,ncc_dev_e2_regd(k,128),0,ncc_dev_e2_regd(k,128),0);}
 ncc_dev_e2_l_epilogue(h,a,wl,ws,&err,bytes,mask);if(err||ws[1]>M)return -1;I n=ws[1],at=0;
 for(I j=0;j<n;j++){B shortb[15],longb[15];I s=0,sy=-1,rel=0,fix=-1;int cur=0;if(!ncc_dev_e2_enc_gpu_template(h[8*j],a+21*j,longb,shortb,len+j,&s,&sy,&rel,&fix,&cur))return -2;off[j]=at;for(I k=0;k<len[j];k++)out[at++]=longb[k];}
 I ranges[2]={0,n};U bad=0;if(fault==1)a[(pro-1)*21+5]+=8;if(fault==2)len[0]=0;
 ncc_bs_unwind(1,M,0,&bytes,&mask,&nf,h,a,ranges,off,len,&n,uw,&bad);if(bad)return -3;return (int)at;
}
void ncc_e7_metadata(I,I,I,I,const I*,const I*,const I*,const B*,const U*,const I*,const I*,const I*,const I*,const B*,const U*,const I*,const I*,B*,B*,B*,B*);
void ncc_bs_fold_candidates(I,const I*,const I*,const I*,const B*,const U*,const I*,const B*,const B*,const B*,B*);
void ncc_bs_fold_commit(I,const B*,I*,I*);
static int encode_all(I*h,I*a,I n,B*out){I at=0;for(I j=0;j<n;j++){if(h[j*8]<0)continue;B shortb[15],longb[15];I l=0,s=0,sy=-1,rel=0,fix=-1;int cur=0;if(!ncc_dev_e2_enc_gpu_template(h[j*8],a+21*j,longb,shortb,&l,&s,&sy,&rel,&fix,&cur))return -1;for(I k=0;k<l;k++)out[at++]=longb[k];}return at;}
int fold_test(int width,int which,int reverse,B*old,B*new){enum{M=32,P=2};I h[M*8]={0},a[M*21]={0},wl[4]={0},ws[5]={0,0,M,0,0},ph[P*16]={0},pa[P*14]={0},entry[M]={0};U err=0;I frame=16,saved=0;B valid=1;I pc=2;
 ncc_dev_e2_l_prologue(h,a,wl,ws,&err,frame,saved);
 ncc_dev_e2_w_p2(h,a,wl,ws,&err,X_mov,ncc_dev_e2_memd(5,width,-1,1,0),-16,ncc_dev_e2_regd(7,width),0);
 /* pad to conservative E7 prologue exclusion boundary */
 while(ws[1]<7)ncc_dev_e2_w_p0(h,a,wl,ws,&err,X_nop);
 ncc_dev_e2_w_p2(h,a,wl,ws,&err,X_mov,ncc_dev_e2_regd(0,width),0,ncc_dev_e2_regd(6,width),0);
 I j=ws[1];ws[4]=0;ncc_dev_e2_w_p2(h,a,wl,ws,&err,X_mov,ncc_dev_e2_regd(10,width),0,ncc_dev_e2_memd(5,width,-1,1,0),-16);
 ncc_dev_e2_w_p2(h,a,wl,ws,&err,X_add,ncc_dev_e2_regd(0,width),0,ncc_dev_e2_regd(10,width),0);
 ws[4]=1;ncc_dev_e2_w_p2(h,a,wl,ws,&err,X_mov,ncc_dev_e2_regd(10,width),0,2,17);
 ncc_dev_e2_l_epilogue(h,a,wl,ws,&err,frame,saved);I n=ws[1],ranges[2]={0,n};if(err)return -1;
 ph[0]=132;ph[1]=width;pa[0]=2;pa[1]=10;pa[2]=13;pa[3]=0;
 /* Negative controls invalidate one certificate, but leave the original code encodable. */
 switch(which){case 1:entry[j]=1;break;case 2:entry[j+1]=1;break;case 3:entry[j+2]=1;break;case 4:ph[0]=133;break;case 5:pa[3]=8;break;case 6:h[8*(j+1)+1]=1;break;case 7:h[8*(j+2)+1]=1;break;case 8:pa[1]=11;break;case 9:a[21*(j+2)+1]=11;break;}
 B clean[M]={0},st[M]={0},ld[M]={0},rr[M]={0},take[M]={0};int before=encode_all(h,a,n,old);if(before<0)return -2;
 for(int k=0;k<M;k++){lane=reverse?M-1-k:k;ncc_e7_metadata(M,P,1,1,h,a,&n,&valid,&err,ranges,ph,pa,&pc,&valid,&err,&frame,&saved,clean,st,ld,rr);}
 for(int k=0;k<M;k++){lane=reverse?M-1-k:k;ncc_bs_fold_candidates(M,h,a,&n,&valid,&err,entry,clean,ld,rr,take);}
 for(int k=0;k<M;k++){lane=reverse?M-1-k:k;ncc_bs_fold_commit(M,take,h,a);}
 int after=encode_all(h,a,n,new);if(after<0)return -3;return (before<<16)|after;}
