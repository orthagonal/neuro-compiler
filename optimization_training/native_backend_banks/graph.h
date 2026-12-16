/* Exact bounded R13 phase-graph-v1 feature packing for expression crops.
 * No CPU graph inspection in CUDA builds. BLAKE2b personalization NCCgraph.
 */
#pragma once
#include <stdint.h>
#include <math.h>
#ifdef __CUDACC__
#define PG_FN static __device__
#define PG_DATA static __device__ const
#else
#define PG_FN static
#define PG_DATA static const
#endif
namespace pg {
using U=uint64_t; using I=long long;
PG_DATA U IV[8]={0x6a09e667f3bcc908ULL,0xbb67ae8584caa73bULL,0x3c6ef372fe94f82bULL,0xa54ff53a5f1d36f1ULL,0x510e527fade682d1ULL,0x9b05688c2b3e6c1fULL,0x1f83d9abfb41bd6bULL,0x5be0cd19137e2179ULL};
PG_DATA unsigned char S[10][16]={{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},{14,10,4,8,9,15,13,6,1,12,0,2,11,7,5,3},{11,8,12,0,5,2,15,13,10,14,3,6,7,1,9,4},{7,9,3,1,13,12,11,14,2,6,5,10,4,0,15,8},{9,0,5,7,2,4,10,15,14,1,11,12,6,8,3,13},{2,12,6,10,0,11,8,3,4,13,7,5,15,14,1,9},{12,5,1,15,14,13,4,10,0,7,6,3,9,2,8,11},{13,11,7,14,12,1,3,9,5,0,15,4,8,6,2,10},{6,15,14,9,11,3,0,8,12,2,13,7,1,4,10,5},{10,2,8,4,7,6,1,5,15,11,9,14,3,12,13,0}};
PG_FN U rot(U a,int k){return (a>>k)|(a<<(64-k));}
PG_FN void mix(U*v,int a,int b,int c,int d,U x,U y){v[a]+=v[b]+x;v[d]=rot(v[d]^v[a],32);v[c]+=v[d];v[b]=rot(v[b]^v[c],24);v[a]+=v[b]+y;v[d]=rot(v[d]^v[a],16);v[c]+=v[d];v[b]=rot(v[b]^v[c],63);}
struct Text{char b[128];int n;};
PG_FN void chr(Text&t,char c){if(t.n<128)t.b[t.n++]=c;}
PG_FN void raw(Text&t,const char*s){while(*s)chr(t,*s++);}
PG_FN void q(Text&t,const char*s){chr(t,'"');raw(t,s);chr(t,'"');}
PG_FN void num(Text&t,U u){char z[20];int n=0;do{z[n++]=(char)('0'+u%10);u/=10;}while(u);while(n)chr(t,z[--n]);}
PG_FN void val(Text&t,const char*s){q(t,s);} PG_FN void val(Text&t,int x){num(t,(U)x);} PG_FN void val(Text&t,U x){num(t,x);} PG_FN void val(Text&t,bool x){raw(t,x?"true":"false");}
PG_FN U hash(const Text&t){U m[16]={0},h[8],v[16];for(int i=0;i<t.n;i++)m[i>>3]|=(U)(unsigned char)t.b[i]<<((i&7)*8);for(int i=0;i<8;i++)h[i]=IV[i];h[0]^=0x01010008ULL;h[6]^=0x687061726743434eULL;for(int i=0;i<8;i++){v[i]=h[i];v[i+8]=IV[i];}v[12]^=(U)t.n;v[14]=~v[14];for(int i=0;i<12;i++){const unsigned char*s=S[i%10];mix(v,0,4,8,12,m[s[0]],m[s[1]]);mix(v,1,5,9,13,m[s[2]],m[s[3]]);mix(v,2,6,10,14,m[s[4]],m[s[5]]);mix(v,3,7,11,15,m[s[6]],m[s[7]]);mix(v,0,5,10,15,m[s[8]],m[s[9]]);mix(v,1,6,11,12,m[s[10]],m[s[11]]);mix(v,2,7,8,13,m[s[12]],m[s[13]]);mix(v,3,4,9,14,m[s[14]],m[s[15]]);}return h[0]^v[0]^v[8];}
PG_FN void add(float*x,Text&t,int weight){U h=hash(t);x[h&1023]+=(h&(1ULL<<32))?weight:-weight;}
template<class T> PG_FN void args(Text&t,T a){val(t,a);} template<class T,class... R> PG_FN void args(Text&t,T a,R...r){val(t,a);chr(t,',');args(t,r...);}
template<class... R> PG_FN void tok(float*x,int weight,R...r){Text t={{0},0};chr(t,'[');args(t,r...);chr(t,']');add(x,t,weight);}
PG_FN const char* op(int k){switch(k){case 1:return "input";case 2:return "const";case 3:return "add";case 4:return "sub";case 5:return "mul";case 6:return "and";case 7:return "or";case 8:return "xor";case 9:return "shl";case 10:return "lshr";case 11:return "ashr";default:return "invalid";}}
struct Node{int op,a,b;U v;};struct Graph{Node n[15];int count,ports,root,w;};
PG_FN int leaf(Graph&g,int k,U v){for(int j=0;j<g.count;j++)if(g.n[j].op==k&&g.n[j].v==v)return j;int j=g.count++;g.n[j]={k,-1,-1,v};return j;}
PG_FN int binary(Graph&g,int k,int a,int b){int j=g.count++;g.n[j]={k,a,b,0};return j;}
PG_FN int port(const Graph&g,int j){int p=0;for(int i=0;i<j;i++)p+=g.n[i].op==1;return p;}
PG_FN void pathitem(Text&t,const Graph&g,int p,int j){chr(t,'[');args(t,"operand",p,op(g.n[j].op),g.w);chr(t,']');}
PG_FN void pack(const Graph&g,float*x){for(int i=0;i<1024;i++)x[i]=0;int w=g.w,r=g.root;tok(x,1,"abi","unknown");tok(x,1,"substage","unknown");tok(x,1,"size",g.count);tok(x,2,"root",op(g.n[r].op),w);for(int i=0;i<g.count;i++){const Node&n=g.n[i];const char*k=op(n.op);tok(x,1,"node",k,w,i==r);tok(x,1,"position",i,k,w);if(n.op==1){int p=port(g,i);tok(x,1,"attr",k,"port",p,i==r);tok(x,1,"positionattr",i,"port",p);}if(n.op==2){tok(x,1,"attr",k,"value",n.v,i==r);tok(x,1,"positionattr",i,"value",n.v);for(int j=0;j<8;j++)tok(x,1,"constant-byte",i,j,(int)((n.v>>(8*j))&255));}if(n.op>=3){for(int p=0;p<2;p++){int j=p?n.b:n.a;tok(x,1,"edge",op(g.n[j].op),k,"operand",p,j==r,i==r);tok(x,1,"edge-position",j,i,"operand",p);}}}if(g.n[r].op>=3)for(int p=0;p<2;p++){int j=p?g.n[r].b:g.n[r].a;Text t={{0},0};raw(t,"[\"rootpath\",[");pathitem(t,g,p,j);int save=t.n;raw(t,"]]");add(x,t,2);if(g.n[j].op>=3)for(int z=0;z<2;z++){t.n=save;chr(t,',');pathitem(t,g,z,z?g.n[j].b:g.n[j].a);raw(t,"]]");add(x,t,2);}}float norm=0;for(int i=0;i<1024;i++)norm+=x[i]*x[i];float s=8.0f/fmaxf(1.0f,sqrtf(norm));for(int i=0;i<1024;i++)x[i]*=s;}
PG_FN void hidden(const float*x,const float*w,const float*b,float*h){for(int j=0;j<128;j++){float z=b[j];for(int k=0;k<1024;k++)if(x[k]!=0)z+=x[k]*w[j*1024+k];h[j]=z>0?z:0;}}
PG_FN float output(const float*h,const float*w,float b){float z=b;for(int k=0;k<128;k++)z+=h[k]*w[k];return z;}
PG_FN int predict(const float*x,const float*lw,const float*lb,const float*lo,const float*lob,const float*sw,const float*sb,const float*so,const float*sob,int n,float*score){float h[128];hidden(x,lw,lb,h);*score=output(h,lo,lob[0]);hidden(x,sw,sb,h);int id=0;float best=output(h,so,sob[0]);for(int j=1;j<n;j++){float v=output(h,so+128*j,sob[j]);if(v>best){best=v;id=j;}}return id;}
}
