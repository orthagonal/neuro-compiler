/* The native C17 lexer semantics, parallelized over candidate byte starts.
 * Jump-table ranking selects the unique greedy path from byte zero. Invalid
 * candidates inside comments/literals are ignored, exactly as in ncc_lex.
 * Source bytes and the frozen lexical vocabulary are device inputs. */
#include "legacy/e17_history/native_e2/device.h"
static int ncc_dev_e3_digit(int c){return c>='0'&&c<='9';}
static int ncc_dev_e3_alpha(int c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
static int ncc_dev_e3_hex(int c){return ncc_dev_e3_digit(c)||(c>='a'&&c<='f')||(c>='A'&&c<='F');}
static int ncc_dev_e3_space(int c){return c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\v'||c=='\f';}
static int ncc_dev_e3_u(int c){return c=='u'||c=='U';}
static int ncc_dev_e3_l(int c){return c=='l'||c=='L';}
static int ncc_dev_e3_intsuffix(const unsigned char*s,I i,I n){int u=0;if(i<n&&ncc_dev_e3_u(s[i])){i++;u=1;}if(i<n&&ncc_dev_e3_l(s[i])){int c=s[i++];if(i<n&&s[i]==c)i++;}if(!u&&i<n&&ncc_dev_e3_u(s[i]))i++;return i==n;}
static int ncc_dev_e3_integer(const unsigned char*s,I n){I i=0;if(!ncc_dev_e3_digit(s[0]))return 0;if(n>1&&s[0]=='0'&&(s[1]=='x'||s[1]=='X')){i=2;while(i<n&&ncc_dev_e3_hex(s[i]))i++;if(i==2)return 0;}else if(s[0]=='0'){i=1;while(i<n&&s[i]>='0'&&s[i]<='7')i++;}else while(i<n&&ncc_dev_e3_digit(s[i]))i++;return ncc_dev_e3_intsuffix(s,i,n);}
static int ncc_dev_e3_floating(const unsigned char*s,I n){I i=0,nd=0;int dot=0,ex=0,h=n>1&&s[0]=='0'&&(s[1]=='x'||s[1]=='X');if(h)i=2;while(i<n&&(h?ncc_dev_e3_hex(s[i]):ncc_dev_e3_digit(s[i]))){i++;nd++;}if(i<n&&s[i]=='.'){i++;dot=1;while(i<n&&(h?ncc_dev_e3_hex(s[i]):ncc_dev_e3_digit(s[i]))){i++;nd++;}}if(!nd)return 0;if(i<n&&(h?(s[i]=='p'||s[i]=='P'):(s[i]=='e'||s[i]=='E'))){i++;ex=1;if(i<n&&(s[i]=='+'||s[i]=='-'))i++;I a=i;while(i<n&&ncc_dev_e3_digit(s[i]))i++;if(i==a)return 0;}if(h?!ex:(!dot&&!ex))return 0;if(i<n&&(s[i]=='f'||s[i]=='F'||ncc_dev_e3_l(s[i])))i++;return i==n;}
static int ncc_dev_e3_imag(int c){return c=='i'||c=='I'||c=='j'||c=='J';}
static int ncc_dev_e3_fsuf(int c){return c=='f'||c=='F'||ncc_dev_e3_l(c);}
/* Flat vocabulary rows [length,id,lex,19 ASCII bytes]. Immutable constants
 * derived from lex_tables.h; never source-dependent host preparation. */
static int ncc_dev_e3_match(const unsigned char*s,I n,const I*row){I m=row[0];if(m>n)return 0;for(I k=0;k<m;k++)if(s[k]!=row[k+3])return 0;return 1;}
void ncc_e2_lex_candidates(I N,I K,I P,const I*length,const unsigned char*source,const I*table,I*jump,I*depth,I*rows,I*flag,U*bad){I b=batch_id(),a=lane_id(),S=N+1;if(a>=S)return;I n=length[b];I pos=b*S+a;I*r=rows+pos*4;flag[pos]=0;r[0]=a;r[1]=a;r[2]=-1;r[3]=-1;jump[pos]=a;depth[pos]=0;if(n<0||n>N){if(!a)ncc_ptx_atomic_or_u32(bad+b,1u);return;}if(a>=n)return;const unsigned char*s=source+b*N;int c=s[a];if(!c||c>=128||(c=='\\'&&a+1<n&&(s[a+1]=='\n'||s[a+1]=='\r')))ncc_ptx_atomic_or_u32(bad+b,2u);if(c=='?'&&a+2<n&&s[a+1]=='?'){int v=s[a+2];if(v=='='||v=='/'||v=='\''||v=='('||v==')'||v=='!'||v=='<'||v=='>'||v=='-')ncc_ptx_atomic_or_u32(bad+b,2u);}
 I i=a,q=a,id=-1,lx=-1,t=1;
 if(ncc_dev_e3_space(c)){i=a+1;t=0;}
 else if(a+1<n&&c=='/'&&s[a+1]=='/'){i=a+2;while(i<n&&s[i]!='\n')i++;t=0;}
 else if(a+1<n&&c=='/'&&s[a+1]=='*'){i=a+2;while(i+1<n&&!(s[i]=='*'&&s[i+1]=='/'))i++;if(i+1>=n){i=n;t=-1;}else{i+=2;t=0;}}
 else{
 if(a+2<n&&c=='u'&&s[a+1]=='8'&&s[a+2]=='"')q=a+2;else if(a+1<n&&(c=='u'||c=='U'||c=='L')&&(s[a+1]=='"'||s[a+1]=='\''))q=a+1;
 if(s[q]=='"'||s[q]=='\''){int z=s[q];i=q+1;while(i<n&&s[i]!=z){if(s[i]=='\n'){t=-1;break;}if(s[i]=='\\')i+=2;else i++;}if(i>=n||t<0){i=imin(n,i+1);t=-1;}else{i++;id=z=='"'?72:69;lx=z=='"'?519:514;}}
 else if(ncc_dev_e3_digit(c)||(c=='.'&&a+1<n&&ncc_dev_e3_digit(s[a+1]))){i=a+1;while(i<n){int v=s[i],p=s[i-1];if(ncc_dev_e3_alpha(v)||ncc_dev_e3_digit(v)||v=='.'||((v=='+'||v=='-')&&(p=='e'||p=='E'||p=='p'||p=='P')))i++;else break;}I m=i-a;if(ncc_dev_e3_integer(s+a,m)){id=2;lx=518;}else if(ncc_dev_e3_floating(s+a,m)){id=70;lx=515;}else{id=71;if(ncc_dev_e3_imag(s[i-1])||(m>1&&ncc_dev_e3_fsuf(s[i-1])&&ncc_dev_e3_imag(s[i-2])))lx=517;}}
 else if(ncc_dev_e3_alpha(c)){i=a+1;while(i<n&&(ncc_dev_e3_alpha(s[i])||ncc_dev_e3_digit(s[i])))i++;id=1;lx=516;for(I j=0;j<K;j++){const I*e=table+j*22;if(e[0]==i-a&&ncc_dev_e3_match(s+a,i-a,e)){id=e[1];lx=e[2];break;}}}
 else{for(I j=0;j<P;j++){const I*e=table+(K+j)*22;if(ncc_dev_e3_match(s+a,n-a,e)){i=a+e[0];id=e[1];lx=e[2];break;}}if(id<0){i=a+1;t=-1;}}
 }
 if(i<=a||i>n){i=a+1;t=-1;}r[1]=i;r[2]=id;r[3]=lx;flag[pos]=t;jump[pos]=i;depth[pos]=1;
}
/* Store all binary-lift levels. Each batch owns an independent graph. */
void ncc_e2_lex_jump(I N,I H,I level,I*table,const I*old,I*next){I b=batch_id(),i=lane_id(),S=N+1;if(i>=S)return;I base=b*H*S;I j=table[base+level*S+i];table[base+(level+1)*S+i]=table[base+level*S+j];next[b*S+i]=old[b*S+i]+old[b*S+j];}
void ncc_e2_lex_first(I N,I H,const I*length,const I*table,const I*depth,const I*flag,I*keep,I*errors){I b=batch_id(),i=lane_id(),S=N+1;if(i>=S)return;I base=b*S;keep[base+i]=0;errors[base+i]=S;if(i>=length[b]||length[b]>N||length[b]<0)return;I diff=depth[base]-depth[base+i];if(diff<0)return;I j=0;for(I k=0;k<H;k++)if((diff>>k)&1)j=table[(b*H+k)*S+j];if(j!=i)return;if(flag[base+i]<0)errors[base+i]=i;if(flag[base+i]>0)keep[base+i]=1;}
void ncc_e2_lex_pack(I N,I T,const I*scan,const I*keep,const I*rows,I*out){I b=batch_id(),i=lane_id(),S=N+1;if(i>=S)return;I q=scan[b*(S+1)+i];if(keep[b*S+i]&&q<T)for(int k=0;k<4;k++)out[(b*T+q)*4+k]=rows[(b*S+i)*4+k];}
void ncc_e2_lex_result(I B,I N,I T,const I*scan,const I*errors,const U*bad,I*result){I b=lane_id(),S=N+1;if(b>=B)return;I k=scan[b*(S+1)+S],e=errors[b*S];I status=k;if(e<S){I prior=scan[b*(S+1)+e];status=prior>T?-4:-3;}else if(k>T)status=-4;if(bad[b]&2u)status=-2;if(bad[b]&1u)status=-1;result[b]=status;}
/* Initial jump destinations are laid out as [B,S], then copied to level 0. */
void ncc_e2_lex_base(I N,I H,const I*jump,I*table){I b=batch_id(),i=lane_id(),S=N+1;if(i<S)table[b*H*S+i]=jump[b*S+i];}
