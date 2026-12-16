#include "core.h"
static uint64_t rd(const unsigned char *p,size_t n){uint64_t v=0;for(size_t j=0;j<n;j++)v|=(uint64_t)p[j]<<(8*j);return v;}
static int64_t bits(uint64_t x){return x<=INT64_MAX?(int64_t)x:-1-(int64_t)(UINT64_MAX-x);}
#define U(o,n) bits(rd(x+(o),(n)))
int nl_decode(uint32_t kind,const unsigned char *p,size_t len,int64_t *out,size_t cap){
    static const size_t strides[]={0,10,24,24,64,18},widths[]={0,3,3,6,10,6};
    if(kind<1||kind>5||len>PTRDIFF_MAX||cap>PTRDIFF_MAX/8)return -1;
    size_t stride=strides[kind],width=widths[kind];
    if(len%stride||len/stride>cap/width||(len&&(!p||!out)))return -1;
    for(size_t i=0;i<len/stride;i++){
        const unsigned char *x=p+i*stride;int64_t *y=out+i*width;
        switch(kind){
        case 1:y[0]=U(0,4);y[1]=U(4,4);y[2]=U(8,2);break;
        case 2:y[0]=U(0,8);y[1]=U(8,8);y[2]=U(16,8);break;
        case 3:y[0]=U(0,4);y[1]=x[4];y[2]=x[5];y[3]=U(6,2);y[4]=U(8,8);y[5]=U(16,8);break;
        case 4:y[0]=U(0,4);y[1]=U(4,4);y[2]=U(8,8);y[3]=U(16,8);y[4]=U(24,8);y[5]=U(32,8);y[6]=U(40,4);y[7]=U(44,4);y[8]=U(48,8);y[9]=U(56,8);break;
        case 5:y[0]=U(0,8);y[1]=U(8,4);y[2]=U(12,2);if(y[2]>=32768)y[2]-=65536;y[3]=U(14,2);y[4]=x[16];y[5]=x[17];break;
        }
    }
    return 0;
}
#undef U
int64_t nl_archive(const unsigned char *p,size_t len,int64_t *out,size_t cap){
    if(!p||len<8||len>PTRDIFF_MAX||cap>PTRDIFF_MAX/8)return -1;
    for(size_t i=0;i<8;i++)if(p[i]!=(unsigned char)"!<arch>\n"[i])return -1;
    size_t pos=8,n=0;
    while(pos<len){
        if(len-pos<60||p[pos+58]!='`'||p[pos+59]!='\n')return -1;
        size_t size=0;int digits=0,trailing=0;
        for(size_t j=48;j<58;j++){
            unsigned char c=p[pos+j];if(c==' '){if(digits)trailing=1;continue;}
            if(c<'0'||c>'9'||trailing||size>(SIZE_MAX-(c-'0'))/10)return -1;
            digits=1;size=size*10+(c-'0');
        }
        if(!digits||size>len-pos-60)return -1;
        size_t end=pos+60+size;if((size&1)>len-end)return -1;
        if(out){if(n>=cap/3)return -1;out[n*3]=(int64_t)pos;out[n*3+1]=(int64_t)(pos+60);out[n*3+2]=(int64_t)size;}
        n++;pos=end+(size&1);
    }return (int64_t)n;
}
int nl_score_validate(const int64_t *p,const int64_t *e,const int64_t *w,int64_t *out,int64_t b,int64_t n,int64_t k){
    if(b<0||n<1||k<0||!p||!out||(k&&(!e||!w))||n>PTRDIFF_MAX/8||b>PTRDIFF_MAX/8/n||k>PTRDIFF_MAX/16)return -1;
    for(int64_t j=0;j<k;j++)if(e[2*j]<0||e[2*j]>=n||e[2*j+1]<0||e[2*j+1]>=n||w[j]<0)return -1;
    for(int64_t j=0;j<b*n;j++)if(p[j]<0)return -1;
    return 0;
}
int nl_score_scalar(const int64_t *p,const int64_t *e,const int64_t *w,int64_t *out,int64_t b,int64_t n,int64_t k){
    if(nl_score_validate(p,e,w,out,b,n,k))return -1;
    for(int64_t i=0;i<b;i++){uint64_t sum=0;for(int64_t j=0;j<k;j++){uint64_t a=(uint64_t)p[i*n+e[2*j]],c=(uint64_t)p[i*n+e[2*j+1]];sum+=(a>=c?a-c:c-a)*(uint64_t)w[j];}out[i]=bits(sum);}return 0;
}

int nl_elf_reloc(const int64_t *s,const int64_t *a,const int64_t *p,const int64_t *t,int64_t *out,unsigned char *fit,size_t b,size_t k){
    if(k>PTRDIFF_MAX/8||(k&&b>PTRDIFF_MAX/8/k))return -1;
    if(!b||!k)return 0;
    if(!s||!a||!p||!t||!out||!fit)return -1;
    for(size_t i=0;i<b;i++)for(size_t j=0;j<k;j++){
        size_t q=i*k+j;int pc=t[j]==2||t[j]==4;uint64_t v=(uint64_t)s[q]+(uint64_t)a[j]-(pc?(uint64_t)p[q]:0);
        int64_t sv=bits(v);out[q]=sv;fit[q]=(unsigned char)(t[j]==1||(t[j]==10&&sv>=0&&v<=UINT32_MAX)||((pc||t[j]==11)&&sv>=INT32_MIN&&sv<=INT32_MAX));
    }
    return 0;
}
int nl_layout(const int64_t *sizes,const int64_t *aligns,const int64_t *orders,int64_t *out,unsigned char *seen,size_t b,size_t n,int64_t base){
    if(base<0||n>PTRDIFF_MAX/8||(n&&b>PTRDIFF_MAX/8/n))return -1;
    if(!b||!n)return 0;
    if(!sizes||!aligns||!orders||!out||!seen)return -1;
    for(size_t j=0;j<n;j++)if(sizes[j]<0||aligns[j]<=0||(aligns[j]&(aligns[j]-1)))return -1;
    for(size_t i=0;i<b;i++){
        for(size_t j=0;j<n;j++)seen[j]=0;
        uint64_t p=(uint64_t)base;
        for(size_t j=0;j<n;j++){
            int64_t k=orders[i*n+j];if(k<0||(uint64_t)k>=n||seen[k])return -1;seen[k]=1;
            uint64_t mask=(uint64_t)aligns[k]-1;p=(p+mask)&~mask;
            if(p>INT64_MAX||(uint64_t)sizes[k]>(uint64_t)INT64_MAX-p)return -1;
            out[i*n+k]=(int64_t)p;p+=(uint64_t)sizes[k];
        }
    }
    return 0;
}
