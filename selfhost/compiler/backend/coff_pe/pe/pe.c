/* Device-resident fixed-base PE linker for the exact four-section COFF
 * ABI emitted by native_e17ax. Layout, symbol resolution, relocation math,
 * pdata ordering and PE header fields follow native_e17ba/linker/standalone/
 * pe_link.c. Bounded ordinary objects only, no imports, archives or COMDAT.
 * Every launch is ordered on one stream. No host logical data inspection. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;typedef unsigned long long W;
#define BAD 0x40000000u
#define BASE 0x140000000ull
static const B names[32]={'.','t','e','x','t',0,0,0,'.','d','a','t','a',0,0,0,'.','x','d','a','t','a',0,0,'.','p','d','a','t','a',0,0};
static const U flags[4]={0x60000020u,0xc0000040u,0x40000040u,0x40000040u};
static W rd(const B*p,int n){W v=0;for(int i=0;i<n;i++)v|=(W)p[i]<<(8*i);return v;}
static void wr(B*p,W v,int n){for(int i=0;i<n;i++)p[i]=(B)(v>>(8*i));}
static I align(I x,I a){return (x+a-1)&~(a-1);}
static int span(I x,I n,I cap){return x>=0&&n>=0&&x<=cap&&n<=cap-x;}
static void bad(U*status){ncc_ptx_atomic_or_u32(status,BAD);}
static int group(I sec){return sec==1?0:sec==2?1:sec==3?3:sec==4?2:-1;}
/* obj[4]: size,symptr,count,string-size. sec[6]: raw,size,rel,nrel,align,offset. group[5]: size,rva,raw,raw-size,index. */
void ncc_bg_init(I CAP,I*count,B*valid,U*status,B*file,U*claims){I j=lane_id();if(!j){*count=0;*valid=0;*status=0;}if(j<CAP){file[j]=0;claims[j]=0;}}
void ncc_bg_parse(I Bn,I C,I S,I R,const B*input,const I*count,const U*ist,const B*iv,I*obj,I*sec,U*status){I b=lane_id();if(b>=Bn)return;I*o=obj+b*4;for(int i=0;i<4;i++)o[i]=0;for(int i=0;i<24;i++)sec[b*24+i]=0;
 I n=count[b];const B*p=input+b*C;if(ist[b]||!iv[b]||n<184||n>C||rd(p,2)!=0x8664||rd(p+2,2)!=4||rd(p+16,2)||rd(p+18,2)){bad(status);return;}
 I sp=rd(p+8,4),ns=rd(p+12,4);if(sp<180||ns<3||ns>S||!span(sp,18*ns+4,n)){bad(status);return;}I st=sp+18*ns,sl=rd(p+st,4);if(sl<4||!span(st,sl,n)){bad(status);return;}
 for(int k=0;k<4;k++){I g=group(k+1);const B*q=p+20+40*k;for(int t=0;t<8;t++)if(q[t]!=names[g*8+t]){bad(status);return;}I z=rd(q+16,4),raw=rd(q+20,4),rel=rd(q+24,4),nr=rd(q+32,2),ch=rd(q+36,4),ac=(ch>>20)&15;
  if(ac>13||nr>R||(ch&0x1001000)||!span(raw,z,sp)||!span(rel,10*nr,sp)||(z&&raw<180)||(nr&&rel<180)||(g==2&&nr)||(g==3&&(z%12||nr!=z/4))){bad(status);return;}
  I*s=sec+(b*4+g)*6;s[0]=raw;s[1]=z;s[2]=rel;s[3]=nr;s[4]=ac?1LL<<(ac-1):1;}
 o[0]=n;o[1]=sp;o[2]=ns;o[3]=sl;
}
/* All object headers have been validated before reading any names. */
static const B*sym(const B*input,I C,const I*obj,I b,I j){return input+b*C+obj[b*4+1]+18*j;}
static int name(const B*p,const I*o,const B*y,const B**s,I*len){if(rd(y,4)){*s=y;*len=0;while(*len<8&&y[*len])(*len)++;return *len>0;}I off=rd(y+4,4),n=o[3];if(off<4||off>=n)return 0;*s=p+o[1]+o[2]*18+off;*len=0;while(off+*len<n&&(*s)[*len])(*len)++;return *len>0&&off+*len<n;}
static int eq(const B*a,I n,const B*b,I m){if(n!=m)return 0;for(I i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
void ncc_bg_symbols(I Bn,I C,I S,const B*input,const I*obj,const I*sec,U*status){I b=batch_id(),j=lane_id();if(*status||j>=obj[b*4+2])return;const B*p=input+b*C,*y=sym(input,C,obj,b,j),*n;I len,si=rd(y+12,2),cl=y[16],v=rd(y+8,4),g=group(si);
 if(y[17]||(cl!=2&&cl!=3)||!name(p,obj+b*4,y,&n,&len)||(si==0?(cl!=2||v!=0):(g<0||v>sec[(b*4+g)*6+1]))){bad(status);return;}
 if(cl!=2||si==0)return;
 for(I u=0;u<=b;u++){I lim=u==b?j:obj[u*4+2];for(I k=0;k<lim;k++){const B*t=sym(input,C,obj,u,k),*other;I m;if(t[16]==2&&rd(t+12,2)>0&&name(input+u*C,obj+u*4,t,&other,&m)&&eq(n,len,other,m)){bad(status);return;}}}
}
/* Four independent section-group lanes. Within each group, order is exactly
 * the original default NeuroLinker order: input unit then section. */
void ncc_bg_groups(I Bn,I*sec,I*groups,const U*status){I g=lane_id();if(g>=4)return;I*dst=groups+g*5;for(int k=0;k<5;k++)dst[k]=0;if(*status)return;I p=0;for(I b=0;b<Bn;b++){I*s=sec+(b*4+g)*6;if(!s[1])continue;p=align(p,s[4]);s[5]=p;p+=s[1];}dst[0]=p;}
void ncc_bg_layout(I CAP,I*groups,I*layout,U*status){if(lane_id())return;for(int i=0;i<4;i++)layout[i]=0;if(*status)return;I n=0;for(int g=0;g<4;g++)n+=groups[g*5]>0;I hs=align(0x80+24+240+40*n,512),raw=hs,p=4096,idx=0;for(int g=0;g<4;g++){I*d=groups+g*5;if(!d[0])continue;d[1]=p;d[2]=raw;d[3]=align(d[0],512);d[4]=++idx;raw+=d[3];p=align(p+d[0],4096);}if(!groups[0]||raw>CAP||p>0x10000000||(groups[15]&&(!groups[10]||groups[15]%12))){bad(status);return;}layout[0]=raw;layout[1]=p;layout[2]=hs;layout[3]=n;}
void ncc_bg_copy(I C,const B*input,const I*sec,const I*groups,const U*status,B*file){I b=batch_id(),j=lane_id();if(*status||j>=C)return;for(int g=0;g<4;g++){const I*s=sec+(b*4+g)*6;if(j<s[1])file[groups[g*5+2]+s[5]+j]=input[b*C+s[0]+j];}}
/* Resolve a local section symbol or a unique externally visible definition
 * by exact full spelling. Duplicate definitions have already rejected. */
static int resolve(I Bn,I C,const B*input,const I*obj,const I*sec,const I*groups,I b,I id,I*value,I*gout){const B*y=sym(input,C,obj,b,id);I si=rd(y+12,2);if(y[16]==2){const B*n;I len;if(!name(input+b*C,obj+b*4,y,&n,&len))return 0;I found=0;for(I u=0;u<Bn;u++)for(I k=0;k<obj[u*4+2];k++){const B*t=sym(input,C,obj,u,k),*other;I m;if(t[16]==2&&rd(t+12,2)>0&&name(input+u*C,obj+u*4,t,&other,&m)&&eq(n,len,other,m)){if(found)return 0;found=1;b=u;y=t;si=rd(y+12,2);}}if(!found)return 0;}
 I g=group(si),v=rd(y+8,4);if(g<0||g==3)return 0;const I*s=sec+(b*4+g)*6;if(!s[1]||v>s[1])return 0;*value=groups[g*5+1]+s[5]+v;*gout=g;return 1;}
void ncc_bg_reloc(I Bn,I C,I R,const B*input,const I*obj,const I*sec,const I*groups,U*status,U*claims,I*patch){I x=batch_id(),b=x/4,g=x%4,j=lane_id();if(j>=R)return;I*z=patch+(x*R+j)*3;z[0]=z[1]=z[2]=0;if(*status)return;const I*s=sec+x*6;if(j>=s[3])return;const B*p=input+b*C,*q=p+s[2]+10*j;I off=rd(q,4),id=rd(q+4,4),t=rd(q+8,2),w=t==1?8:t==10?2:4;
 if(!t)return;if(t>11||id>=obj[b*4+2]||!span(off,w,s[1])||(g==3&&t!=3)){bad(status);return;}I dst=groups[g*5+2]+s[5]+off,loc=groups[g*5+1]+s[5]+off,target=0,tg=-1;if(!resolve(Bn,C,input,obj,sec,groups,b,id,&target,&tg)){bad(status);return;}
 W add=rd(p+s[0]+off,w),v=0;if(t>=4&&t<=9){I ad=add>=0x80000000ull?(I)add-0x100000000ll:(I)add;I delta=target+ad-loc-t;if(delta< -2147483648LL||delta>2147483647LL){bad(status);return;}v=(W)delta;}
 else if(t==1)v=BASE+target+add;else if(t==2){v=BASE+target+add;if(v>0xffffffffull){bad(status);return;}}
 else{v=t==3?(W)target+add:t==10?(W)groups[tg*5+4]+add:(W)(target-groups[tg*5+1])+add;if(v>(w==2?65535ull:0xffffffffull)){bad(status);return;}}
 for(int k=0;k<w;k++)if(ncc_ptx_atomic_or_u32(claims+dst+k,1)){bad(status);return;}z[0]=dst;z[1]=w;z[2]=(I)v;
}
void ncc_bg_patch(I R,const I*patch,const U*status,B*file){I j=lane_id(),x=batch_id();if(*status||j>=R)return;const I*p=patch+(x*R+j)*3;if(p[1])wr(file+p[0],(W)p[2],(int)p[1]);}
/* Pdata records sorted by start RVA, matching the original qsort; overlap
 * and unwind-range checks are independent for each record. */
void ncc_bg_pdata(I P,const I*groups,const B*file,U*status,B*scratch){I j=lane_id();if(*status)return;I n=groups[15]/12;if(n>P){if(!j)bad(status);return;}if(j>=n)return;const B*base=file+groups[17],*p=base+12*j;I a=rd(p,4),e=rd(p+4,4),x=rd(p+8,4);if(a<groups[1]||e<=a||e>groups[1]+groups[0]||x<groups[11]||x>=groups[11]+groups[10]){bad(status);return;}I rank=0;for(I k=0;k<n;k++)if(k!=j){I u=rd(base+12*k,4),v=rd(base+12*k+4,4);if(u<e&&a<v){bad(status);return;}rank+=u<a;}for(int k=0;k<12;k++)scratch[rank*12+k]=p[k];}
void ncc_bg_pdata_copy(I P,const I*groups,const U*status,const B*scratch,B*file){I j=lane_id();if(!*status&&j<P*12&&j<groups[15])file[groups[17]+j]=scratch[j];}
void ncc_bg_header(I Bn,I C,I EN,const B*entry,const B*input,const I*obj,const I*sec,const I*g,const I*l,U*status,B*file){if(lane_id()||*status)return;I found=0,ent=0;for(I b=0;b<Bn;b++)for(I j=0;j<obj[b*4+2];j++){const B*y=sym(input,C,obj,b,j),*n;I len,v=rd(y+8,4);if(y[16]==2&&rd(y+12,2)==1&&name(input+b*C,obj+b*4,y,&n,&len)&&eq(n,len,entry,EN)){if(v>=sec[b*24+1]){bad(status);return;}ent=g[1]+sec[b*24+5]+v;found++;}}if(found!=1){bad(status);return;}
 file[0]='M';file[1]='Z';wr(file+0x3c,0x80,4);file[0x80]='P';file[0x81]='E';B*coff=file+0x84;wr(coff,0x8664,2);wr(coff+2,l[3],2);wr(coff+16,240,2);wr(coff+18,0x23,2);B*op=coff+20;wr(op,0x20b,2);wr(op+4,g[3],4);wr(op+8,g[8]+g[13]+g[18],4);wr(op+16,ent,4);wr(op+20,g[1],4);wr(op+24,BASE,8);wr(op+32,4096,4);wr(op+36,512,4);wr(op+40,6,2);wr(op+48,6,2);wr(op+56,l[1],4);wr(op+60,l[2],4);wr(op+68,3,2);wr(op+70,0x100,2);wr(op+72,1<<20,8);wr(op+80,4096,8);wr(op+88,1<<20,8);wr(op+96,4096,8);wr(op+108,16,4);if(g[15]){wr(op+136,g[16],4);wr(op+140,g[15],4);}B*sh=op+240;for(int k=0;k<4;k++){const I*r=g+5*k;if(!r[0])continue;for(int i=0;i<8;i++)sh[i]=names[k*8+i];wr(sh+8,r[0],4);wr(sh+12,r[1],4);wr(sh+16,r[3],4);wr(sh+20,r[2],4);wr(sh+36,flags[k],4);sh+=40;}}
void ncc_bg_finish(const U*status,const I*layout,I*count,B*valid){if(!lane_id()){*valid=*status==0;*count=*status?0:layout[0];}}

/* Resident port of the original standalone PE import_layout/import_write.
 * Explicit fixed-width catalog rows (DLL, function). Device discovers actual
 * unresolved relocation uses, then groups DLLs and builds ILT/IAT and thunks. */
#define ICW 128
#define IR 7
#define DR 5
static I ilen(const B*p){I n=0;while(n<ICW&&p[n])n++;return n;}
static int bare_name(const B**p,I*n){const B*q=*p;if(*n>6&&q[0]=='_'&&q[1]=='_'&&q[2]=='i'&&q[3]=='m'&&q[4]=='p'&&q[5]=='_'){*p+=6;*n-=6;return 0;}return 1;}
void ncc_bk_pe_import_use(I Bn,I C,I ni,const B*catalog,const B*in,const I*obj,const I*sec,I*imp,U*status){I i=lane_id();if(i>=ni)return;I*d=imp+i*IR;for(int k=0;k<IR;k++)d[k]=0;if(*status)return;const B*fn=catalog+(2*i+1)*ICW,*dll=fn-ICW;I len=ilen(fn),dn=ilen(dll);if(!len||len==ICW||!dn||dn==ICW){bad(status);return;}for(I k=0;k<i;k++)if(eq(fn,len,catalog+(2*k+1)*ICW,ilen(catalog+(2*k+1)*ICW))){bad(status);return;}
 for(I b=0;b<Bn;b++)for(int g=0;g<4;g++){const I*s=sec+(b*4+g)*6;for(I j=0;j<s[3];j++){const B*q=in+b*C+s[2]+j*10;I id=rd(q+4,4);if(!rd(q+8,2))continue;if(id>=obj[b*4+2]){bad(status);return;}const B*y=sym(in,C,obj,b,id),*nm;I n;if(y[16]!=2||rd(y+12,2)||!name(in+b*C,obj+b*4,y,&nm,&n))continue;const B*orig=nm;I on=n;int bare=bare_name(&nm,&n);if(!eq(fn,len,nm,n))continue;int defined=0;for(I u=0;u<Bn;u++)for(I k=0;k<obj[u*4+2];k++){const B*t=sym(in,C,obj,u,k),*other;I z;if(t[16]==2&&rd(t+12,2)>0&&name(in+u*C,obj+u*4,t,&other,&z)&&eq(orig,on,other,z))defined=1;}if(!defined){d[0]=1;d[1]|=bare;}}}}
void ncc_bk_pe_import_plan(I ni,const B*cat,I*imp,I*dll,I*imeta,I*g,U*status){if(lane_id())return;for(int k=0;k<5;k++)g[20+k]=0;for(int k=0;k<3;k++)imeta[k]=0;if(*status)return;I nd=0,p=g[0];for(I i=0;i<ni;i++){I*a=imp+i*IR;if(!a[0])continue;const B*n=cat+2*i*ICW;I len=ilen(n),k=0;while(k<nd){const B*q=cat+2*dll[k*DR]*ICW;if(eq(n,len,q,ilen(q)))break;k++;}if(k==nd){I*d=dll+nd++*DR;d[0]=i;d[1]=d[2]=d[3]=d[4]=0;}a[2]=k;dll[k*DR+1]++;if(a[1]){p=align(p,8);a[3]=p;p+=8;}}g[0]=p;if(!nd)return;p=align(20*(nd+1),8);for(I k=0;k<nd;k++){I*d=dll+k*DR;d[2]=p;p+=8*(d[1]+1);}imeta[1]=p;for(I k=0;k<nd;k++){I*d=dll+k*DR;d[3]=p;p+=8*(d[1]+1);}imeta[2]=p;
 for(I k=0;k<nd;k++){I*d=dll+k*DR,rank=0;for(I i=0;i<ni;i++){I*a=imp+i*IR;if(!a[0]||a[2]!=k)continue;a[4]=d[2]+8*rank;a[5]=d[3]+8*rank++;p=align(p,2);a[6]=p;p+=2+ilen(cat+(2*i+1)*ICW)+1;}d[4]=p;p+=ilen(cat+2*d[0]*ICW)+1;}g[20]=p;imeta[0]=nd;}
void ncc_bk_pe_layout(I CAP,I*g,I*l,U*status){if(lane_id())return;for(int i=0;i<4;i++)l[i]=0;if(*status)return;I n=0;for(int k=0;k<5;k++)n+=g[k*5]>0;I hs=align(0x80+24+240+40*n,512),raw=hs,p=4096,ix=0;for(int k=0;k<5;k++){I*d=g+k*5;if(!d[0])continue;d[1]=p;d[2]=raw;d[3]=align(d[0],512);d[4]=++ix;raw+=d[3];p=align(p+d[0],4096);}if(!g[0]||raw>CAP||p>0x10000000||(g[15]&&(!g[10]||g[15]%12))){bad(status);return;}l[0]=raw;l[1]=p;l[2]=hs;l[3]=n;}
static int resolve_import(I C,const B*in,const I*obj,const I*g,I b,I id,I ni,const B*cat,const I*imp,I*value,I*group_out){const B*y=sym(in,C,obj,b,id),*nm;I n;if(y[16]!=2||rd(y+12,2)||!name(in+b*C,obj+b*4,y,&nm,&n))return 0;int bare=bare_name(&nm,&n);for(I i=0;i<ni;i++){const I*a=imp+i*IR;const B*fn=cat+(2*i+1)*ICW;if(a[0]&&eq(nm,n,fn,ilen(fn))){if(bare&&!a[1])return 0;*group_out=bare?0:4;*value=bare?g[1]+a[3]:g[21]+a[5];return 1;}}return 0;}
void ncc_bk_pe_import_write(I ni,const B*cat,const I*imp,const I*dll,const I*imeta,const I*g,const U*status,B*out){I i=lane_id();if(*status||i>=ni)return;B*base=out+g[22];I rva=g[21];if(i<imeta[0]){const I*d=dll+i*DR;B*q=base+20*i;wr(q,rva+d[2],4);wr(q+12,rva+d[4],4);wr(q+16,rva+d[3],4);const B*n=cat+2*d[0]*ICW;for(I k=0;k<ilen(n);k++)base[d[4]+k]=n[k];}const I*a=imp+i*IR;if(!a[0])return;wr(base+a[4],rva+a[6],8);wr(base+a[5],rva+a[6],8);const B*n=cat+(2*i+1)*ICW;for(I k=0;k<ilen(n);k++)base[a[6]+2+k]=n[k];if(a[1]){B*q=out+g[2]+a[3];q[0]=0xff;q[1]=0x25;wr(q+2,(W)(rva+a[5]-g[1]-a[3]-6),4);q[6]=q[7]=0x90;}}
void ncc_bk_pe_reloc(I Bn,I C,I R,const B*input,const I*obj,const I*sec,const I*groups,I ni,const B*catalog,const I*imp,U*status,U*claims,I*patch){I x=batch_id(),b=x/4,g=x%4,j=lane_id();if(j>=R)return;I*z=patch+(x*R+j)*3;z[0]=z[1]=z[2]=0;if(*status)return;const I*s=sec+x*6;if(j>=s[3])return;const B*p=input+b*C,*q=p+s[2]+10*j;I off=rd(q,4),id=rd(q+4,4),t=rd(q+8,2),w=t==1?8:t==10?2:4;
 if(!t)return;if(t>11||id>=obj[b*4+2]||!span(off,w,s[1])||(g==3&&t!=3)){bad(status);return;}I dst=groups[g*5+2]+s[5]+off,loc=groups[g*5+1]+s[5]+off,target=0,tg=-1;if(!resolve(Bn,C,input,obj,sec,groups,b,id,&target,&tg)&&!resolve_import(C,input,obj,groups,b,id,ni,catalog,imp,&target,&tg)){bad(status);return;}
 W add=rd(p+s[0]+off,w),v=0;if(t>=4&&t<=9){I ad=add>=0x80000000ull?(I)add-0x100000000ll:(I)add;I delta=target+ad-loc-t;if(delta< -2147483648LL||delta>2147483647LL){bad(status);return;}v=(W)delta;}
 else if(t==1)v=BASE+target+add;else if(t==2){v=BASE+target+add;if(v>0xffffffffull){bad(status);return;}}
 else{v=t==3?(W)target+add:t==10?(W)groups[tg*5+4]+add:(W)(target-groups[tg*5+1])+add;if(v>(w==2?65535ull:0xffffffffull)){bad(status);return;}}
 for(int k=0;k<w;k++)if(ncc_ptx_atomic_or_u32(claims+dst+k,1)){bad(status);return;}z[0]=dst;z[1]=w;z[2]=(I)v;
}
void ncc_bk_pe_header(I Bn,I C,I EN,const B*entry,const B*input,const I*obj,const I*sec,const I*g,const I*l,const I*imeta,U*status,B*file){if(lane_id()||*status)return;I found=0,ent=0;for(I b=0;b<Bn;b++)for(I j=0;j<obj[b*4+2];j++){const B*y=sym(input,C,obj,b,j),*n;I len,v=rd(y+8,4);if(y[16]==2&&rd(y+12,2)==1&&name(input+b*C,obj+b*4,y,&n,&len)&&eq(n,len,entry,EN)){if(v>=sec[b*24+1]){bad(status);return;}ent=g[1]+sec[b*24+5]+v;found++;}}if(found!=1){bad(status);return;}
 file[0]='M';file[1]='Z';wr(file+0x3c,0x80,4);file[0x80]='P';file[0x81]='E';B*coff=file+0x84;wr(coff,0x8664,2);wr(coff+2,l[3],2);wr(coff+16,240,2);wr(coff+18,0x23,2);B*op=coff+20;wr(op,0x20b,2);wr(op+4,g[3],4);wr(op+8,g[8]+g[13]+g[18]+g[23],4);wr(op+16,ent,4);wr(op+20,g[1],4);wr(op+24,BASE,8);wr(op+32,4096,4);wr(op+36,512,4);wr(op+40,6,2);wr(op+48,6,2);wr(op+56,l[1],4);wr(op+60,l[2],4);wr(op+68,3,2);wr(op+70,0x100,2);wr(op+72,1<<20,8);wr(op+80,4096,8);wr(op+88,1<<20,8);wr(op+96,4096,8);wr(op+108,16,4);if(g[15]){wr(op+136,g[16],4);wr(op+140,g[15],4);}if(imeta[0]){wr(op+120,g[21],4);wr(op+124,20*(imeta[0]+1),4);wr(op+208,g[21]+imeta[1],4);wr(op+212,imeta[2]-imeta[1],4);}B*sh=op+240;for(int k=0;k<5;k++){const I*r=g+5*k;if(!r[0])continue;for(int i=0;i<8;i++)sh[i]=k==4?((const B*)".idata\0\0")[i]:names[k*8+i];wr(sh+8,r[0],4);wr(sh+12,r[1],4);wr(sh+16,r[3],4);wr(sh+20,r[2],4);wr(sh+36,k==4?0xc0000040u:flags[k],4);sh+=40;}}
