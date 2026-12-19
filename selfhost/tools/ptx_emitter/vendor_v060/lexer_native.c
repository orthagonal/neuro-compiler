#include <string.h>
#include "lexer_native.h"
#include "lex_tables.h"
static int digit(int c){return c>='0'&&c<='9';}
static int alpha(int c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
static int hex(int c){return digit(c)||(c>='a'&&c<='f')||(c>='A'&&c<='F');}
static int space(int c){return c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\v'||c=='\f';}
static int is_u(int c){return c=='u'||c=='U';}
static int is_l(int c){return c=='l'||c=='L';}
static int int_suffix(const char *s,int i,int n){
    int u=0;if(i<n&&is_u(s[i])){i++;u=1;}
    if(i<n&&is_l(s[i])){int c=s[i++];if(i<n&&s[i]==c)i++;}
    if(!u&&i<n&&is_u(s[i]))i++;
    return i==n;
}
static int integer(const char *s,int n){
    int i=0;if(!digit(s[0]))return 0;
    if(n>1&&s[0]=='0'&&(s[1]=='x'||s[1]=='X')){i=2;while(i<n&&hex(s[i]))i++;if(i==2)return 0;}
    else if(s[0]=='0'){i=1;while(i<n&&s[i]>='0'&&s[i]<='7')i++;}
    else {while(i<n&&digit(s[i]))i++;}
    return int_suffix(s,i,n);
}
static int floating(const char *s,int n){
    int i=0,nd=0,dot=0,ex=0,h=n>1&&s[0]=='0'&&(s[1]=='x'||s[1]=='X');if(h)i=2;
    while(i<n&&(h?hex(s[i]):digit(s[i]))){i++;nd++;}
    if(i<n&&s[i]=='.'){i++;dot=1;while(i<n&&(h?hex(s[i]):digit(s[i]))){i++;nd++;}}
    if(!nd)return 0;
    if(i<n&&(h?(s[i]=='p'||s[i]=='P'):(s[i]=='e'||s[i]=='E'))){i++;ex=1;if(i<n&&(s[i]=='+'||s[i]=='-'))i++;int start=i;while(i<n&&digit(s[i]))i++;if(i==start)return 0;}
    if(h?!ex:(!dot&&!ex))return 0;
    if(i<n&&(s[i]=='f'||s[i]=='F'||is_l(s[i])))i++;
    return i==n;
}
static int imag(int c){return c=='i'||c=='I'||c=='j'||c=='J';}
static int fsuf(int c){return c=='f'||c=='F'||is_l(c);}
int ncc_lex(const char *s,int n,int64_t *r,int cap){
    if(!s||!r||n<0||cap<0)return -1;
    for(int j=0;j<n;j++){unsigned char c=(unsigned char)s[j];if(!c||c>=128)return -2;if(c=='\\'&&j+1<n&&(s[j+1]=='\n'||s[j+1]=='\r'))return -2;if(c=='?'&&j+2<n&&s[j+1]=='?'&&strchr("=/'()!<>-",s[j+2]))return -2;}
    int i=0,k=0;
    while(i<n){
        if(space(s[i])){i++;continue;}
        if(i+1<n&&s[i]=='/'&&s[i+1]=='/'){i+=2;while(i<n&&s[i]!='\n')i++;continue;}
        if(i+1<n&&s[i]=='/'&&s[i+1]=='*'){i+=2;while(i+1<n&&!(s[i]=='*'&&s[i+1]=='/'))i++;if(i+1>=n)return -3;i+=2;continue;}
        int a=i,id=-1,lx=-1,q=i;
        if(i+2<n&&s[i]=='u'&&s[i+1]=='8'&&s[i+2]=='"')q=i+2;
        else if(i+1<n&&(s[i]=='u'||s[i]=='U'||s[i]=='L')&&(s[i+1]=='"'||s[i+1]=='\''))q=i+1;
        if(s[q]=='"'||s[q]=='\''){
            int c=s[q];i=q+1;while(i<n&&s[i]!=c){if(s[i]=='\n')return -3;if(s[i]=='\\')i+=2;else i++;}if(i>=n)return -3;i++;id=c=='"'?ID_STRING_LITERAL:ID_CHAR_LITERAL;lx=c=='"'?LX_STRING_LITERAL:LX_CHAR_LITERAL;
        }else if(digit(s[i])||(s[i]=='.'&&i+1<n&&digit(s[i+1]))){
            i++;while(i<n){int c=s[i],p=s[i-1];if(alpha(c)||digit(c)||c=='.'||((c=='+'||c=='-')&&(p=='e'||p=='E'||p=='p'||p=='P')))i++;else break;}
            int m=i-a;if(integer(s+a,m)){id=ID_NUM;lx=LX_NUM;}else if(floating(s+a,m)){id=ID_FLOAT_LITERAL;lx=LX_FLOAT_LITERAL;}else{id=ID_PP_NUMBER;if(imag(s[i-1])||(m>1&&fsuf(s[i-1])&&imag(s[i-2])))lx=LX_PP_NUMBER;}
        }else if(alpha(s[i])){
            i++;while(i<n&&(alpha(s[i])||digit(s[i])))i++;id=ID_ID;lx=LX_ID;
            for(unsigned j=0;j<sizeof(keywords)/sizeof(keywords[0]);j++){int m=(int)strlen(keywords[j].s);if(m==i-a&&!memcmp(s+a,keywords[j].s,(unsigned)m)){id=keywords[j].id;lx=keywords[j].lex;break;}}
        }else{
            for(unsigned j=0;j<sizeof(punct)/sizeof(punct[0]);j++){int m=(int)strlen(punct[j].s);if(m<=n-i&&!memcmp(s+i,punct[j].s,(unsigned)m)){i+=m;id=punct[j].id;lx=punct[j].lex;break;}}
            if(id<0)return -3;
        }
        if(k>=cap)return -4;
        r[k*4]=a;r[k*4+1]=i;r[k*4+2]=id;r[k*4+3]=lx;k++;
    }return k;
}
