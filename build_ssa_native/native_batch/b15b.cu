int ncc_dev_g15_clamp(long long x,int hi){return x<0?0:x>hi?hi:(int)x;}

float ncc_dev_g15_gelu(float z){return z*.5f*(1.f+ncc_ptx_erf_f32(z*.7071067811865475f));}

float ncc_dev_g15_input(const float*w,const long long*c,const unsigned char*l,int d){
 if(d<12)return w[0+c[0]*12+d];
 if(d<17)return w[1560+c[1]*5+d-12];
 if(d<20)return w[1650+c[2]*3+d-17];
 if(d<29)return w[2040+c[3+(d-20)/3]*3+(d-20)%3];
 return (float)l[d-29];
}

void ncc_dev_g15_features(const long long*h,const long long*o,long long j,int k,long long*c,unsigned char*l){
 const long long*a=h+16*(j+k),*p=o+14*(j+k),*b=h+16*j;
 c[0]=ncc_dev_g15_clamp(a[0]+1,129);c[1]=ncc_dev_g15_clamp(a[13]+1,17);c[2]=ncc_dev_g15_clamp(a[1]+1,129);
 for(int i=0;i<3;i++)c[3+i]=ncc_dev_g15_clamp(p[2*i],9);
 l[0]=a[2]==b[2];l[1]=a[4]==b[4]&&a[5]==b[5];
 for(int i=0;i<3;i++)l[2+i]=p[2*i]==1&&p[2*i+1]==b[11]&&b[11]>=0;
}

float ncc_dev_g15_dense(const float*w,const float*b,const float*x,int n,int j){float z=b[j];for(int i=0;i<n;i++)z+=w[j*n+i]*x[i];return z;}



int ncc_dev_g15_width(long long t){return t==2||t==3||t==12?8:t==4||t==5?16:t==6||t==7?32:t==8||t==9||(t>=16&&t!=(1LL<<52))?64:0;}

int ncc_dev_g15_cc(long long op){int c[10];c[0]=4;c[1]=5;c[2]=12;c[3]=14;c[4]=15;c[5]=13;c[6]=2;c[7]=6;c[8]=7;c[9]=3;return op==32?4:op==33?5:op>=20&&op<=29?c[op-20]:-1;}

int ncc_dev_g15_live(long long s_C,long long s_E,long long s_K,const long long* s_counts,const long long* s_rows,const long long* s_args,const long long* s_targets,const long long* s_mem,const long long* s_call,const unsigned char* s_live,const unsigned* s_producer,long long v){return v>=0&&v<s_counts[0]&&v<s_C&&s_live[v];}

int ncc_dev_g15_empty(const long long*p,int start,int stop){for(int i=start;i<stop;i++)if(p[i]!=-1)return 0;return 1;}

int ncc_dev_g15_op(const long long*p,int slot,long long k,long long v){return p[slot*2]==k&&p[slot*2+1]==v;}

int ncc_dev_g15_cert(long long s_C,long long s_E,long long s_K,const long long* s_counts,const long long* s_rows,const long long* s_args,const long long* s_targets,const long long* s_mem,const long long* s_call,const unsigned char* s_live,const unsigned* s_producer,long long O,long long count,const long long*h,const long long*o,long long j,const unsigned*su,const unsigned*mu,const unsigned*protect,const unsigned*defs){
 if(*s_producer||s_counts[0]<1||s_counts[0]>s_C||count<7||count>O||j<0||j+6>=count)return -1;
 long long n=s_counts[0],V=3*s_C;const long long*z=h+16*j,*r=s_rows,*a=s_args;long long row=z[2],br=z[4*16+2];
 if(!ncc_dev_g15_live(s_C,s_E,s_K,s_counts,s_rows,s_args,s_targets,s_mem,s_call,s_live,s_producer,row)||!ncc_dev_g15_live(s_C,s_E,s_K,s_counts,s_rows,s_args,s_targets,s_mem,s_call,s_live,s_producer,br)||row==br)return -1;
 const long long*sr=r+7*row,*brow=r+7*br,*sa=a+32*row,*ba=a+32*br;
 long long op=sr[0],x=sa[0],y=sa[1];int cc=ncc_dev_g15_cc(op);int unary=op==32||op==33;
 if(cc<0||sr[1]!=6||!ncc_dev_g15_live(s_C,s_E,s_K,s_counts,s_rows,s_args,s_targets,s_mem,s_call,s_live,s_producer,x)||(!unary&&!ncc_dev_g15_live(s_C,s_E,s_K,s_counts,s_rows,s_args,s_targets,s_mem,s_call,s_live,s_producer,y))||!ncc_dev_g15_empty(sa,2,32)||(unary&&y!=-1))return -1;
 long long xt=r[7*x+1],yt=unary?0:r[7*y+1];int w=ncc_dev_g15_width(xt);
 if(!w||(!unary&&!(xt==yt&&((xt>=2&&xt<=9)||(xt>=16&&(op==20||op==21))))))return -1;
 if(sr[2]!=z[4]||sr[3]!=z[5]||brow[2]!=z[4]||brow[3]!=z[5]||brow[0]!=41||ba[0]!=row||!ncc_dev_g15_empty(ba,1,32))return -1;
 if(r[7*x+3]!=sr[3]||(!unary&&r[7*y+3]!=sr[3]))return -1;
 if(su[row]!=1||mu[row]!=1||protect[row]||defs[row]!=1||protect[br]||s_mem[row]>=0||s_call[row]>=0||s_mem[br]>=0||s_call[br]>=0)return -1;
 long long t0=z[11],t1=z[16+11];if(t0!=n+2*row||t1!=t0+1||t0<0||t1>=V||mu[t0]!=1||mu[t1]!=1||protect[t0]||protect[t1]||defs[t0]!=1||defs[t1]!=1)return -1;
 int codes[7];codes[0]=47;codes[1]=47;codes[2]=24+13*(w==8?0:w==16?1:w==32?2:3)+(unary?1:0);codes[3]=89;codes[4]=51;codes[5]=11;codes[6]=10;
 for(int k=0;k<7;k++){
  const long long*q=h+16*(j+k),*p=o+14*(j+k);int used=k==3?3:k>=5?1:2;
  if(q[0]!=codes[k]||q[3]!=(k<4?k:k-4)||q[2]!=(k<4?row:br)||q[4]!=z[4]||q[5]!=z[5])return -1;
  for(int i=used;i<7;i++)if(p[2*i])return -1;
 }
 for(int k=0;k<2;k++){const long long*q=h+16*(j+k),*p=o+14*(j+k);if(q[1]!=32||q[10]||q[14]||q[15]||!ncc_dev_g15_op(p,0,1,t0+k)||!ncc_dev_g15_op(p,1,4,k))return -1;}
 const long long*q=h+16*(j+2),*p=o+14*(j+2);if(q[1]!=w||q[11]!=-1||q[14]||q[15]!=4294967296LL||!ncc_dev_g15_op(p,0,1,x)||!ncc_dev_g15_op(p,1,unary?4:1,unary?0:y))return -1;
 q=h+16*(j+3);p=o+14*(j+3);if(q[11]!=row||q[1]!=32||q[10]!=64||q[13]!=cc||q[14]!=4294967296LL||q[15]||!ncc_dev_g15_op(p,0,1,row)||!ncc_dev_g15_op(p,1,1,t0)||!ncc_dev_g15_op(p,2,1,t1))return -1;
 q=h+16*(j+4);p=o+14*(j+4);if(q[1]!=32||q[11]!=-1||q[14]||q[15]!=4294967296LL||!ncc_dev_g15_op(p,0,1,row)||!ncc_dev_g15_op(p,1,4,0))return -1;
 q=h+16*(j+5);p=o+14*(j+5);const long long*last=q+16;if(q[13]!=5||q[14]!=4294967296LL||q[15]||q[10]!=4||last[14]||last[15]||last[10]!=4)return -1;
 if(!ncc_dev_g15_op(p,0,3,s_targets[2*br])||!ncc_dev_g15_op(p+14,0,3,s_targets[2*br+1])||s_targets[2*br]<0||s_targets[2*br+1]<0||s_targets[2*br]>=s_K||s_targets[2*br+1]>=s_K)return -1;
 return cc;
}



float ncc_dev_b15b_gelu(float x){return x*.5f*(1.0f+ncc_ptx_erf_f32(x*0.7071067811865475244f));}

int ncc_dev_b15b_i(long long x,int n){return x<0?0:x>=n?n-1:(int)x;}

int ncc_dev_b15b_lit(long long k,long long v){
 if(k!=4)return 0;if(v==0)return 1;if(v==1)return 2;if(v==-1)return 3;
 if(v>=-128&&v<=127)return 4;if(v>=-2147483648LL&&v<=2147483647LL)return 5;return 6;
}

void ncc_dev_b15b_ln(float*z,const float*x,const float*w,const float*b){
 float mean=0.0f;for(int k=0;k<48;k++)mean+=x[k];mean/=48.0f;float var=0.0f;for(int k=0;k<48;k++){float d=x[k]-mean;var+=d*d;}var/=48.0f;float inv=ncc_ptx_rsqrt_f32(var+1.0e-5f);for(int k=0;k<48;k++)z[k]=((x[k]-mean)*inv)*w[k]+b[k];
}

void ncc_dev_b15b_node(const long long*h,const long long*o,int j,int node,int *cat,float*z,const float*w,float*dbg){
 const long long*hh=h+16*(j+node),*oo=o+14*(j+node);cat[0]=ncc_dev_b15b_i(hh[0]+1,130);cat[1]=ncc_dev_b15b_i(hh[1]+1,130);
 for(int q=0;q<3;q++){long long k=oo[2*q],v=oo[2*q+1];cat[2+q]=ncc_dev_b15b_i(k,10);cat[5+q]=ncc_dev_b15b_lit(k,v);}cat[8]=hh[13]>=0;cat[9]=hh[11]>=0;cat[10]=hh[14]!=0;cat[11]=hh[15]!=0;
 float x[46];int p=0;
 /* Embedding concatenation in the source order: op, width, kind[3],
    literal[3], scalar flags[4], positional embedding. */
 for(int k=0;k<12;k++)x[k]=w[0+cat[0]*12+k];p=12;
 for(int k=0;k<4;k++)x[p+k]=w[1560+cat[1]*4+k];p+=4;
 for(int q=0;q<3;q++)for(int k=0;k<4;k++)x[p++]=w[2080+cat[2+q]*4+k];
 for(int q=0;q<3;q++)for(int k=0;k<3;k++)x[p++]=w[2120+cat[5+q]*3+k];
 for(int q=8;q<12;q++)x[p++]=(float)cat[q];
 for(int k=0;k<5;k++)x[p++]=w[2141+node*5+k];
 if(dbg)for(int k=0;k<46;k++)dbg[node*94+k]=x[k];
 float y[48];for(int r=0;r<48;r++){float s=w[4384+r];for(int k=0;k<46;k++)s+=w[2176+r*46+k]*x[k];y[r]=ncc_dev_b15b_gelu(s);}for(int k=0;k<48;k++)z[k]=y[k];
 if(dbg)for(int k=0;k<48;k++)dbg[node*94+46+k]=z[k];
}

void ncc_dev_b15b_model_nodes(const long long*h,const long long*o,int j,const float*w,int *pred,float*dbg,int nodes){
 float z[336],next[336],msg[48],x[102];int cat[84],edge[294];
 for(int i=0;i<nodes;i++)ncc_dev_b15b_node(h,o,j,i,(cat+(i)*12),(z+(i)*48),w,dbg);
 for(int i=0;i<nodes;i++)for(int other=0;other<nodes;other++){const long long*hh=h+16*(j+i),*oh=h+16*(j+other),*oo=o+14*(j+i);for(int q=0;q<3;q++)edge[((i)*7+(other))*6+(q)]=(oo[2*q+1]==oh[11]&&oo[2*q]==1);edge[((i)*7+(other))*6+(3)]=hh[4]==oh[4]&&hh[5]==oh[5];edge[((i)*7+(other))*6+(4)]=hh[2]==oh[2];edge[((i)*7+(other))*6+(5)]=hh[11]==oh[11]&&hh[11]>=0;}
 for(int pass=0;pass<2;pass++){
  int mw=pass?7072:4432,mb=pass?9664:7024;
   for(int i=0;i<nodes;i++){
   for(int k=0;k<48;k++)msg[k]=0.0f;
    for(int other=0;other<nodes;other++){
    for(int k=0;k<48;k++){float s=w[mb+k];for(int q=0;q<48;q++)s+=w[mw+k*54+q]*z[(other)*48+(q)];for(int q=0;q<6;q++)s+=w[mw+k*54+48+q]*(float)edge[((i)*7+(other))*6+(q)];msg[k]+=ncc_dev_b15b_gelu(s);}
   }
    for(int k=0;k<48;k++)msg[k]/=(float)nodes;
   int uw=pass?14464:9712,ub=pass?19072:14320,ug=pass?19120:14368,ube=pass?19168:14416;
   for(int k=0;k<48;k++){float s=w[ub+k];for(int q=0;q<48;q++)s+=w[uw+k*96+q]*z[(i)*48+(q)];for(int q=0;q<48;q++)s+=w[uw+k*96+48+q]*msg[q];x[k]=ncc_dev_b15b_gelu(s);}ncc_dev_b15b_ln((next+(i)*48),x,w+ug,w+ube);
  }
   for(int i=0;i<nodes;i++)for(int k=0;k<48;k++)z[(i)*48+(k)]=next[(i)*48+(k)];
   if(dbg)for(int i=0;i<nodes;i++)for(int k=0;k<48;k++)dbg[658+pass*336+i*48+k]=z[(i)*48+(k)];
 }
  float pool[48];for(int k=0;k<48;k++){pool[k]=0.0f;for(int i=0;i<nodes;i++)pool[k]+=z[(i)*48+(k)];pool[k]/=(float)nodes;}
  for(int i=0;i<nodes;i++){
  float q[64];for(int k=0;k<64;k++){float s=w[25360+k];for(int u=0;u<48;u++)s+=w[19216+k*96+u]*z[(i)*48+(u)];for(int u=0;u<48;u++)s+=w[19216+k*96+48+u]*pool[u];q[k]=ncc_dev_b15b_gelu(s);}
  float out[28];for(int k=0;k<28;k++){float s=w[27216+k];for(int u=0;u<64;u++)s+=w[25424+k*64+u]*q[u];out[k]=s;if(dbg)dbg[1330+i*28+k]=s;}
  int off=0;for(int head=0;head<5;head++){int n=head==0?2:head==1?8:head==2?2:8;int best=0;for(int k=1;k<n;k++)if(out[off+k]>out[off+best])best=k;pred[(i)*5+(head)]=best;off+=n;}
 }
}



__global__ void ncc_native_g15b_infer(long long s_C,long long s_E,long long s_K,const long long* s_counts,const long long* s_rows,const long long* s_args,const long long* s_targets,const long long* s_mem,const long long* s_call,const unsigned char* s_live,const unsigned* s_producer,long long O,const long long*n,const unsigned*status,const long long*h,const long long*o,const float*w,const unsigned*su,const unsigned*mu,const unsigned*prot,const unsigned*defs,int*take,int*decoded,float*model_debug,unsigned*stats){if(threadIdx.x)return;
 long long j=blockIdx.x;int t=threadIdx.x;
 if(!t)take[j]=-1;
 if(*status||*s_producer||s_counts[0]<0||s_counts[0]>s_C||*n<0||*n>O||j+6>=*n||h[16*j]!=47)return;
 if(!t){ncc_ptx_atomic_add_u32(stats,1u);int p[35];ncc_dev_b15b_model_nodes(h,o,(int)j,w,p,(model_debug&&j==78)?model_debug:0,7);if(decoded)for(int a=0;a<7;a++)for(int b=0;b<5;b++)decoded[(j*7+a)*5+b]=p[(a)*5+(b)];int cc=-1,legal=ncc_dev_g15_cert(s_C,s_E,s_K,s_counts,s_rows,s_args,s_targets,s_mem,s_call,s_live,s_producer,O,*n,h,o,j,su,mu,prot,defs);if(legal>=0)ncc_ptx_atomic_add_u32(stats+1,1u);int requested=1;for(int a=0;a<4;a++)if(p[(a)*5+(0)]!=1)requested=0;for(int a=4;a<7;a++)if(p[(a)*5+(0)]!=0)requested=0;if(p[(4)*5+(1)]!=3||p[(5)*5+(4)]!=4||p[(5)*5+(1)]!=0||p[(6)*5+(1)]!=0)requested=0;if(requested){ncc_ptx_atomic_add_u32(stats+2,1u);cc=h[16*(j+p[(5)*5+(4)]-1)+13];if(cc==legal){take[j]=cc;ncc_ptx_atomic_add_u32(stats+3,1u);}}}
}

__global__ void ncc_native_g15b_imm_infer(long long s_C,long long s_E,long long s_K,const long long* s_counts,const long long* s_rows,const long long* s_args,const long long* s_targets,const long long* s_mem,const long long* s_call,const unsigned char* s_live,const unsigned* s_producer,long long O,const long long*n,const unsigned*status,const long long*guard,const long long*h,const long long*o,const float*w,const unsigned*prot,int*take,long long*idef,long long*ival,unsigned*stats){if(threadIdx.x)return;
 long long j=(long long)blockIdx.x;int t=threadIdx.x;if(t)return;int broad=j<*n&&(h[16*j]==50||h[16*j]==63);if(broad)ncc_ptx_atomic_add_u32(stats,1u);if(*status||*s_producer||s_counts[0]<0||s_counts[0]>s_C||*n<0||*n>O||j>=*n)return;
 const long long*hh=h+16*j,*oo=o+14*j;long long C=s_C,v=oo[3],q=v<0?0:v>=C?C-1:v,wid=hh[1],want=wid==32?50:63;long long di=O,val=0;int defs=0;
 if((wid!=32&&wid!=64)||hh[0]!=want||hh[11]!=-1||hh[14]!=0||hh[15]!=4294967296LL||oo[0]!=1||oo[2]!=1||oo[4]||oo[6]||oo[8]||oo[10]||oo[12]||v<0||v>=C||!s_live[q])return;
 const long long*sr=s_rows+7*q;val=sr[5];if(sr[0]!=3||ncc_dev_g15_width(sr[1])!=(int)wid||sr[3]!=hh[5]||(wid==64&&(val<-2147483648LL||val>2147483647LL)))return;
 for(long long i=0;i<*n;i++)if(h[16*i+11]==q){if(!defs)di=i;defs++;}if(defs!=1||di>=j)return;
 const long long*dh=h+16*di,*do_=o+14*di;if(dh[2]!=v||dh[11]!=v||dh[0]!=(wid==32?47:60)||dh[1]!=wid||dh[4]!=hh[4]||dh[5]!=hh[5]||dh[14]!=0||dh[15]!=0||do_[0]!=1||do_[1]!=v||do_[2]!=4||do_[3]!=val)return;
 for(int k=2;k<7;k++)if(do_[2*k]!=0)return;
 int use=0,sa=0;for(long long i=0;i<*n;i++){const long long*ih=h+16*i,*io=o+14*i;for(int k=0;k<7;k++)if(io[2*k]==1&&io[2*k+1]==q&&!(k==0&&ih[11]==q&&ih[11]>=0))use++;}
 for(long long i=0;i<s_counts[0];i++)if(s_live[i])for(int k=0;k<32;k++)if(s_args[32*i+k]==q)sa++;if(use!=1||sa!=1||prot[q])return;
 long long ih[32];long long io[28];for(int k=0;k<16;k++)ih[k]=dh[k],ih[16+k]=hh[k];for(int k=0;k<14;k++)io[k]=do_[k],io[14+k]=oo[k];int p[35];ncc_dev_b15b_model_nodes(ih,io,0,w,p,0,2);
 int req=0,ok=1;for(int a=0;a<2;a++)for(int b=0;b<5;b++)if(p[(a)*5+(b)])req=1;ok&=p[(0)*5+(0)]==1&&p[(0)*5+(1)]==0&&p[(0)*5+(2)]==0&&p[(0)*5+(3)]==0&&p[(0)*5+(4)]==0;ok&=p[(1)*5+(0)]==0&&p[(1)*5+(1)]==0&&p[(1)*5+(2)]==1&&p[(1)*5+(3)]>0&&p[(1)*5+(4)]==0;if(!req)return;if(!ok){ncc_ptx_atomic_add_u32(stats+2,1u);return;}
 long long proposed=p[(1)*5+(3)]==1?do_[3]:p[(1)*5+(3)]==2?oo[3]:(-9223372036854775807LL-1);if(proposed!=val||hh[0]+p[(1)*5+(2)]!=hh[0]+1)return;ncc_ptx_atomic_add_u32(stats+1,1u);take[j]=1;idef[j]=di;ival[j]=val;ncc_ptx_atomic_add_u32(stats+3,1u);
}
