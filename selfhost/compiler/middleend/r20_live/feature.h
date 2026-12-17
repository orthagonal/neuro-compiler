#pragma once
#include <stdint.h>
#include <math.h>
#include "legacy/e17_history/native_e2/pipeline.h"
#include "b3/ops.h"
/* R13 graph-v1 token hashing for a restricted native scalar call view.
   No teacher labels, symbol names, phase IDs or absolute SSA IDs in features.
   Diagnostic: bounded per-site lane; not the final production tensorizer. */
#ifdef __CUDACC__
#define FX __device__ inline
#else
#define FX inline
#endif
struct Token { unsigned char s[128]; int n; bool ok; FX Token():n(0),ok(true){} FX void ch(char x){if(n>=128){ok=false;return;}s[n++]=(unsigned char)x;} FX void str(const char*x){while(*x)ch(*x++);} FX void quoted(const char*x){ch('"');str(x);ch('"');} FX void u(uint64_t v){char a[20];int i=0;do{a[i++]=(char)('0'+v%10);v/=10;}while(v);while(i)ch(a[--i]);} FX void boolean(bool b){str(b?"true":"false");} FX void comma(){ch(',');}};
FX uint64_t rr(uint64_t x,int n){return (x>>n)|(x<<(64-n));}
FX void bg(uint64_t*v,int a,int b,int c,int d,uint64_t x,uint64_t y){v[a]+=v[b]+x;v[d]=rr(v[d]^v[a],32);v[c]+=v[d];v[b]=rr(v[b]^v[c],24);v[a]+=v[b]+y;v[d]=rr(v[d]^v[a],16);v[c]+=v[d];v[b]=rr(v[b]^v[c],63);}
FX uint64_t hash_token(const Token&t){
 const uint64_t iv[8]={0x6a09e667f3bcc908ULL,0xbb67ae8584caa73bULL,0x3c6ef372fe94f82bULL,0xa54ff53a5f1d36f1ULL,0x510e527fade682d1ULL,0x9b05688c2b3e6c1fULL,0x1f83d9abfb41bd6bULL,0x5be0cd19137e2179ULL};
 const unsigned char sig[10][16]={{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},{14,10,4,8,9,15,13,6,1,12,0,2,11,7,5,3},{11,8,12,0,5,2,15,13,10,14,3,6,7,1,9,4},{7,9,3,1,13,12,11,14,2,6,5,10,4,0,15,8},{9,0,5,7,2,4,10,15,14,1,11,12,6,8,3,13},{2,12,6,10,0,11,8,3,4,13,7,5,15,14,1,9},{12,5,1,15,14,13,4,10,0,7,6,3,9,2,8,11},{13,11,7,14,12,1,3,9,5,0,15,4,8,6,2,10},{6,15,14,9,11,3,0,8,12,2,13,7,1,4,10,5},{10,2,8,4,7,6,1,5,15,11,9,14,3,12,13,0}};
 uint64_t m[16]={},h[8],v[16];for(int i=0;i<t.n;i++)m[i/8]|=(uint64_t)t.s[i]<<((i%8)*8);for(int i=0;i<8;i++)h[i]=iv[i];h[0]^=0x01010008ULL;h[6]^=0x687061726743434eULL;for(int i=0;i<8;i++){v[i]=h[i];v[i+8]=iv[i];}v[12]^=t.n;v[14]=~v[14];for(int r=0;r<12;r++){const unsigned char*p=sig[r%10];bg(v,0,4,8,12,m[p[0]],m[p[1]]);bg(v,1,5,9,13,m[p[2]],m[p[3]]);bg(v,2,6,10,14,m[p[4]],m[p[5]]);bg(v,3,7,11,15,m[p[6]],m[p[7]]);bg(v,0,5,10,15,m[p[8]],m[p[9]]);bg(v,1,6,11,12,m[p[10]],m[p[11]]);bg(v,2,7,8,13,m[p[12]],m[p[13]]);bg(v,3,4,9,14,m[p[14]],m[p[15]]);}return h[0]^v[0]^v[8];}
FX void put(float*f,Token&t,int w=1){t.ch(']');uint64_t h=hash_token(t);f[h&1023]+=(h&(1ULL<<32))?w:-w;}
FX Token begin(const char*s){Token t;t.ch('[');t.quoted(s);return t;}
FX const char* opstr(int op){switch(op){case OP_arg:return "input";case OP_const:return "const";case OP_add:return "add";case OP_sub:return "sub";case OP_mul:return "mul";case OP_and:return "and";case OP_or:return "or";case OP_xor:return "xor";case OP_shl:return "shl";case OP_lshr:return "lshr";case OP_ashr:return "ashr";case OP_cast:return "cast";case OP_copy:return "copy";case OP_call:return "call";default:return 0;}}
FX int width(E2I t){return t==6||t==7?32:t==8||t==9?64:0;}
struct FNode { E2I row; int op,w,attr; uint64_t value; }; // attr 0 none 1 port 2 value
struct FEdge {int a,b,kind,port;};
struct FGraph {int n,ne,root;FNode nodes[96];FEdge edges[288];};
FX bool inrange(E2I x,E2I n){return x>=0&&x<n;}
FX int localid(const FGraph&g,E2I r){for(int i=0;i<g.n;i++)if(g.nodes[i].row==r)return i;return -1;}
FX bool edge(FGraph&g,int a,int b,int k,int p){if(a<0||b<0||g.ne>=288)return false;g.edges[g.ne++]={a,b,k,p};return true;}
FX bool extract_graph(E2SSA s,E2I site,FGraph&g){g.n=g.ne=0;g.root=-1;if(s.B!=1||s.producer[0])return false;E2I n=s.counts[0],nl=s.counts[1],ne=s.counts[3],nf=s.counts[7];if(n<1||n>s.C||nl<0||nl>n||ne<0||ne>s.E||nf<1||nf>s.F||!inrange(site,n)||!s.live[site]||s.rows[7*site]!=OP_call)return false;E2I callee=s.call[site],caller=s.rows[7*site+3];int w=width(s.rows[7*site+1]);if(!inrange(callee,nf)||callee==caller||!w)return false;E2I body=-1,ret=-1;int par[32];for(int j=0;j<32;j++)par[j]=-1;int arity=0,seen=0;
 for(E2I j=0;j<n;j++)if(s.live[j]&&s.rows[7*j+3]==callee){if(j<nl)return false;seen++;}
 for(E2I j=0;j<ne;j++){E2I v=s.order[j];if(!inrange(v,n)||v<nl)return false;if(!s.live[v]||s.rows[7*v+3]!=callee)continue;seen--;const E2I*r=s.rows+7*v;int op=(int)r[0];if(body==-1)body=r[2];if(r[2]!=body||ret!=-1||s.mem[v]!=-1||s.call[v]!=-1||s.targets[2*v]!=-1||s.targets[2*v+1]!=-1)return false;if(op==OP_ret){ret=v;continue;}if(!opstr(op)||op==OP_call||g.n>=95||!width(r[1])||localid(g,v)>=0)return false;int id=g.n++;FNode &a=g.nodes[id];a={v,op,width(r[1]),0,0};if(op==OP_arg){if(r[5]<0||r[5]>=32||par[r[5]]!=-1)return false;par[r[5]]=id;arity++;a.attr=1;a.value=(uint64_t)r[5];}if(op==OP_const){a.attr=2;a.value=a.w==32?(uint32_t)r[5]:(uint64_t)r[5];}
  int count=op==OP_arg||op==OP_const?0:op==OP_cast||op==OP_copy?1:2;for(int k=0;k<32;k++){E2I x=s.args[32*v+k];if(k>=count){if(x!=-1)return false;}else{int src=localid(g,x);if(src<0||src>=id||!edge(g,src,id,0,k))return false;}}
 }
 if(seen||ret<0||g.n<1||arity<1)return false;int rv=localid(g,s.args[32*ret]);if(rv<0||g.nodes[rv].w!=w)return false;for(int k=1;k<32;k++)if(s.args[32*ret+k]!=-1)return false;g.root=g.n++;g.nodes[g.root]={site,OP_call,w,0,0};for(int k=0;k<32;k++){E2I x=s.args[32*site+k];if(k<arity){if(par[k]<0||!inrange(x,n)||!s.live[x]||width(s.rows[7*x+1])!=g.nodes[par[k]].w||!edge(g,par[k],g.root,0,k))return false;}else if(x!=-1||par[k]>=0)return false;}return edge(g,rv,g.root,1,0);}
FX const char* kind(int k){return k?"callee_return":"operand";}
FX void path_part(Token&t,const FGraph&g,const FEdge&e){t.ch('[');t.quoted(kind(e.kind));t.comma();t.u(e.port);t.comma();t.quoted(opstr(g.nodes[e.a].op));t.comma();t.u(g.nodes[e.a].w);t.ch(']');}
FX bool pack_graph(const FGraph&g,float*f){for(int i=0;i<1024;i++)f[i]=0;Token t=begin("abi");t.comma();t.quoted("win64");put(f,t);t=begin("substage");t.comma();t.quoted("unknown");put(f,t);t=begin("size");t.comma();t.u(g.n);put(f,t);t=begin("root");t.comma();t.quoted(opstr(g.nodes[g.root].op));t.comma();t.u(g.nodes[g.root].w);put(f,t,2);
 for(int i=0;i<g.n;i++){const FNode&n=g.nodes[i];const char*op=opstr(n.op);bool r=i==g.root;t=begin("node");t.comma();t.quoted(op);t.comma();t.u(n.w);t.comma();t.boolean(r);put(f,t);t=begin("position");t.comma();t.u(i);t.comma();t.quoted(op);t.comma();t.u(n.w);put(f,t);if(n.attr){const char*k=n.attr==1?"port":"value";t=begin("attr");t.comma();t.quoted(op);t.comma();t.quoted(k);t.comma();t.u(n.value);t.comma();t.boolean(r);put(f,t);t=begin("positionattr");t.comma();t.u(i);t.comma();t.quoted(k);t.comma();t.u(n.value);put(f,t);if(n.attr==2)for(int j=0;j<8;j++){t=begin("constant-byte");t.comma();t.u(i);t.comma();t.u(j);t.comma();t.u((n.value>>(8*j))&255);put(f,t);}}}
 for(int i=0;i<g.ne;i++){const FEdge&e=g.edges[i];t=begin("edge");t.comma();t.quoted(opstr(g.nodes[e.a].op));t.comma();t.quoted(opstr(g.nodes[e.b].op));t.comma();t.quoted(kind(e.kind));t.comma();t.u(e.port);t.comma();t.boolean(e.a==g.root);t.comma();t.boolean(e.b==g.root);put(f,t);t=begin("edge-position");t.comma();t.u(e.a);t.comma();t.u(e.b);t.comma();t.quoted(kind(e.kind));t.comma();t.u(e.port);put(f,t);if(e.b==g.root){t=begin("rootpath");t.comma();t.ch('[');path_part(t,g,e);t.ch(']');put(f,t,2);for(int j=0;j<g.ne;j++)if(g.edges[j].b==e.a){t=begin("rootpath");t.comma();t.ch('[');path_part(t,g,e);t.comma();path_part(t,g,g.edges[j]);t.ch(']');if(!t.ok)return false;put(f,t,2);}}}
 float ss=0;for(int i=0;i<1024;i++)ss+=f[i]*f[i];float norm=sqrtf(ss);if(norm<1)norm=1;for(int i=0;i<1024;i++)f[i]=f[i]/norm*8;return true;}
#undef FX
