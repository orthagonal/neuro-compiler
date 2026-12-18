/* Bounded device preprocessing port of ptx6/source_cpp.py.
 * Header bundles use device-side conditional inclusion and macro workspaces. */
#include "compiler/shared/device_abi/device.h"
#include "expand.h"
typedef unsigned char B;
#define BAD 0x10000000u
#define BAD_NORMALIZE 0x20000000u
#define BAD_EXPAND 0x40000000u
#define BAD_INCLUDE 0x80000000u
#define ROW 8
#define DEPTH 32
static void bad_code(U*s,U code){ncc_ptx_atomic_or_u32(s,code);}
static void bad(U*s){bad_code(s,BAD);}
static int alpha(int c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
static int digit(int c){return c>='0'&&c<='9';}
static int idchar(int c){return alpha(c)||digit(c);}
static int ws(int c){return c==' '||c=='\t'||c=='\r'||c=='\v'||c=='\f';}
static I skip(const B*s,I a,I e){while(a<e&&ws(s[a]))a++;return a;}
static I ident(const B*s,I a,I e){if(a>=e||!alpha(s[a]))return a;I p=a+1;while(p<e&&idchar(s[p]))p++;return p;}
static int same(const B*s,I a,I n,I b,I m){if(n!=m)return 0;for(I k=0;k<n;k++)if(s[a+k]!=s[b+k])return 0;return 1;}
static int word(const B*s,I a,I n,const char*p){I i=0;while(p[i]){if(i>=n||s[a+i]!=(B)p[i])return 0;i++;}return i==n;}
static int splice(const B*s,I i,I n){return i>=0&&i<n&&s[i]=='\\'&&i+1<n&&(s[i+1]=='\n'||(s[i+1]=='\r'&&i+2<n&&s[i+2]=='\n'));}
void ncc_bi_clear(I cap,B*out,U*status,I*length){I j=lane_id();if(!j){*status=0;*length=-1;}if(j<cap)out[j]=0;}
void ncc_bi_marks(I N,const B*s,I*keep,U*status){I j=lane_id();if(j>=N)return;int c=s[j];if(!c||c>=128)bad(status);if(c=='?'&&j+2<N&&s[j+1]=='?'){int v=s[j+2];if(v=='='||v=='/'||v=='\''||v=='('||v==')'||v=='!'||v=='<'||v=='>'||v=='-')bad(status);}keep[j]=!(splice(s,j,N)||splice(s,j-1,N)||(j>=2&&s[j]=='\n'&&s[j-1]=='\r'&&splice(s,j-2,N)));}
void ncc_bi_splice(I N,const B*s,const I*keep,const I*prefix,B*out,I*length){I j=lane_id();if(!j)*length=prefix[N];if(j<N&&keep[j])out[prefix[j]]=s[j];}
static int line_start(const B*s,I j,I n){return j<n&&(!j||s[j-1]=='\n');}
/* MSVC-compatible headers commonly spell a prototype as
 * `typedef_return (name)(args)` or put the same direct declarator behind a
 * storage/API macro.  The native parser's grammar accepts the equivalent
 * unparenthesized direct declarator.  Normalize only declaration-looking
 * lines, and only the `(identifier) (` shape; casts and function-pointer
 * declarators do not match this pattern. */
static int declaration_line(const B*s,I a,I e){
 I p=skip(s,a,e),q=ident(s,p,e);if(q==p)return 0;
 return word(s,p,q-p,"typedef")||word(s,p,q-p,"extern")||word(s,p,q-p,"static")||
        word(s,p,q-p,"const")||word(s,p,q-p,"volatile")||word(s,p,q-p,"struct")||
        word(s,p,q-p,"union")||word(s,p,q-p,"enum")||word(s,p,q-p,"LUA_API")||
        word(s,p,q-p,"LUA_CORE")||word(s,p,q-p,"LUAI_FUNC")||word(s,p,q-p,"LUAI_DATA")||
        word(s,p,q-p,"_CRTIMP")||word(s,p,q-p,"__declspec");
}
static void normalize_direct_declarators(I N,B*out){
 I line=0;int decl=0;
 for(I p=0;p<N;p++){
  if(p==line){I e=line;while(e<N&&out[e]!='\n')e++;decl=declaration_line(out,line,e);line=e+1;}
  if(!decl||out[p]!='(')continue;
  I prev=p;while(prev>0&&ws(out[prev-1]))prev--;if(!prev||(!idchar(out[prev-1])&&out[prev-1]!='*'))continue;
  I q=skip(out,p+1,N),r=ident(out,q,N),u=skip(out,r,N);
  if(r==q||u>=N||out[u]!=')')continue;
  I v=skip(out,u+1,N);if(v>=N||out[v]!='(')continue;
  out[p]=' ';out[u]=' ';
 }
}
/* Ordered lexical state is required across block comments and literals. */
static void normalize(I N,const B*s,I n,B*out,U*status){if(*status)return;for(I i=n;i<N;i++)out[i]=0;I p=0;while(p<n){int c=s[p];if(c=='"'||c=='\''){int closed=0;out[p++]=(B)c;while(p<n){int x=s[p];out[p++]=(B)x;if(x=='\n')break;if(x==c){closed=1;break;}if(x=='\\'&&p<n){out[p]=s[p];p++;}}if(!closed){bad(status);return;}}
 else if(c=='/'&&p+1<n&&s[p+1]=='/'){while(p<n&&s[p]!='\n')out[p++]=' ';}
 else if(c=='/'&&p+1<n&&s[p+1]=='*'){out[p++]=' ';out[p++]=' ';int closed=0;while(p<n){if(p+1<n&&s[p]=='*'&&s[p+1]=='/'){out[p++]=' ';out[p++]=' ';closed=1;break;}out[p]=s[p]=='\n'?'\n':' ';p++;}if(!closed){bad_code(status,BAD|BAD_NORMALIZE);return;}}
 else{out[p]=s[p];p++;}}if(!*status)normalize_direct_declarators(n,out);}
void ncc_bi_normalize(I N,const B*s,const I*length,B*out,U*status){if(!lane_id())normalize(N,s,*length,out,status);}
/* kind: 0 not line start, 1 ordinary, 2 define,3 undef,4 ifdef,5 ifndef,
 * 6 if,7 elif,8 else,9 endif,10 unsupported,12 pragma,13 line. */
static void directive(const B*s,I j,I n,I*r){for(int k=0;k<ROW;k++)r[k]=0;if(!line_start(s,j,n))return;I e=j;while(e<n&&s[e]!='\n')e++;I p=skip(s,j,e);r[0]=1;r[1]=j;r[2]=e;if(p>=e||s[p]!='#')return;p=skip(s,p+1,e);I q=ident(s,p,e),z=q-p;r[0]=word(s,p,z,"define")?2:word(s,p,z,"undef")?3:word(s,p,z,"ifdef")?4:word(s,p,z,"ifndef")?5:word(s,p,z,"if")?6:word(s,p,z,"elif")?7:word(s,p,z,"else")?8:word(s,p,z,"endif")?9:word(s,p,z,"include")?11:word(s,p,z,"pragma")?12:word(s,p,z,"line")?13:10;
 p=skip(s,q,e);r[5]=p;r[6]=e;if(r[0]>=2&&r[0]<=5){q=ident(s,p,e);if(q==p){r[0]=10;return;}r[3]=p;r[4]=q-p;if(r[0]==2){r[5]=q;}else if(skip(s,q,e)!=e)r[0]=10;}else if((r[0]==8||r[0]==9)&&p!=e)r[0]=10;}
void ncc_bi_directives(I N,const B*s,const I*length,I*rows,const U*status){I j=lane_id();if(j>=N)return;I*r=rows+j*ROW;if(*status){for(int k=0;k<ROW;k++)r[k]=0;return;}directive(s,j,*length,r);}
static I lookup(const B*s,const I*rows,I before,I pos,I len){for(I j=before;j>0;){j--;const I*r=rows+j*ROW;if(r[7]&&(r[0]==2||r[0]==3)&&same(s,pos,len,r[3],r[4]))return r[0]==2?j:-2;}return -1;}
static int builtin(const B*s,I p,I n,int win){if(word(s,p,n,"__SIZEOF_LONG__"))return win?4:8;if(!win&&word(s,p,n,"__linux__"))return 1;if(win&&(word(s,p,n,"_WIN32")||word(s,p,n,"_WIN64")))return 1;return -1;}
static int defined(const B*s,const I*rows,I j,I p,I n,int win){I q=lookup(s,rows,j,p,n);return q>=0||(q==-1&&builtin(s,p,n,win)>=0);}
#include "expand_impl.h"
#include "include_impl.h"
void ncc_bi_pack(I N,I CAP,const I*counts,const I*prefix,const B*lines,B*out,U*status){I j=lane_id();if(j>=N||*status)return;if(prefix[N]>CAP){if(!j)bad(status);return;}for(I k=0;k<counts[j];k++)out[prefix[j]+k]=lines[j*CAP+k];}
void ncc_bi_finish(I N,const I*prefix,const U*status,I*length){if(!lane_id())*length=*status?-1:prefix[N];}

/* Final output rejection is independent of downstream frontend validity. */
void ncc_bi_gate(const U*pre,U*status,I*count,B*valid){if(!lane_id()&&*pre){*status|=*pre;*count=0;*valid=0;}}

/* Large macro-free translation units: preserve phases 2/3, reject rather than
 * miscompile anything requiring macro expansion. No N*CAP line workspace. */
void ncc_cb_plain_validate(I N,I CAP,int win,const B*s,const I*ns,U*status){
 I j=lane_id();if(ncc_ptx_atomic_or_u32(status,0))return;I n=*ns;if(n<0||n>N||n>CAP){if(!j)bad(status);return;}if(j>=n)return;
 if(line_start(s,j,n)){I p=skip(s,j,n);if(p<n&&s[p]=='#')bad(status);}
 if(alpha(s[j])&&(!j||!idchar(s[j-1]))){I q=ident(s,j,n);if(builtin(s,j,q-j,win)>=0)bad(status);}
}
void ncc_cb_plain_copy(I CAP,const B*s,const I*ns,const U*status,B*out,I*length){I j=lane_id();I n=*status?-1:*ns;if(!j)*length=n;if(j<CAP)out[j]=j<n?s[j]:0;}
