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

__global__ void ncc_native_g15_probe(const long long*h,const long long*o,
const float*w,int j,float*logit){
 if(threadIdx.x||blockIdx.x)return;
 float in[238],local[168],hidden[48];long long cat[6];unsigned char links[5];
 for(int p=0;p<238;p++){
  ncc_dev_g15_features(h,o,j,p/34,cat,links);
  in[p]=ncc_dev_g15_input(w,cat,links,p%34);
 }
 for(int p=0;p<168;p++)
  local[p]=ncc_dev_g15_gelu(ncc_dev_g15_dense(w+2070,w+2886,in+(p/24)*34,34,p%24));
 for(int t=0;t<48;t++)
  hidden[t]=ncc_dev_g15_gelu(ncc_dev_g15_dense(w+2910,w+10974,local,168,t));
 for(int t=0;t<80;t++)
  logit[t]=t<17?ncc_dev_g15_dense(w+11022,w+11838,hidden,48,t):
   ncc_dev_g15_dense(w+11855,w+14879,hidden,48,t-17);
}
