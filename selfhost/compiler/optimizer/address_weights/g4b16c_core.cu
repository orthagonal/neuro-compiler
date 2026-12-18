#include <cuda_runtime.h>
#include <math.h>
#include <limits.h>
#include "g4b16c_weights.h"

using I = long long;
static constexpr int N=16,D=64,S=8;
static __device__ float gelu(float x){return .5f*x*(1.0f+erff(x*0.7071067811865475f));}
static __device__ float dense(const float*w,const float*b,const float*x,int in,int out,int j){float z=b[j];for(int k=0;k<in;k++)z+=w[j*in+k]*x[k];return z;}
static __device__ int argmax(const float*x,int n){int k=0;for(int j=1;j<n;j++)if(x[j]>x[k])k=j;return k;}
static __device__ float lit(int i){const float a[]={0,1,2,3,4,8,12,16,24,32,64,-1};return a[i];}
static __device__ float lgabs(I v){float x=fabsf((float)v)+1.0f;return log2f(x)/16.0f;}

static __device__ bool model(const I*c,const float*w,int out[S][7]){
    const bool ld=c[1]!=0, gep=c[2]!=0;const int width=(int)c[3];const I disp=c[8],scale=c[9],aval=gep?scale:disp;
    float x[N][9]={0},z[N][D],kp[N][D],vp[N][D],qp[S][D],att[D],v[D],hid[96],logit[97];
    int addr=1+(int)gep,val=addr+1,outn=val+(int)!ld;int op[N]={1,0,0,0,0};op[addr]=gep?12:13;op[outn]=ld?14:15;
    x[0][0]=1;x[0][1]=1;
    x[1][0]=gep?1:13;x[1][1]=1;x[1][4]=gep?1:0;
    x[addr][0]=(float)op[addr];x[addr][1]=1;x[addr][3]=(float)addr;x[addr][5]=aval==0;x[addr][6]=aval<0;x[addr][7]=lgabs(aval);x[addr][8]=(aval>=-128&&aval<=128)?(float)aval/128.0f:0;
    x[val][0]=1;x[val][1]=width==64;x[val][4]=(float)addr;
    x[outn][0]=(float)op[outn];x[outn][1]=width==64;x[outn][2]=1;x[outn][3]=(float)(1+(!ld));
    bool mask[N]={};for(int i=0;i<=outn;i++)mask[i]=true;
    for(int i=0;i<N;i++)for(int k=0;k<D;k++){
        float in[32];int oi=(int)x[i][0];for(int j=0;j<16;j++)in[j]=w[G4B16C_OP_WEIGHT+16*oi+j];for(int j=0;j<8;j++)in[16+j]=w[G4B16C_POS_WEIGHT+8*i+j];for(int j=0;j<8;j++)in[24+j]=x[i][j+1];
        z[i][k]=mask[i]?dense(w+G4B16C_ENC_WEIGHT,w+G4B16C_ENC_BIAS,in,32,D,k):0;
    }
    for(int layer=0;layer<3;layer++){
        float nz[N][D];int mw[]={G4B16C_MSG0_WEIGHT,G4B16C_MSG1_WEIGHT,G4B16C_MSG2_WEIGHT};int mb[]={G4B16C_MSG0_BIAS,G4B16C_MSG1_BIAS,G4B16C_MSG2_BIAS};int uw[]={G4B16C_UP0_WEIGHT,G4B16C_UP1_WEIGHT,G4B16C_UP2_WEIGHT};int ub[]={G4B16C_UP0_BIAS,G4B16C_UP1_BIAS,G4B16C_UP2_BIAS};int gg[]={G4B16C_UP0_GAMMA,G4B16C_UP1_GAMMA,G4B16C_UP2_GAMMA};int bb[]={G4B16C_UP0_BETA,G4B16C_UP1_BETA,G4B16C_UP2_BETA};
        for(int i=0;i<N;i++){float msg[D]={0};if(mask[i])for(int j=0;j<N;j++){float e0=0,e1=0;bool edge=false;if(i==addr&&j==0){edge=true;e0=1;}if(i==addr&&j==1&&gep){edge=true;e1=1;}if(i==outn&&j==addr){edge=true;e0=1;}if(i==outn&&j==val&&!ld){edge=true;e1=1;}if(!edge)continue;float in[66];for(int k=0;k<D;k++)in[k]=z[j][k];in[64]=e0;in[65]=e1;for(int k=0;k<D;k++)msg[k]+=gelu(dense(w+mw[layer],w+mb[layer],in,66,D,k));}
            float in2[128],u[D];
            for(int k=0;k<D;k++){in2[k]=z[i][k];in2[D+k]=msg[k];}
            for(int k=0;k<D;k++)u[k]=gelu(dense(w+uw[layer],w+ub[layer],in2,128,D,k));
            float mean=0,var=0;for(int k=0;k<D;k++)mean+=u[k];mean/=D;for(int k=0;k<D;k++){float d=u[k]-mean;var+=d*d;}float inv=rsqrtf(var/D+1e-5f);for(int k=0;k<D;k++)nz[i][k]=mask[i]?((u[k]-mean)*inv*w[gg[layer]+k]+w[bb[layer]+k]):0;
        }for(int i=0;i<N;i++)for(int k=0;k<D;k++)z[i][k]=nz[i][k];
    }
    float pooled[D]={0};int active=outn+1;for(int i=0;i<active;i++)for(int k=0;k<D;k++)pooled[k]+=z[i][k]/active;
    for(int s=0;s<S;s++)for(int k=0;k<D;k++)qp[s][k]=w[G4B16C_SLOTS+s*D+k]+pooled[k];
    for(int i=0;i<N;i++)for(int k=0;k<D;k++){kp[i][k]=dense(w+G4B16C_ATT_IN_WEIGHT+64*D,w+G4B16C_ATT_IN_BIAS+64,z[i],D,D,k);vp[i][k]=dense(w+G4B16C_ATT_IN_WEIGHT+128*D,w+G4B16C_ATT_IN_BIAS+128,z[i],D,D,k);}
    for(int s=0;s<S;s++){float qproj[D];for(int k=0;k<D;k++)qproj[k]=dense(w+G4B16C_ATT_IN_WEIGHT,w+G4B16C_ATT_IN_BIAS,qp[s],D,D,k);for(int k=0;k<D;k++)att[k]=0;for(int h=0;h<4;h++){float score[N],mx=-1e30f,den=0;for(int i=0;i<active;i++){float t=0;for(int k=0;k<16;k++)t+=qproj[h*16+k]*kp[i][h*16+k];score[i]=t*.25f;mx=fmaxf(mx,score[i]);}for(int i=0;i<active;i++){score[i]=expf(score[i]-mx);den+=score[i];}for(int k=0;k<16;k++)for(int i=0;i<active;i++)att[h*16+k]+=score[i]/den*vp[i][h*16+k];}for(int k=0;k<D;k++)v[k]=dense(w+G4B16C_ATT_OUT_WEIGHT,w+G4B16C_ATT_OUT_BIAS,att,D,D,k);float outin[128];for(int k=0;k<D;k++){outin[k]=qp[s][k];outin[D+k]=v[k];}for(int k=0;k<96;k++)hid[k]=gelu(dense(w+G4B16C_OUT0_WEIGHT,w+G4B16C_OUT0_BIAS,outin,128,96,k));for(int k=0;k<97;k++)logit[k]=dense(w+G4B16C_OUT2_WEIGHT,w+G4B16C_OUT2_BIAS,hid,96,97,k);int at=0;for(int h=0;h<7;h++){int n=(h==0?16:(h==1?15:(h==2?4:(h==5?4:(h==6?28:15)))));out[s][h]=argmax(logit+at,n);at+=n;}}
    return true;
}

__global__ static void ncc_g4b16c_kernel(I O,const I*q,const float*w,I*choice,unsigned*drop){I j=(I)blockIdx.x;if(j>=O||!q[11*j])return;int pred[S][7];model(q+11*j,w,pred);I ld=q[11*j+1],gep=q[11*j+2],width=q[11*j+3],disp=q[11*j+8],scale=q[11*j+9];int op=ld?14:15,rd=ld?(width==64?1:8):(width==64?3:10);if(pred[0][0]!=op||pred[0][1]!=rd||pred[0][2]!=3||pred[1][0]!=1||pred[1][1]||pred[1][2]||pred[1][3]||pred[1][4]||pred[1][5]||pred[1][6])return;for(int s=2;s<S;s++)if(pred[s][0]!=0)return;int base=pred[0][3],idx=pred[0][4],sc=pred[0][5],imm=pred[0][6];if(gep){if(!((base==2&&idx==3)||(base==3&&idx==2&&sc==0))||(1LL<<sc)!=scale||imm!=0)return;}else{if(base!=2||idx!=0)return;int val=imm<12?(int)lit(imm):imm==13?disp:INT_MIN;if(val!=disp)return;}I *z=choice+5*j;z[0]=1;z[1]=q[11*j+6];z[2]=q[11*j+7];z[3]=1LL<<sc;z[4]=gep?0:disp;atomicOr(drop+q[11*j+5],1u);}
extern "C" int ncc_g4b16c_select_cuda(long long rows,const void *queries,const void *weights,void *choice,void *drop){if(rows<1||rows>4000000||!queries||!weights||!choice||!drop)return 1;ncc_g4b16c_kernel<<<(unsigned)rows,1>>>((I)rows,(const I*)queries,(const float*)weights,(I*)choice,(unsigned*)drop);int e=(int)cudaGetLastError();if(e)return e;return (int)cudaDeviceSynchronize();}
__global__ static void ncc_g4b16c_keep_kernel(I rows,const I *count,const unsigned *drop,I *keep){I j=(I)blockIdx.x*(I)blockDim.x+(I)threadIdx.x;if(j<rows)keep[j]=(j<count[0]&&!drop[j])?1:0;}
extern "C" int ncc_g4b16c_keep_cuda(long long rows,const void *count,const void *drop,void *keep){if(rows<1||rows>4000000||!count||!drop||!keep)return 1;unsigned blocks=(unsigned)((rows+255)/256);ncc_g4b16c_keep_kernel<<<blocks,256>>>((I)rows,(const I*)count,(const unsigned*)drop,(I*)keep);int e=(int)cudaGetLastError();if(e)return e;return (int)cudaDeviceSynchronize();}
