/* Original R11 generalize.shape + train.feature (ASCII normalized MIR subset).
 * No trained parameters or bank IDs changed. One independent window per lane
 * for shared first-occurrence IDs, then one token lane per hash/scatter. */
#include "legacy/e17_history/native_e2/device.h"
#include "aliases.h"
typedef unsigned char B;
static int digit(B c){return c>='0'&&c<='9';}
static int lower(B c){return c>='a'&&c<='z';}
static int word(B c){return digit(c)||lower(c)||(c>='A'&&c<='Z')||c=='_';}
static int space(B c){return c==32||(c>=9&&c<=13);}
static int append(B*d,I L,I*n,B c){if(*n>=L)return 0;d[(*n)++]=c;return 1;}
static int number(B*d,I L,I*n,I v){B x[24];int k=0;do{x[k++]=(B)('0'+v%10);v/=10;}while(v);while(k)if(!append(d,L,n,x[--k]))return 0;return 1;}
static I width(const B*s,I n){if(n<3||!((s[0]=='g'||s[0]=='v'||s[0]=='f')&&s[1]=='r'))return 0;I v=0,k=2;while(k<n&&digit(s[k])){if(v>512)return 0;v=10*v+s[k++]-'0';}if(k<n&&s[k]!='_')return 0;return v==8||v==16||v==32||v==64||v==80||v==128||v==256||v==512?v:0;}
void ncc_ay_shape_virtual(I N,I L,const I*count,const I*length,const B*raw,B*out,I*olen,U*bad){I b=batch_id();if(lane_id())return;bad[b]=0;I n=count[b],ids[256],ni=0;if(n<0||n>N){bad[b]=1;return;}for(I j=0;j<N;j++)olen[b*N+j]=0;
 for(I j=0;j<n;j++){I idx=b*N+j,len=length[idx],k=0,p=0;const B*s=raw+idx*L;B*d=out+idx*L;if(len<1||len>L)goto fail;
  while(k<len){if(s[k]>=128)goto fail;if(s[k]=='%'&&k+1<len&&digit(s[k+1])){I q=k+1,id=0;int ov=0;while(q<len&&digit(s[q])){if(id>900000000000000000LL)ov=1;else id=id*10+s[q]-'0';q++;}I tail=q;if(q<len&&s[q]=='.'&&q+1<len&&word(s[q+1])){q+=2;while(q<len&&word(s[q]))q++;}if(q<len&&s[q]==':'&&q+1<len&&word(s[q+1])){I c=q+1,end=c+1;while(end<len&&word(s[end]))end++;I w=width(s+c,end-c);if(!w||ov)goto fail;I x=0;while(x<ni&&ids[x]!=id)x++;if(x==ni){if(ni>=256)goto fail;ids[ni++]=id;}if(!append(d,L,&p,'%')||!number(d,L,&p,x))goto fail;for(I u=tail;u<q;u++)if(!append(d,L,&p,s[u]))goto fail;if(!append(d,L,&p,':')||!number(d,L,&p,w))goto fail;k=end;continue;}}
   if(!append(d,L,&p,s[k++]))goto fail;
  }olen[idx]=p;
 }return;fail:bad[b]=1;}
static int alias(const B*s,I n){for(int j=0;j<ALIASES;j++){I k=0;while(k<n&&k<12&&aliases[j].name[k]&&s[k]==(B)aliases[j].name[k])k++;if(k==n&&k<12&&!aliases[j].name[k])return aliases[j].base;}return -1;}
void ncc_ay_shape_physical(I N,I L,const I*count,const I*length,const B*raw,B*out,I*olen,U*bad){I b=batch_id();if(lane_id()||bad[b])return;I ids[ALIAS_BASES],ni=0;for(int i=0;i<ALIAS_BASES;i++)ids[i]=-1;I n=count[b];for(I j=0;j<N;j++)olen[b*N+j]=0;
 for(I j=0;j<n;j++){I idx=b*N+j,len=length[idx],k=0,p=0;const B*s=raw+idx*L;B*d=out+idx*L;if(len<1||len>L)goto fail;while(k<len){if(s[k]=='$'&&k+1<len&&lower(s[k+1])){I q=k+2;while(q<len&&(lower(s[q])||digit(s[q])||s[q]=='_'))q++;int a=alias(s+k+1,q-k-1);if(a>=0&&a!=RSP_BASE&&a!=RBP_BASE&&a!=FLAGS_BASE){if(ids[a]<0)ids[a]=ni++;if(!append(d,L,&p,'$')||!append(d,L,&p,'p')||!number(d,L,&p,ids[a]))goto fail;k=q;continue;}}
 if(!append(d,L,&p,s[k++]))goto fail;}olen[idx]=p;}return;fail:bad[b]=1;}
void ncc_ay_shape_numbers(I N,I L,const I*count,const I*length,const B*raw,B*out,I*olen,U*bad){I b=batch_id(),j=lane_id();if(j>=N)return;I idx=b*N+j;olen[idx]=0;if(bad[b]||j>=count[b])return;I len=length[idx],p=0,k=0;const B*s=raw+idx*L;B*d=out+idx*L;while(k<len){B c=s[k];if(!k||(!word(s[k-1])&&s[k-1]!='.'&&s[k-1]!='%'&&s[k-1]!='$')){I q=k;if(c=='-')q++;if(q<len&&digit(s[q])){while(q<len&&digit(s[q]))q++;if(q==len||!word(s[q])){d[p++]='#';k=q;continue;}}}d[p++]=s[k++];}olen[idx]=p;}
/* BLAKE2s with digest_size=4, exact standard IV and sigma schedule. */
static const U iv[8]={0x6A09E667u,0xBB67AE85u,0x3C6EF372u,0xA54FF53Au,0x510E527Fu,0x9B05688Cu,0x1F83D9ABu,0x5BE0CD19u};
static const B sigma[160]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,14,10,4,8,9,15,13,6,1,12,0,2,11,7,5,3,11,8,12,0,5,2,15,13,10,14,3,6,7,1,9,4,7,9,3,1,13,12,11,14,2,6,5,10,4,0,15,8,9,0,5,7,2,4,10,15,14,1,11,12,6,8,3,13,2,12,6,10,0,11,8,3,4,13,7,5,15,14,1,9,12,5,1,15,14,13,4,10,0,7,6,3,9,2,8,11,13,11,7,14,12,1,3,9,5,0,15,4,8,6,2,10,6,15,14,9,11,3,0,8,12,2,13,7,1,4,10,5,10,2,8,4,7,6,1,5,15,11,9,14,3,12,13,0};
static U rr(U x,int n){return (x>>n)|(x<<(32-n));}
static void mix(U*v,int a,int b,int c,int d,U x,U y){v[a]+=v[b]+x;v[d]=rr(v[d]^v[a],16);v[c]+=v[d];v[b]=rr(v[b]^v[c],12);v[a]+=v[b]+y;v[d]=rr(v[d]^v[a],8);v[c]+=v[d];v[b]=rr(v[b]^v[c],7);}
static U hash4(const B*s,I n,const B*pre,I pn){U h[8],v[16],m[16];for(int i=0;i<8;i++)h[i]=iv[i];h[0]^=0x01010004u;I total=n+pn,at=0;do{I take=imin(64,total-at);for(int i=0;i<16;i++){U z=0;for(int k=0;k<4;k++){I t=4*i+k;if(t<take){I x=at+t;B ch=x<pn?pre[x]:s[x-pn];z|=(U)ch<<(8*k);}}m[i]=z;}at+=take;for(int i=0;i<8;i++){v[i]=h[i];v[8+i]=iv[i];}v[12]^=(U)at;if(at==total)v[14]=~v[14];for(int r=0;r<10;r++){const B*q=sigma+r*16;mix(v,0,4,8,12,m[q[0]],m[q[1]]);mix(v,1,5,9,13,m[q[2]],m[q[3]]);mix(v,2,6,10,14,m[q[4]],m[q[5]]);mix(v,3,7,11,15,m[q[6]],m[q[7]]);mix(v,0,5,10,15,m[q[8]],m[q[9]]);mix(v,1,6,11,12,m[q[10]],m[q[11]]);mix(v,2,7,8,13,m[q[12]],m[q[13]]);mix(v,3,4,9,14,m[q[14]],m[q[15]]);}for(int i=0;i<8;i++)h[i]^=v[i]^v[8+i];}while(at<total);return h[0];}
void ncc_ay_feature_init(I N,const I*count,const U*prior,unsigned long long*bins,U*bad){I b=batch_id(),j=lane_id();if(j<184)bins[b*184+j]=0;if(!j)bad[b]=(prior?prior[b]:0)|(count[b]<0||count[b]>N);}
void ncc_ay_feature_hash(I N,I L,const I*count,const I*length,const B*raw,unsigned long long*bins,U*bad){I b=batch_id(),j=lane_id();if(j>=N||j>=count[b]||count[b]>N||count[b]<0)return;I idx=b*N+j,n=length[idx];if(n<1||n>L){ncc_ptx_atomic_or_u32(bad+b,1);return;}const B*s=raw+idx*L;I start=0;for(I k=0;k<n;k++){if(s[k]>=128){ncc_ptx_atomic_or_u32(bad+b,1);return;}if(k+2<n&&s[k]==' '&&s[k+1]=='='&&s[k+2]==' ')start=k+3;}while(start<n&&space(s[start]))start++;I end=start;while(end<n&&!space(s[end]))end++;if(start==end){ncc_ptx_atomic_or_u32(bad+b,1);return;}B prefix[24];I plen=0;number(prefix,24,&plen,j);append(prefix,24,&plen,':');U x=hash4(s,n,0,0)%184,y=hash4(s+start,end-start,0,0)%184,z=hash4(s,n,prefix,plen)%184;ncc_ptx_atomic_add_u64(bins+b*184+x,1);ncc_ptx_atomic_add_u64(bins+b*184+y,1);ncc_ptx_atomic_add_u64(bins+b*184+z,1);}
void ncc_ay_feature_finish(const unsigned long long*bins,const float*extra,const U*bad,float*out){I b=batch_id(),j=lane_id();if(j<192)out[b*192+j]=bad[b]?0.0f:j<184?(float)bins[b*184+j]:extra[b*8+j-184];}
/* Gate retrieval without applying edits: joint locator + compatible + certified.
 * Original raw and masked IDs are preserved in the caller's arrays. */
void ncc_ay_joint(I C,I K,const float*locator,const I*ids,const I*compat,const I*cert,const U*bad,I*out){I b=batch_id(),j=lane_id();if(j>=K)return;I id=ids[b*K+j];out[b*K+j]=(!bad[b]&&locator[b]>0&&id>=0&&id<C&&compat[b*C+id]&&cert&&cert[b*C+id])?id:-1;}
/* Match the ORIGINAL 17 generalized schedule keys, not new heuristics.
 * IDs are the original 1..17; 0 is the unused class. */
void ncc_ay_schedule_match(I N,I L,const I*count,const I*length,const B*norm,const U*bad,const I*bc,const I*bl,const B*bank,I*compat){I b=batch_id(),id=lane_id();if(id>=18)return;compat[b*18+id]=0;if(!id||bad[b]||count[b]!=bc[id]||bc[id]<1||bc[id]>4)return;for(I j=0;j<bc[id];j++){I n=length[b*N+j],x=id*4+j;if(n!=bl[x]||n<1||n>64||n>L)return;for(I k=0;k<n;k++)if(norm[(b*N+j)*L+k]!=bank[x*64+k])return;}compat[b*18+id]=1;}
