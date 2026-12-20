// Generated constants are substituted by extract_packed_features.py.
// Flat device storage mirrors the bounded FGraph and Token in feature.h.
__device__ void ncc_dev_tc(int*t,int c){if(t[128]>=128){t[129]=0;return;}t[t[128]++]=c;}
__device__ unsigned long long ncc_dev_word_lo(int id){switch(id){case 1:return 0x0000000065757274ULL;case 2:return 0x00000065736c6166ULL;case 3:return 0x725f65656c6c6163ULL;case 4:return 0x00646e617265706fULL;case 5:return 0x0000000000696261ULL;case 6:return 0x00000034366e6977ULL;case 7:return 0x6567617473627573ULL;case 8:return 0x006e776f6e6b6e75ULL;case 9:return 0x00000000657a6973ULL;case 10:return 0x00000000746f6f72ULL;case 11:return 0x0000000065646f6eULL;case 12:return 0x6e6f697469736f70ULL;case 13:return 0x0000000074726f70ULL;case 14:return 0x00000065756c6176ULL;case 15:return 0x0000000072747461ULL;case 16:return 0x6e6f697469736f70ULL;case 17:return 0x746e6174736e6f63ULL;case 18:return 0x0000000065676465ULL;case 19:return 0x736f702d65676465ULL;case 20:return 0x68746170746f6f72ULL;case 21:return 0x0000007475706e69ULL;case 22:return 0x00000074736e6f63ULL;case 23:return 0x0000000000646461ULL;case 24:return 0x0000000000627573ULL;case 25:return 0x00000000006c756dULL;case 26:return 0x0000000000646e61ULL;case 27:return 0x000000000000726fULL;case 28:return 0x0000000000726f78ULL;case 29:return 0x00000000006c6873ULL;case 30:return 0x000000007268736cULL;case 31:return 0x0000000072687361ULL;case 32:return 0x0000000074736163ULL;case 33:return 0x0000000079706f63ULL;case 34:return 0x000000006c6c6163ULL;}return 0;}
__device__ unsigned long long ncc_dev_word_hi(int id){switch(id){case 3:return 0x0000006e72757465ULL;case 16:return 0x0000000072747461ULL;case 17:return 0x000000657479622dULL;case 19:return 0x0000006e6f697469ULL;}return 0;}

__device__ void ncc_dev_text(int*t,int id){
 unsigned long long lo=ncc_dev_word_lo(id),hi=ncc_dev_word_hi(id);
 for(int k=0;k<8;k++){int c=(int)(lo&255ULL);if(!c)return;ncc_dev_tc(t,c);lo>>=8;}
 for(int k=0;k<8;k++){int c=(int)(hi&255ULL);if(!c)return;ncc_dev_tc(t,c);hi>>=8;}
}
__device__ void ncc_dev_quote(int*t,int id){ncc_dev_tc(t,34);ncc_dev_text(t,id);ncc_dev_tc(t,34);}
__device__ void ncc_dev_uint(int*t,unsigned long long v){
 int a[20];int i=0;do{a[i++]=48+(int)(v%10);v/=10;}while(v);while(i)ncc_dev_tc(t,a[--i]);
}
__device__ void ncc_dev_begin(int*t,int id){t[128]=0;t[129]=1;ncc_dev_tc(t,91);ncc_dev_quote(t,id);}
__device__ void ncc_dev_comma(int*t){ncc_dev_tc(t,44);}
__device__ void ncc_dev_bool(int*t,int b){ncc_dev_text(t,b?1:2);}
__device__ unsigned long long ncc_dev_rr(unsigned long long x,int n){return (x>>n)|(x<<(64-n));}
__device__ void ncc_dev_bg(unsigned long long*v,int a,int b,int c,int d,unsigned long long x,unsigned long long y){
 v[a]+=v[b]+x;v[d]=ncc_dev_rr(v[d]^v[a],32);v[c]+=v[d];v[b]=ncc_dev_rr(v[b]^v[c],24);
 v[a]+=v[b]+y;v[d]=ncc_dev_rr(v[d]^v[a],16);v[c]+=v[d];v[b]=ncc_dev_rr(v[b]^v[c],63);
}
__device__ unsigned long long ncc_dev_iv(int i){
switch(i){case 0:return 0x6a09e667f3bcc908ULL;case 1:return 0xbb67ae8584caa73bULL;case 2:return 0x3c6ef372fe94f82bULL;case 3:return 0xa54ff53a5f1d36f1ULL;case 4:return 0x510e527fade682d1ULL;case 5:return 0x9b05688c2b3e6c1fULL;case 6:return 0x1f83d9abfb41bd6bULL;case 7:return 0x5be0cd19137e2179ULL;}return 0;
}
__device__ int ncc_dev_sig(int i){
unsigned long long row=0;switch(i/16){case 0:row=0xfedcba9876543210ULL;break;case 1:row=0x357b20c16df984aeULL;break;case 2:row=0x491763eadf250c8bULL;break;case 3:row=0x8f04a562ebcd1397ULL;break;case 4:row=0xd386cb1efa427509ULL;break;case 5:row=0x91ef57d438b0a6c2ULL;break;case 6:row=0xb8293670a4def15cULL;break;case 7:row=0xa2684f05931ce7bdULL;break;case 8:row=0x5a417d2c803b9ef6ULL;break;case 9:row=0x0dc3e9bf5167482aULL;break;}return (int)((row>>((i%16)*4))&15ULL);
}
__device__ unsigned long long ncc_dev_hash(int*t){
 unsigned long long m[16];unsigned long long h[8];unsigned long long v[16];
 for(int i=0;i<16;i++)m[i]=0;
 for(int i=0;i<t[128];i++)m[i/8]|=(unsigned long long)t[i]<<((i%8)*8);
 for(int i=0;i<8;i++)h[i]=ncc_dev_iv(i);
 h[0]^=0x01010008ULL;h[6]^=0x687061726743434eULL;
 for(int i=0;i<8;i++){v[i]=h[i];v[i+8]=ncc_dev_iv(i);}
 v[12]^=(unsigned long long)t[128];v[14]=~v[14];
 for(int r=0;r<12;r++){
  int s=(r%10)*16;
  ncc_dev_bg(v,0,4,8,12,m[ncc_dev_sig(s)],m[ncc_dev_sig(s+1)]);
  ncc_dev_bg(v,1,5,9,13,m[ncc_dev_sig(s+2)],m[ncc_dev_sig(s+3)]);
  ncc_dev_bg(v,2,6,10,14,m[ncc_dev_sig(s+4)],m[ncc_dev_sig(s+5)]);
  ncc_dev_bg(v,3,7,11,15,m[ncc_dev_sig(s+6)],m[ncc_dev_sig(s+7)]);
  ncc_dev_bg(v,0,5,10,15,m[ncc_dev_sig(s+8)],m[ncc_dev_sig(s+9)]);
  ncc_dev_bg(v,1,6,11,12,m[ncc_dev_sig(s+10)],m[ncc_dev_sig(s+11)]);
  ncc_dev_bg(v,2,7,8,13,m[ncc_dev_sig(s+12)],m[ncc_dev_sig(s+13)]);
  ncc_dev_bg(v,3,4,9,14,m[ncc_dev_sig(s+14)],m[ncc_dev_sig(s+15)]);
 }
 return h[0]^v[0]^v[8];
}
__device__ void ncc_dev_put(float*f,int*t,int weight){
 ncc_dev_tc(t,93);unsigned long long h=ncc_dev_hash(t);
 f[(int)(h&1023ULL)]+=(h&(1ULL<<32))?weight:-weight;
}
__device__ int ncc_dev_optext(int op){
switch(op){case 2:return 21;case 3:return 22;case 7:return 23;case 8:return 24;case 9:return 25;case 14:return 26;case 15:return 27;case 16:return 28;case 17:return 29;case 19:return 30;case 18:return 31;case 34:return 32;case 58:return 33;case 39:return 34;}return 0;
}
__device__ int ncc_dev_width(long long t){return t==6||t==7?32:t==8||t==9?64:0;}
__device__ int ncc_dev_localid(long long*g,int n,long long r){
 for(int i=0;i<n;i++)if(g[5*i]==r)return i;return -1;
}
__device__ int ncc_dev_edge(long long*e,int*meta,int a,int b,int k,int p){
 if(a<0||b<0||meta[1]>=288)return 0;
 int z=4*meta[1]++;e[z]=a;e[z+1]=b;e[z+2]=k;e[z+3]=p;return 1;
}
// Keep each device function's control flow bounded for the PTX assembler.
__device__ int ncc_dev_add_row(const long long*rows,const long long*args,
 long long*g,long long*e,int*meta,int*par,long long v){
 const long long*r=rows+7*v;int op=(int)r[0];
 if(!ncc_dev_optext(op))return 0;
 if(op==39)return 0;
 if(meta[0]>=95)return 0;
 int width=ncc_dev_width(r[1]);if(!width)return 0;
 if(ncc_dev_localid(g,meta[0],v)>=0)return 0;
 int id=meta[0]++;long long*a=g+5*id;
 a[0]=v;a[1]=op;a[2]=width;a[3]=0;a[4]=0;
 if(op==2){
  if(r[5]<0)return 0;if(r[5]>=32)return 0;if(par[r[5]]!=-1)return 0;
  par[r[5]]=id;a[3]=1;a[4]=r[5];
 }
 if(op==3){a[3]=2;a[4]=width==32?(unsigned)(r[5]):r[5];}
 int count=2;
 if(op==2||op==3)count=0;
 else if(op==34||op==58)count=1;
 for(int k=0;k<32;k++){
  long long x=args[32*v+k];
  if(k>=count){if(x!=-1)return 0;}
  else{
   int src=ncc_dev_localid(g,meta[0],x);
   if(src<0)return 0;if(src>=id)return 0;
   if(!ncc_dev_edge(e,meta,src,id,0,k))return 0;
  }
 }
 return 1;
}
__device__ int ncc_dev_finish(const long long*rows,const long long*args,
 const unsigned char*live,long long site,long long n,int w,long long ret,
 long long*g,long long*e,int*meta,int*par,int arity){
 if(ret<0)return 0;if(meta[0]<1)return 0;if(arity<1)return 0;
 int rv=ncc_dev_localid(g,meta[0],args[32*ret]);if(rv<0)return 0;
 if(g[5*rv+2]!=w)return 0;
 for(int k=1;k<32;k++)if(args[32*ret+k]!=-1)return 0;
 int root=meta[0]++;meta[2]=root;long long*z=g+5*root;
 z[0]=site;z[1]=39;z[2]=w;z[3]=0;z[4]=0;
 for(int k=0;k<32;k++){
  long long x=args[32*site+k];
  if(k>=arity){if(x!=-1)return 0;if(par[k]>=0)return 0;continue;}
  if(par[k]<0)return 0;if(x<0)return 0;if(x>=n)return 0;if(!live[x])return 0;
  if(ncc_dev_width(rows[7*x+1])!=g[5*par[k]+2])return 0;
  if(!ncc_dev_edge(e,meta,par[k],root,0,k))return 0;
 }
 return ncc_dev_edge(e,meta,rv,root,1,0);
}
__device__ int ncc_dev_extract(long long B,long long C,long long E,long long F,
 const long long*counts,const long long*rows,const long long*args,const long long*targets,
 const long long*mem,const long long*call,const long long*order,const unsigned char*live,
 const unsigned*producer,long long site,long long*g,long long*e,int*meta){
 meta[0]=0;meta[1]=0;meta[2]=-1;
 if(B!=1)return 0;if(producer[0])return 0;
 long long n=counts[0],nl=counts[1],ne=counts[3],nf=counts[7];
 if(n<1)return 0;if(n>C)return 0;if(nl<0)return 0;if(nl>n)return 0;
 if(ne<0)return 0;if(ne>E)return 0;if(nf<1)return 0;if(nf>F)return 0;
 if(site<0)return 0;if(site>=n)return 0;if(!live[site])return 0;
 if(rows[7*site]!=39)return 0;
 long long callee=call[site],caller=rows[7*site+3];int w=ncc_dev_width(rows[7*site+1]);
 if(callee<0)return 0;if(callee>=nf)return 0;if(callee==caller)return 0;if(!w)return 0;
 long long body=-1,ret=-1;int par[32];for(int j=0;j<32;j++)par[j]=-1;
 int arity=0,seen=0;
 for(long long j=0;j<n;j++)if(live[j]&&rows[7*j+3]==callee){if(j<nl)return 0;seen++;}
 for(long long j=0;j<ne;j++){
  long long v=order[j];if(v<0)return 0;if(v>=n)return 0;if(v<nl)return 0;
  if(!live[v])continue;if(rows[7*v+3]!=callee)continue;seen--;
  const long long*r=rows+7*v;int op=(int)r[0];if(body==-1)body=r[2];
  if(r[2]!=body)return 0;if(ret!=-1)return 0;if(mem[v]!=-1)return 0;
  if(call[v]!=-1)return 0;if(targets[2*v]!=-1)return 0;if(targets[2*v+1]!=-1)return 0;
  if(op==42){ret=v;continue;}
  if(!ncc_dev_add_row(rows,args,g,e,meta,par,v))return 0;
  if(op==2)arity++;
 }
 if(seen)return 0;
 return ncc_dev_finish(rows,args,live,site,n,w,ret,g,e,meta,par,arity);
}
__device__ void ncc_dev_path(int*t,long long*g,long long*e,int id){
 long long*p=e+4*id;long long*a=g+5*p[0];ncc_dev_tc(t,91);ncc_dev_quote(t,p[2]?3:4);
 ncc_dev_comma(t);ncc_dev_uint(t,p[3]);ncc_dev_comma(t);ncc_dev_quote(t,ncc_dev_optext(a[1]));
 ncc_dev_comma(t);ncc_dev_uint(t,a[2]);ncc_dev_tc(t,93);
}
__device__ int ncc_dev_pack(long long*g,long long*e,int*meta,float*f){
 int n=meta[0],ne=meta[1],root=meta[2];int t[130];
 for(int i=0;i<1024;i++)f[i]=0;
 ncc_dev_begin(t,5);ncc_dev_comma(t);ncc_dev_quote(t,6);ncc_dev_put(f,t,1);
 ncc_dev_begin(t,7);ncc_dev_comma(t);ncc_dev_quote(t,8);ncc_dev_put(f,t,1);
 ncc_dev_begin(t,9);ncc_dev_comma(t);ncc_dev_uint(t,n);ncc_dev_put(f,t,1);
 ncc_dev_begin(t,10);ncc_dev_comma(t);ncc_dev_quote(t,ncc_dev_optext(g[5*root+1]));
 ncc_dev_comma(t);ncc_dev_uint(t,g[5*root+2]);ncc_dev_put(f,t,2);
 for(int i=0;i<n;i++){
  long long*a=g+5*i;int op=ncc_dev_optext(a[1]),r=i==root;
  ncc_dev_begin(t,11);ncc_dev_comma(t);ncc_dev_quote(t,op);ncc_dev_comma(t);ncc_dev_uint(t,a[2]);ncc_dev_comma(t);ncc_dev_bool(t,r);ncc_dev_put(f,t,1);
  ncc_dev_begin(t,12);ncc_dev_comma(t);ncc_dev_uint(t,i);ncc_dev_comma(t);ncc_dev_quote(t,op);ncc_dev_comma(t);ncc_dev_uint(t,a[2]);ncc_dev_put(f,t,1);
  if(a[3]){
   int kind=a[3]==1?13:14;
   ncc_dev_begin(t,15);ncc_dev_comma(t);ncc_dev_quote(t,op);ncc_dev_comma(t);ncc_dev_quote(t,kind);ncc_dev_comma(t);ncc_dev_uint(t,a[4]);ncc_dev_comma(t);ncc_dev_bool(t,r);ncc_dev_put(f,t,1);
   ncc_dev_begin(t,16);ncc_dev_comma(t);ncc_dev_uint(t,i);ncc_dev_comma(t);ncc_dev_quote(t,kind);ncc_dev_comma(t);ncc_dev_uint(t,a[4]);ncc_dev_put(f,t,1);
   if(a[3]==2)for(int j=0;j<8;j++){ncc_dev_begin(t,17);ncc_dev_comma(t);ncc_dev_uint(t,i);ncc_dev_comma(t);ncc_dev_uint(t,j);ncc_dev_comma(t);ncc_dev_uint(t,((unsigned long long)a[4]>>(8*j))&255ULL);ncc_dev_put(f,t,1);}
  }
 }
 for(int i=0;i<ne;i++){
  long long*p=e+4*i;long long*a=g+5*p[0],*b=g+5*p[1];int kind=p[2]?3:4;
  ncc_dev_begin(t,18);ncc_dev_comma(t);ncc_dev_quote(t,ncc_dev_optext(a[1]));ncc_dev_comma(t);ncc_dev_quote(t,ncc_dev_optext(b[1]));ncc_dev_comma(t);ncc_dev_quote(t,kind);
  ncc_dev_comma(t);ncc_dev_uint(t,p[3]);ncc_dev_comma(t);ncc_dev_bool(t,p[0]==root);ncc_dev_comma(t);ncc_dev_bool(t,p[1]==root);ncc_dev_put(f,t,1);
  ncc_dev_begin(t,19);ncc_dev_comma(t);ncc_dev_uint(t,p[0]);ncc_dev_comma(t);ncc_dev_uint(t,p[1]);ncc_dev_comma(t);ncc_dev_quote(t,kind);ncc_dev_comma(t);ncc_dev_uint(t,p[3]);ncc_dev_put(f,t,1);
  if(p[1]==root){
   ncc_dev_begin(t,20);ncc_dev_comma(t);ncc_dev_tc(t,91);ncc_dev_path(t,g,e,i);ncc_dev_tc(t,93);ncc_dev_put(f,t,2);
   for(int j=0;j<ne;j++)if(e[4*j+1]==p[0]){ncc_dev_begin(t,20);ncc_dev_comma(t);ncc_dev_tc(t,91);ncc_dev_path(t,g,e,i);ncc_dev_comma(t);ncc_dev_path(t,g,e,j);ncc_dev_tc(t,93);if(!t[129])return 0;ncc_dev_put(f,t,2);}
  }
 }
 float ss=0;for(int i=0;i<1024;i++)ss+=f[i]*f[i];
 float norm=ncc_ptx_sqrt_f32(ss);if(norm<1)norm=1;
 for(int i=0;i<1024;i++)f[i]=f[i]/norm*8;return 1;
}
__global__ void ncc_native_packed_features(long long B,long long C,long long E,long long F,
 const long long*counts,const long long*rows,const long long*args,const long long*targets,
 const long long*mem,const long long*call,const long long*order,const unsigned char*live,
 const unsigned*producer,const long long*list,int off,int n,float*x,int*valid){
 int i=blockIdx.x*blockDim.x+threadIdx.x;if(i>=n)return;
 long long g[480];long long e[1152];int meta[3];float*z=x+(long long)i*1024;
 int yes=ncc_dev_extract(B,C,E,F,counts,rows,args,targets,mem,call,order,live,producer,list[off+i],g,e,meta)&&ncc_dev_pack(g,e,meta,z);
 valid[off+i]=yes?1:0;if(!yes)for(int j=0;j<1024;j++)z[j]=0;
}
