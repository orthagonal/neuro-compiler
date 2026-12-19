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

__global__ void ncc_native_g15_infer(long long s_C,long long s_E,long long s_K,const long long* s_counts,const long long* s_rows,const long long* s_args,const long long* s_targets,const long long* s_mem,const long long* s_call,const unsigned char* s_live,const unsigned* s_producer,
long long O,const long long*n,const unsigned*status,const long long*h,const long long*o,
const float*w,const unsigned*su,const unsigned*mu,const unsigned*prot,const unsigned*defs,
int*take,unsigned*stats){
 long long j=blockIdx.x;
 if(threadIdx.x)return;
 take[j]=-1;
 if(*status||*s_producer||s_counts[0]<0||s_counts[0]>s_C||*n<0||*n>O||j+6>=*n||h[16*j]!=47)return;
 ncc_ptx_atomic_add_u32(stats,1u);
 float in[238],local[168],hidden[48],logit[80];long long cat[6];unsigned char links[5];
 for(int p=0;p<238;p++){ncc_dev_g15_features(h,o,j,p/34,cat,links);in[p]=ncc_dev_g15_input(w,cat,links,p%34);}
 for(int p=0;p<168;p++)local[p]=ncc_dev_g15_gelu(ncc_dev_g15_dense(w+2070,w+2886,in+(p/24)*34,34,p%24));
 for(int t=0;t<48;t++)hidden[t]=ncc_dev_g15_gelu(ncc_dev_g15_dense(w+2910,w+10974,local,168,t));
 for(int t=0;t<80;t++)logit[t]=t<17?ncc_dev_g15_dense(w+11022,w+11838,hidden,48,t):ncc_dev_g15_dense(w+11855,w+14879,hidden,48,t-17);
 int legal=ncc_dev_g15_cert(s_C,s_E,s_K,s_counts,s_rows,s_args,s_targets,s_mem,s_call,s_live,s_producer,O,*n,h,o,j,su,mu,prot,defs);
 if(legal>=0)ncc_ptx_atomic_add_u32(stats+1,1u);
 int finite=1;
 for(int k=0;k<80;k++)if((ncc_ptx_as_u32(logit[k])&0x7f800000u)==0x7f800000u)finite=0;
 int cls=0;for(int k=1;k<17;k++)if(logit[k]>logit[cls])cls=k;
 int expected[7];expected[0]=0;expected[1]=0;expected[2]=0;expected[3]=0;expected[4]=4;expected[5]=1;expected[6]=1;
 int ok=finite&&cls>0;
 for(int k=0;k<7;k++){int best=0;for(int t=1;t<9;t++)if(logit[17+9*k+t]>logit[17+9*k+best])best=t;if(best!=expected[k])ok=0;}
 if(ok){ncc_ptx_atomic_add_u32(stats+2,1u);if(cls-1==legal){take[j]=cls-1;ncc_ptx_atomic_add_u32(stats+3,1u);}}
}
