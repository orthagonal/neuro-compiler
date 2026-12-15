/* Ordinary ELF64 ET_REL static input adapter. Device-side section validation,
 * layout, exact symbol resolution and relocations. No dynamic linking, TLS,
 * COMDAT, weak/common definitions or GOT construction. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;typedef unsigned long long W;
#define PG 4096
#define BASE 0x400000ull
#define BAD 0x20000000u
#define S 64
#define STRIDE 8
#define SM 7
static W rd(const B*p,int n){W v=0;for(int k=0;k<n;k++)v|=(W)p[k]<<(8*k);return v;}
static void wr(B*p,W v,int n){for(int k=0;k<n;k++)p[k]=(B)(v>>(8*k));}
static int span(W p,W z,W n){return p<=n&&z<=n-p;}
static I align(I p,I a){return (p+a-1)&~(a-1);}
static void bad(U*s){ncc_ptx_atomic_or_u32(s,BAD);}
static int eq(const B*a,I n,const B*b,I m){if(n!=m)return 0;for(I j=0;j<n;j++)if(a[j]!=b[j])return 0;return 1;}
/* row: type, flags, offset, size, alignment, destination, link, info.
 * meta: section count, symtab index, symbol count, string offset, string size, relocation count, input size. */
void ncc_bk_elf_parse(I Bn,I C,I R,const B*input,const I*count,const U*ist,const B*iv,I*sections,I*meta,U*status){I b=lane_id();if(b>=Bn)return;I*s=sections+b*S*STRIDE,*m=meta+b*SM;for(I j=0;j<S*STRIDE;j++)s[j]=0;for(int j=0;j<SM;j++)m[j]=0;const B*p=input+b*C;I n=count[b];if(ist[b]||!iv[b]||n<64||n>C||rd(p,4)!=0x464c457f||p[4]!=2||p[5]!=1||p[6]!=1||rd(p+16,2)!=1||rd(p+18,2)!=62||rd(p+20,4)!=1||rd(p+52,2)!=64||rd(p+58,2)!=64){bad(status);return;}W sh=rd(p+40,8),ns=rd(p+60,2);if(ns<2||ns>S||sh<64||!span(sh,64*ns,n)){bad(status);return;}
 I sym=0;for(I k=1;k<(I)ns;k++){const B*q=p+sh+64*k;W ty=rd(q+4,4),fl=rd(q+8,8),off=rd(q+24,8),z=rd(q+32,8),a=rd(q+48,8),ent=rd(q+56,8),link=rd(q+40,4),info=rd(q+44,4);if(!a)a=1;if(a>PG||(a&(a-1))||z>(W)C||off>(W)n||(ty!=8&&(!span(off,z,n)||(z&&off<64)))||(fl&0x600)||((fl&2)&&((ty!=1&&ty!=8)||(fl&4&&fl&1)))||ty==17){bad(status);return;}if(ty==2){if(sym||ent!=24||z%24||z<24||link>=ns){bad(status);return;}sym=k;}if(ty==4&&(ent!=24||z%24||link>=ns||info>=ns||!info)){bad(status);return;}if(ty==9){bad(status);return;}I*r=s+k*STRIDE;r[0]=ty;r[1]=fl;r[2]=off;r[3]=z;r[4]=a;r[6]=link;r[7]=info;}
 if(!sym){bad(status);return;}const I*t=s+sym*STRIDE,*str=s+t[6]*STRIDE;if(str[0]!=3||str[3]<1||p[str[2]]||t[3]/24>R){bad(status);return;}I nr=0;for(I k=1;k<(I)ns;k++){const I*r=s+k*STRIDE;if(r[0]==4){if(r[6]!=sym){bad(status);return;}if(s[r[7]*STRIDE+1]&2){nr+=r[3]/24;if(nr>R){bad(status);return;}}}}
 m[0]=ns;m[1]=sym;m[2]=t[3]/24;m[3]=str[2];m[4]=str[3];m[5]=nr;m[6]=n;
}
static const B*symat(const B*in,I C,const I*s,const I*m,I b,I j){return in+b*C+s[(b*S+m[b*SM+1])*STRIDE+2]+24*j;}
static int name(const B*in,I C,const I*m,I b,const B*y,const B**p,I*n){I off=rd(y,4),z=m[b*SM+4];if(off>=z)return 0;*p=in+b*C+m[b*SM+3]+off;*n=0;while(off+*n<z&&(*p)[*n])(*n)++;return off+*n<z;}
static int normaldef(const I*m,I b,I si){return si>0&&si<m[b*SM];}
void ncc_bk_elf_symbols(I Bn,I C,const B*in,const I*s,const I*m,U*status){I b=batch_id(),j=lane_id();if(*status||j>=m[b*SM+2])return;const B*y=symat(in,C,s,m,b,j),*nm;I n,bind=y[4]>>4,ty=y[4]&15,si=rd(y+6,2);W v=rd(y+8,8),z=rd(y+16,8);if(!name(in,C,m,b,y,&nm,&n)||bind>1||ty>4||(y[5]&~3)||(!si&&(v||z))||(si!=0&&si!=0xfff1&&!normaldef(m,b,si))||(normaldef(m,b,si)&&!span(v,z,s[(b*S+si)*STRIDE+3]))||(!j&&(n||bind||ty||si))||(bind&&!n)){bad(status);return;}if(!bind||!si)return;
 for(I u=0;u<=b;u++)for(I k=1;k<(u==b?j:m[u*SM+2]);k++){const B*t=symat(in,C,s,m,u,k),*q;I qn;if((t[4]>>4)==1&&rd(t+6,2)&&name(in,C,m,u,t,&q,&qn)&&eq(nm,n,q,qn)){bad(status);return;}}}
void ncc_bk_elf_layout(I Bn,I cap,I*s,const I*m,I*l,U*status){if(lane_id()||*status)return;I p=PG+16;for(I b=0;b<Bn;b++)for(I k=1;k<m[b*SM];k++){I*r=s+(b*S+k)*STRIDE;if((r[1]&6)==6){p=align(p,r[4]);r[5]=p;p+=r[3];}}l[0]=p;p=align(p,PG);l[1]=p;for(I b=0;b<Bn;b++)for(I k=1;k<m[b*SM];k++){I*r=s+(b*S+k)*STRIDE;if((r[1]&6)==2){p=align(p,r[4]);r[5]=p;p+=r[3];}}l[2]=p;if(p>cap||l[0]<=PG+16)bad(status);}
void ncc_bk_elf_copy(I C,const B*in,const I*s,const I*m,const U*status,B*out){I b=batch_id(),j=lane_id();if(*status||j>=C)return;for(I k=1;k<m[b*SM];k++){const I*r=s+(b*S+k)*STRIDE;if((r[1]&2)&&r[0]!=8&&j<r[3])out[r[5]+j]=in[b*C+r[2]+j];}}
static int resolve(I Bn,I C,const B*in,const I*s,const I*m,I b,I id,W*v){const B*y=symat(in,C,s,m,b,id);I si=rd(y+6,2);if((y[4]>>4)==1){const B*n;I len,found=0;if(!name(in,C,m,b,y,&n,&len))return 0;for(I u=0;u<Bn;u++)for(I k=1;k<m[u*SM+2];k++){const B*t=symat(in,C,s,m,u,k),*q;I qn;if((t[4]>>4)==1&&rd(t+6,2)&&name(in,C,m,u,t,&q,&qn)&&eq(n,len,q,qn)){if(found)return 0;found=1;b=u;y=t;si=rd(y+6,2);}}if(!found)return 0;}if(si==0xfff1){*v=rd(y+8,8);return 1;}if(!normaldef(m,b,si))return 0;const I*r=s+(b*S+si)*STRIDE;if(!(r[1]&2))return 0;*v=BASE+r[5]+rd(y+8,8);return 1;}
void ncc_bk_elf_reloc(I Bn,I C,I R,const B*in,const I*s,const I*m,U*status,U*claims,I*patch){I b=batch_id(),j=lane_id();if(j>=R)return;I*z=patch+(b*R+j)*3;z[0]=z[1]=z[2]=0;if(*status||j>=m[b*SM+5])return;I at=j;for(I k=1;k<m[b*SM];k++){const I*r=s+(b*S+k)*STRIDE;if(r[0]!=4)continue;const I*t=s+(b*S+r[7])*STRIDE;if(!(t[1]&2))continue;if(at>=r[3]/24){at-=r[3]/24;continue;}const B*q=in+b*C+r[2]+at*24;W off=rd(q,8),info=rd(q+8,8),a=rd(q+16,8),v;I id=info>>32,ty=(U)info,w=ty==1?8:4;if(!ty)return;if((ty!=1&&ty!=2&&ty!=4&&ty!=10&&ty!=11)||id<1||id>=m[b*SM+2]||!span(off,w,t[3])||!resolve(Bn,C,in,s,m,b,id,&v)){bad(status);return;}I dst=t[5]+off;v+=a;if(ty==2||ty==4)v-=BASE+dst;int signed32=v<=2147483647ull||v>=18446744071562067968ull;if((ty==10&&v>4294967295ull)||((ty==2||ty==4||ty==11)&&!signed32)){bad(status);return;}for(int i=0;i<w;i++)if(ncc_ptx_atomic_or_u32(claims+dst+i,1)){bad(status);return;}z[0]=dst;z[1]=w;z[2]=v;return;}bad(status);}
static void ph(B*p,W flags,W off,W size){wr(p,1,4);wr(p+4,flags,4);wr(p+8,off,8);wr(p+16,BASE+off,8);wr(p+24,BASE+off,8);wr(p+32,size,8);wr(p+40,size,8);wr(p+48,PG,8);}
void ncc_bk_elf_header(I Bn,I C,I en,const B*entry,const B*in,const I*s,const I*m,const I*l,U*status,B*file){if(lane_id()||*status)return;I found=0,target=0;for(I b=0;b<Bn;b++)for(I j=1;j<m[b*SM+2];j++){const B*y=symat(in,C,s,m,b,j),*n;I len,si=rd(y+6,2);if((y[4]>>4)!=1||!normaldef(m,b,si)||!name(in,C,m,b,y,&n,&len)||!eq(entry,en,n,len))continue;const I*r=s+(b*S+si)*STRIDE;if((r[1]&6)!=6||rd(y+8,8)>=(W)r[3]){bad(status);return;}target=r[5]+rd(y+8,8);found++;}if(found!=1){bad(status);return;}file[0]=127;file[1]='E';file[2]='L';file[3]='F';file[4]=2;file[5]=1;file[6]=1;wr(file+16,2,2);wr(file+18,62,2);wr(file+20,1,4);wr(file+24,BASE+PG,8);wr(file+32,64,8);wr(file+52,64,2);wr(file+54,56,2);int hasdata=l[2]>l[1];wr(file+56,hasdata?3:2,2);ph(file+64,5,0,l[0]);if(hasdata)ph(file+120,6,l[1],l[2]-l[1]);B*stack=file+(hasdata?176:120);wr(stack,0x6474e551,4);wr(stack+4,6,4);wr(stack+48,16,8);B*p=file+PG;p[0]=0xe8;wr(p+1,(W)(target-PG-5),4);p[5]=0x89;p[6]=0xc7;p[7]=0xb8;wr(p+8,60,4);p[12]=0x0f;p[13]=0x05;p[14]=0x0f;p[15]=0x0b;}
