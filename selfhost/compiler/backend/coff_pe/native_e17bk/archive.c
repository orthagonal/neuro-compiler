/* Regular GNU/SysV ar and COFF archive member extraction on device. Explicit
 * member selection; no host archive parsing, no thin archive access. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
static int match(const B*a,I n,const B*b,I m){if(n!=m)return 0;for(I j=0;j<n;j++)if(a[j]!=b[j])return 0;return 1;}
static I decimal(const B*p,I n){I v=0;int digits=0,tail=0;for(I j=0;j<n;j++){int c=p[j];if(c==' '){if(digits)tail=1;continue;}if(c<'0'||c>'9'||tail||v>100000000)return -1;digits=1;v=v*10+c-'0';}return digits?v:-1;}
void ncc_bk_archive_find(I N,I CAP,I en,const B*archive,const B*entry,I*offset,I*count,B*valid,U*status){if(lane_id())return;*offset=0;*count=0;*valid=0;*status=0x20000000u;if(N<8||!match(archive,8,(const B*)"!<arch>\n",8)||en<1||en>255)return;I strings=-1,sl=0,found=0,start=0,size=0;
 /* Pass 1 finds the long-name table, regardless of position. */
 for(I p=8;p<N;){if(N-p<60||archive[p+58]!='`'||archive[p+59]!='\n')return;I z=decimal(archive+p+48,10),d=p+60;if(z<0||z>N-d||z+(z&1)>N-d)return;if(archive[p]=='/'&&archive[p+1]=='/'&&archive[p+2]==' '){if(strings>=0)return;strings=d;sl=z;}p=d+z+(z&1);}
 for(I p=8;p<N;){const B*h=archive+p;I z=decimal(h+48,10),d=p+60;const B*name=h;I n=16;while(n&&h[n-1]==' ')n--;if(n&&h[0]=='/'){
 if(n==1||(n==2&&h[1]=='/')||(n==7&&match(h,n,(const B*)"/SYM64/",7)))goto next;I v=decimal(h+1,n-1);if(v<0||strings<0||v>=sl)return;name=archive+strings+v;n=0;while(v+n<sl&&name[n]&&name[n]!='\n')n++;if(v+n>=sl)return;if(n&&name[n-1]=='/')n--;
 }else if(n>3&&h[0]=='#'&&h[1]=='1'&&h[2]=='/'){I v=decimal(h+3,n-3);if(v<1||v>z)return;name=archive+d;n=v;while(n&&!name[n-1])n--;d+=v;z-=v;}
 else if(n&&h[n-1]=='/')n--;
 if(match(name,n,entry,en)){if(++found!=1||z<1||z>CAP)return;start=d;size=z;}
 next:p+=60+decimal(h+48,10)+(decimal(h+48,10)&1);}
 if(found==1){*offset=start;*count=size;*valid=1;*status=0;}}
void ncc_bk_archive_copy(I CAP,const B*archive,const I*offset,const I*count,const U*status,B*out){I j=lane_id();if(j<CAP)out[j]=(!*status&&j<*count)?archive[*offset+j]:0;}
