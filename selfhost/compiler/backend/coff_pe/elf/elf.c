/* Device-side ELF64 static executable linker for the fixed E2 ET_REL ABI.
 * Relocation equations match NeuroLinker native/gpu/compiler/linker_kernels.c.
 * No dynamic linking, arbitrary ELF inputs, TLS, weak symbols or archives. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;typedef unsigned long long W;
#define BASE 0x400000ull
#define BAD 0x20000000u
#define PG 4096
static W rd(const B*p,int n){W v=0;for(int i=0;i<n;i++)v|=(W)p[i]<<(8*i);return v;}
static void wr(B*p,W v,int n){for(int i=0;i<n;i++)p[i]=(B)(v>>(8*i));}
static I align(I x,I a){return (x+a-1)&~(a-1);}
static int span(W x,W n,W cap){return x<=cap&&n<=cap-x;}
static void bad(U*s){ncc_ptx_atomic_or_u32(s,BAD);}
static int eq(const B*a,I n,const B*b,I m){if(n!=m)return 0;for(I i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
/* section rows: source offset,size,alignment,dest offset; fixed 9 sections.
 * meta: symbol count, string offset, string length. layout: text end,data start,file end,entry. */
void ncc_bh_init(I cap,I*count,B*valid,U*status,B*file,U*claims){I j=lane_id();if(!j){*count=0;*valid=0;*status=0;}if(j<cap){file[j]=0;claims[j]=0;}}
void ncc_bh_parse(I bn,I C,const B*input,const I*count,const U*ist,const B*iv,I*sec,I*meta,U*status){I b=lane_id();if(b>=bn)return;I*s=sec+b*36,*m=meta+b*3;for(int k=0;k<36;k++)s[k]=0;for(int k=0;k<3;k++)m[k]=0;I n=count[b];const B*p=input+b*C;if(ist[b]||!iv[b]||n<64||n>C||rd(p,4)!=0x464c457f||p[4]!=2||p[5]!=1||p[6]!=1||rd(p+16,2)!=1||rd(p+18,2)!=62||rd(p+20,4)!=1||rd(p+52,2)!=64||rd(p+58,2)!=64||rd(p+60,2)!=9||rd(p+62,2)!=7){bad(status);return;}
 W sh=rd(p+40,8);if(sh<64||!span(sh,576,n)){bad(status);return;}for(int k=1;k<9;k++){const B*q=p+sh+64*k;W off=rd(q+24,8),sz=rd(q+32,8),a=rd(q+48,8),ent=rd(q+56,8);I type=k==1||k==2||k==4?1:k==3||k==8?4:k==5?2:3;W flags=k==1?6:k==2?3:k==3||k==8?0x40:0;
 if(rd(q+4,4)!=(W)type||rd(q+8,8)!=flags||!a||a>PG||(a&(a-1))||!span(off,sz,sh)||off<64||(off&(a-1))||((k==3||k==5||k==8)?(ent!=24||sz%24):ent!=0)){bad(status);return;}
 if((k==3||k==8)&&(rd(q+40,4)!=5||rd(q+44,4)!=(W)(k==3?1:2))){bad(status);return;}if(k==5&&rd(q+40,4)!=6){bad(status);return;}s[k*4]=off;s[k*4+1]=sz;s[k*4+2]=a;}
 if(s[21]<72||s[25]<1||p[s[24]]!=0){bad(status);return;}m[0]=s[21]/24;m[1]=s[24];m[2]=s[25];}
static const B*sym(const B*in,I C,const I*sec,I b,I j){return in+b*C+sec[b*36+20]+j*24;}
static int name(const B*in,I C,const I*m,I b,const B*y,const B**p,I*n){I off=rd(y,4);if(off>=m[b*3+2])return 0;*p=in+b*C+m[b*3+1]+off;*n=0;while(off+*n<m[b*3+2]&&(*p)[*n])(*n)++;return off+*n<m[b*3+2];}
void ncc_bh_symbols(I bn,I C,const B*in,const I*sec,const I*m,U*status){I b=batch_id(),j=lane_id();if(*status||j>=m[b*3])return;const B*y=sym(in,C,sec,b,j),*n;I len,bind=y[4]>>4,type=y[4]&15,si=rd(y+6,2);W v=rd(y+8,8),z=rd(y+16,8);if(!name(in,C,m,b,y,&n,&len)||bind>1||type>3||y[5]||si>2||(!si&&(v||z))||(si&&!span(v,z,sec[b*36+si*4+1]))||(bind&&(!len||type==3))||(!j&&(len||bind||type||si))){bad(status);return;}if(!bind||!si)return;
 for(I u=0;u<=b;u++){I lim=u==b?j:m[u*3];for(I k=1;k<lim;k++){const B*t=sym(in,C,sec,u,k),*q;I qn;if((t[4]>>4)==1&&rd(t+6,2)&&name(in,C,m,u,t,&q,&qn)&&eq(n,len,q,qn)){bad(status);return;}}}}
/* A 16-byte freestanding startup thunk calls the named int(void) entry,
 * then exits with its return code. Text RX and data RW use separate pages. */
void ncc_bh_text(I bn,I*sec,I*l,const U*status){if(lane_id()||*status)return;I p=PG+16;for(I b=0;b<bn;b++){I*s=sec+b*36+4;p=align(p,s[2]);s[3]=p;p+=s[1];}l[0]=p;}
void ncc_bh_data(I bn,I cap,I*sec,I*l,U*status){if(lane_id()||*status)return;I p=align(l[0],PG);l[1]=p;for(I b=0;b<bn;b++){I*s=sec+b*36+8;p=align(p,s[2]);s[3]=p;p+=s[1];}l[2]=p;if(p>cap||l[0]<=PG+16)bad(status);}
void ncc_bh_copy(I C,const B*in,const I*sec,const U*status,B*file){I b=batch_id(),j=lane_id();if(*status)return;for(int k=1;k<=2;k++){const I*s=sec+b*36+k*4;if(j<s[1])file[s[3]+j]=in[b*C+s[0]+j];}}
static int resolve(I bn,I C,const B*in,const I*sec,const I*m,I b,I id,W*v){const B*y=sym(in,C,sec,b,id);I si=rd(y+6,2);if((y[4]>>4)==1){const B*n;I len,found=0;if(!name(in,C,m,b,y,&n,&len))return 0;for(I u=0;u<bn;u++)for(I k=1;k<m[u*3];k++){const B*t=sym(in,C,sec,u,k),*q;I qn;if((t[4]>>4)==1&&rd(t+6,2)&&name(in,C,m,u,t,&q,&qn)&&eq(n,len,q,qn)){if(found)return 0;found=1;b=u;y=t;si=rd(y+6,2);}}if(!found)return 0;}if(si<1||si>2)return 0;*v=BASE+sec[b*36+si*4+3]+rd(y+8,8);return 1;}
void ncc_bh_reloc(I bn,I C,I R,const B*in,const I*sec,const I*m,U*status,U*claims,I*patch){I x=batch_id(),b=x/2,g=x%2+1,j=lane_id();if(j>=R)return;I*z=patch+(x*R+j)*3;z[0]=z[1]=z[2]=0;if(*status)return;const I*s=sec+b*36+g*4,*r=sec+b*36+(g==1?3:8)*4;if(j>=r[1]/24)return;const B*q=in+b*C+r[0]+24*j;W off=rd(q,8),info=rd(q+8,8),a=rd(q+16,8),v;I id=info>>32,t=(U)info,w=t==1?8:4;if(!t)return;if((t!=1&&t!=2&&t!=4&&t!=10&&t!=11)||id<1||id>=m[b*3]||!span(off,w,s[1])||!resolve(bn,C,in,sec,m,b,id,&v)){bad(status);return;}I dst=s[3]+off;v+=a;if(t==2||t==4)v-=BASE+dst;int signed32=v<=2147483647ull||v>=18446744071562067968ull;if((t==10&&v>4294967295ull)||((t==2||t==4||t==11)&&!signed32)){bad(status);return;}for(int k=0;k<w;k++)if(ncc_ptx_atomic_or_u32(claims+dst+k,1)){bad(status);return;}z[0]=dst;z[1]=w;z[2]=(I)v;}
void ncc_bh_patch(I R,const I*patch,const U*status,B*file){I j=lane_id(),x=batch_id();if(*status||j>=R)return;const I*p=patch+(x*R+j)*3;if(p[1])wr(file+p[0],(W)p[2],p[1]);}
static void ph(B*p,W flags,W off,W size){wr(p,1,4);wr(p+4,flags,4);wr(p+8,off,8);wr(p+16,BASE+off,8);wr(p+24,BASE+off,8);wr(p+32,size,8);wr(p+40,size,8);wr(p+48,PG,8);}
void ncc_bh_header(I bn,I C,I en,const B*entry,const B*in,const I*sec,const I*m,const I*l,U*status,B*file){if(lane_id()||*status)return;I found=0,target=0;for(I b=0;b<bn;b++)for(I j=1;j<m[b*3];j++){const B*y=sym(in,C,sec,b,j),*n;I len;if((y[4]>>4)==1&&rd(y+6,2)==1&&name(in,C,m,b,y,&n,&len)&&eq(entry,en,n,len)){if(rd(y+8,8)>=(W)sec[b*36+5]){bad(status);return;}target=sec[b*36+7]+rd(y+8,8);found++;}}if(found!=1){bad(status);return;}file[0]=127;file[1]='E';file[2]='L';file[3]='F';file[4]=2;file[5]=1;file[6]=1;wr(file+16,2,2);wr(file+18,62,2);wr(file+20,1,4);wr(file+24,BASE+PG,8);wr(file+32,64,8);wr(file+52,64,2);wr(file+54,56,2);int hasdata=l[2]>l[1];wr(file+56,hasdata?3:2,2);ph(file+64,5,0,l[0]);if(hasdata)ph(file+120,6,l[1],l[2]-l[1]);B*stack=file+(hasdata?176:120);wr(stack,0x6474e551,4);wr(stack+4,6,4);wr(stack+48,16,8);B*p=file+PG;p[0]=0xe8;wr(p+1,(W)(target-PG-5),4);p[5]=0x89;p[6]=0xc7;p[7]=0xb8;wr(p+8,60,4);p[12]=0x0f;p[13]=0x05;p[14]=0x0f;p[15]=0x0b;}
void ncc_bh_finish(const U*status,const I*l,I*count,B*valid){if(!lane_id()){*valid=*status==0;*count=*status?0:l[2];}}
