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

__global__ void ncc_native_b15b_probe(const long long*h,const long long*o,
int j,const float*w,int*pred,float*dbg,int nodes){
 if(threadIdx.x==0&&blockIdx.x==0)ncc_dev_b15b_model_nodes(h,o,j,w,pred,dbg,nodes);
}
