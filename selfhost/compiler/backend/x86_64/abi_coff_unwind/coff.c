/* Native translation of windows_target/coff.py, CoffWriter.run.
 * Ordered device stages. All capacities are host metadata; all logical sizes,
 * claims, prefixes, status and payloads remain on device. No ABI conversion. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
#define BAD (1u<<23)
static void le(B*p,unsigned long long x,int n){for(int k=0;k<n;k++)p[k]=(B)(x>>(8*k));}
static I align4(I x){return (x+3)&~3LL;}
static int within(I at,I len,I end){return at>=0&&len>=0&&at<=end&&len<=end-at;}
static void bad(U*err,I b){ncc_ptx_atomic_or_u32(err+b,BAD);}
static const B names4[32]={'.','t','e','x','t',0,0,0,'.','d','a','t','a',0,0,0,'.','p','d','a','t','a',0,0,'.','x','d','a','t','a',0,0};
void ncc_ax_init(I TC,I DC,I S,I CAP,const U*status,U*err,I*nsy,I*prefix,U*seen,U*tc,U*dc,B*out){I b=batch_id(),j=lane_id();if(!j){err[b]=status[b];nsy[b]=3;}if(j<S){prefix[b*S+j]=0;seen[b*S+j]=0;}if(j<TC)tc[b*TC+j]=0;if(j<DC)dc[b*DC+j]=0;if(j<CAP)out[b*CAP+j]=0;}
void ncc_ax_count(I S,I L,const I*head,const I*namelen,I*nsy,I*prefix,U*err){I b=batch_id(),j=lane_id();if(j>=S||!head[b*S+j])return;I n=namelen[b*S+j];if(n<=0||n>=L){bad(err,b);return;}ncc_ptx_atomic_add_u64((unsigned long long*)(nsy+b),1);prefix[b*S+j]=n+1;}
void ncc_ax_scan(I S,I step,const I*src,I*dst){I b=batch_id(),j=lane_id();if(j<S)dst[b*S+j]=src[b*S+j]+(j>=step?src[b*S+j-step]:0);}
void ncc_ax_validate(I F,I S,I L,I M,I R,I TC,I DC,const I*text_size,const I*data_size,const I*alignment,const I*nf,const I*fnbase,const I*fnsize,const I*meta,const I*head,const I*map,const I*tr,const I*dr,const I*nt,const I*nd,const B*text,const B*data,const B*valid,const I*nsy,U*seen,U*tc,U*dc,U*err){
 I b=batch_id(),j=lane_id(),f=nf[b],ts=text_size[b],ds=data_size[b],a=alignment[b],t=nt[b],d=nd[b],ns=nsy[b];
 if(!valid[b]||f<=0||f>F||f>21845||ts<0||ts>TC||ds<0||ds>DC||a<1||a>8192||(a&(a-1))||t<0||t>M||t>65535||d<0||d>R||d>65535||ns<3||ns>S+3){if(!j)bad(err,b);return;}
 if(j<f){I k=b*(F+1)+j,v=fnbase[k],n=fnsize[b*F+j];if(n<=0||!within(v,n,ts)||fnbase[k+1]<v+n)bad(err,b);}
 if(j<S&&head[b*S+j]){const I*m=meta+(b*S+j)*8;I id=map[b*S+j],sec=m[3],v=m[4],bind=m[1];if(id<3||id>=ns||sec<0||sec>2||(bind!=0&&bind!=1)||(sec==1&&(v<0||v>=f))||(sec==2&&(m[5]<=0||!within(v,m[5],ds)))||(sec==0&&bind!=1)){bad(err,b);}else if(ncc_ptx_atomic_or_u32(seen+b*S+id-3,1))bad(err,b);}
 if(j<t){const I*r=tr+(b*M+j)*4;I at=r[0];if(!within(at,4,ts)||r[1]<3||r[1]>=ns||(r[2]!=2&&r[2]!=4)||r[3]!=-4)bad(err,b);else for(int k=0;k<4;k++)if(text[b*TC+at+k]||ncc_ptx_atomic_or_u32(tc+b*TC+at+k,1))bad(err,b);}
 if(j<d){const I*r=dr+(b*R+j)*2;I at=r[0];if(!within(at,8,ds)||r[1]<3||r[1]>=ns)bad(err,b);else for(int k=0;k<8;k++)if(data[b*DC+at+k]||ncc_ptx_atomic_or_u32(dc+b*DC+at+k,1))bad(err,b);}
}
/* layout [raw0,size0,...raw3,size3, rel0..3, symptr,strptr,total,strsize] */
static void ncc_dev_ax_layout(I stride,I S,I CAP,const I*ts,const I*ds,const I*nf,const I*nt,const I*nd,const I*nsy,const I*prefix,U*err,I*layout,I*count,B*valid){I b=batch_id();if(lane_id())return; I*z=layout+b*16;for(int j=0;j<16;j++)z[j]=0;count[b]=0;valid[b]=0;if(err[b]){err[b]|=BAD;return;}I f=nf[b],sizes[4]={ts[b],ds[b],12*f,stride*f},rc[4]={nt[b],nd[b],3*f,0},at=180;for(int j=0;j<4;j++){z[2*j]=at;z[2*j+1]=sizes[j];at=align4(at+sizes[j]);}for(int j=0;j<4;j++){z[8+j]=at;at=align4(at+10*rc[j]);}z[12]=at;z[13]=at+18*nsy[b];z[15]=4+prefix[b*S+S-1];z[14]=z[13]+z[15];if(z[14]<184||z[14]>CAP||z[14]>=4294967296LL){err[b]|=BAD;return;}count[b]=z[14];valid[b]=1;}
void ncc_ax_layout(I S,I CAP,const I*ts,const I*ds,const I*nf,const I*nt,const I*nd,const I*nsy,const I*prefix,U*err,I*layout,I*count,B*valid){ncc_dev_ax_layout(20,S,CAP,ts,ds,nf,nt,nd,nsy,prefix,err,layout,count,valid);}
void ncc_bs_coff_layout(I S,I CAP,const I*ts,const I*ds,const I*nf,const I*nt,const I*nd,const I*nsy,const I*prefix,U*err,I*layout,I*count,B*valid){ncc_dev_ax_layout(64,S,CAP,ts,ds,nf,nt,nd,nsy,prefix,err,layout,count,valid);}
static void ncc_dev_ax_emit(I stride,I F,I S,I L,I M,I R,I TC,I DC,I CAP,const I*align,const I*nf,const I*fnbase,const I*fnsize,const B*uw,const B*names,const I*namelen,const I*meta,const I*head,const I*map,const I*tr,const I*dr,const I*nt,const I*nd,const B*text,const B*data,const I*nsy,const I*prefix,const I*layout,const B*valid,B*out){I b=batch_id(),j=lane_id();if(!valid[b])return;const I*z=layout+b*16;B*p=out+b*CAP;I f=nf[b],rc[4]={nt[b],nd[b],3*f,0};
 if(!j){le(p,0x8664,2);le(p+2,4,2);le(p+8,z[12],4);le(p+12,nsy[b],4);le(p+z[13],z[15],4);}
 if(j<4){B*q=p+20+40*j;for(int k=0;k<8;k++)q[k]=names4[j*8+k];le(q+16,z[j*2+1],4);if(z[j*2+1])le(q+20,z[j*2],4);if(rc[j])le(q+24,z[8+j],4);le(q+32,rc[j],2);I da=1;for(int k=0;k<14;k++)if(align[b]==(1LL<<k))da=k+1;le(q+36,j==0?0x60500020u:j==1?((da<<20)|0xc0000040u):0x40300040u,4);}
 if(j<z[1])p[z[0]+j]=text[b*TC+j];if(j<z[3])p[z[2]+j]=data[b*DC+j];
 if(j<f){I v=fnbase[b*(F+1)+j];B*q=p+z[4]+12*j;le(q,v,4);le(q+4,v+fnsize[b*F+j],4);le(q+8,stride*j,4);for(int k=0;k<stride;k++)p[z[6]+stride*j+k]=uw[(b*F+j)*stride+k];for(int k=0;k<3;k++){q=p+z[10]+10*(3*j+k);le(q,12*j+4*k,4);le(q+4,k==2?2:0,4);le(q+8,3,2);}}
 if(j<nt[b]){const I*r=tr+(b*M+j)*4;B*q=p+z[8]+10*j;le(q,r[0],4);le(q+4,r[1],4);le(q+8,4,2);}
 if(j<nd[b]){const I*r=dr+(b*R+j)*2;B*q=p+z[9]+10*j;le(q,r[0],4);le(q+4,r[1],4);le(q+8,1,2);}
 if(j<3){I sec=j==2?4:j+1;B*q=p+z[12]+18*j;for(int k=0;k<8;k++)q[k]=names4[(sec-1)*8+k];le(q+12,sec,2);q[16]=3;}
 if(j<S&&head[b*S+j]){I i=b*S+j,n=namelen[i],np=prefix[i]-n-1;const I*m=meta+i*8;B*q=p+z[12]+18*map[i];le(q+4,np+4,4);le(q+8,m[3]==1?fnbase[b*(F+1)+m[4]]:m[3]==2?m[4]:0,4);le(q+12,m[3],2);le(q+14,m[3]==1?32:0,2);q[16]=m[1]==1?2:3;for(I k=0;k<n;k++)p[z[13]+4+np+k]=names[i*L+k];}
}
void ncc_ax_emit(I F,I S,I L,I M,I R,I TC,I DC,I CAP,const I*align,const I*nf,const I*fnbase,const I*fnsize,const B*uw,const B*names,const I*namelen,const I*meta,const I*head,const I*map,const I*tr,const I*dr,const I*nt,const I*nd,const B*text,const B*data,const I*nsy,const I*prefix,const I*layout,const B*valid,B*out){ncc_dev_ax_emit(20,F,S,L,M,R,TC,DC,CAP,align,nf,fnbase,fnsize,uw,names,namelen,meta,head,map,tr,dr,nt,nd,text,data,nsy,prefix,layout,valid,out);}
void ncc_bs_coff_emit(I F,I S,I L,I M,I R,I TC,I DC,I CAP,const I*align,const I*nf,const I*fnbase,const I*fnsize,const B*uw,const B*names,const I*namelen,const I*meta,const I*head,const I*map,const I*tr,const I*dr,const I*nt,const I*nd,const B*text,const B*data,const I*nsy,const I*prefix,const I*layout,const B*valid,B*out){ncc_dev_ax_emit(64,F,S,L,M,R,TC,DC,CAP,align,nf,fnbase,fnsize,uw,names,namelen,meta,head,map,tr,dr,nt,nd,text,data,nsy,prefix,layout,valid,out);}
