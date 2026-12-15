#include "inference.h"
#ifdef NL_FREESTANDING_MATH
#include "../standalone/freestanding_math.h"
#else
#include <math.h>
#endif
#define W 64
#define N 24
static float silu(float x){return x/(1.0f+expf(-x));}
static void linear(const float *x,size_t in,float *y,size_t out,const float *p){
    for(size_t i=0;i<out;i++){float v=p[in*out+i];for(size_t j=0;j<in;j++)v+=p[i*in+j]*x[j];y[i]=v;}
}
static int finite_array(const float *p,size_t count){for(size_t i=0;i<count;i++)if(!isfinite(p[i]))return 0;return 1;}
int nl_runtime_predict(const float *x,size_t b,const float *p,size_t count,float *out){
    if(count!=7589||!p||b>PTRDIFF_MAX/sizeof(float)/50||(b&&(!x||!out))||!finite_array(p,count))return -1;
    for(size_t j=0;j<50;j++)if(p[50+j]<=0)return -1;
    for(size_t i=0;i<b;i++){
        float z[50],h[W],q[W];
        for(size_t j=0;j<50;j++){float v=(x[i*50+j]-p[j])/p[50+j];if(!isfinite(v))return -1;z[j]=v<-10?-10:v>10?10:v;}
        linear(z,50,h,W,p+100);for(size_t j=0;j<W;j++)h[j]=silu(h[j]);
        linear(h,W,q,W,p+100+64*51);for(size_t j=0;j<W;j++)q[j]=silu(q[j]);
        linear(q,W,out+i,1,p+100+64*51+64*65);
        if(!isfinite(out[i]))return -1;
    }return 0;
}
int nl_graph_logits(const int64_t *sizes,const int64_t *edges,const float *weights,size_t n,size_t k,size_t m,size_t w,const float *p,size_t count,float *start,float *pair){
    if((w!=48&&w!=64)||n==0||n>m||m>N||k>PTRDIFF_MAX/16||!sizes||!p||!start||!pair||(k&&(!edges||!weights)))return -1;
    size_t layer=w*(w+2)+w*(w+1)+w*(2*w+1)+2*w;
    size_t expected=4*w+3*layer+2*(w+1)+2*w*(w+1)+1;
    if(count!=expected||!finite_array(p,count))return -1;
    float h[N][W]={{0}},agg[N][W],query[N][W],key[N][W],aff[N][N]={{0}},deg[N]={0},degree[N]={0},bias[N];
    float den=0;
    for(size_t j=0;j<k;j++){
        if(edges[2*j]<0||edges[2*j+1]<0||(uint64_t)edges[2*j]>=n||(uint64_t)edges[2*j+1]>=n||!isfinite(weights[j])||weights[j]<0)return -1;
        den+=weights[j];
    }
    if(!isfinite(den))return -1;
    if(k)den/=(float)k;
    if(den<1e-6f)den=1e-6f;
    for(size_t direction=0;direction<2;direction++)for(size_t j=0;j<k;j++){
        size_t a=(size_t)edges[2*j+direction],b=(size_t)edges[2*j+1-direction];float v=weights[j]/den;
        deg[b]+=v;degree[b]+=1;aff[a][b]+=v;
    }
    for(size_t i=0;i<n;i++){if(sizes[i]<0)return -1;float x[3]={(float)sizes[i]/512.0f,log1pf(deg[i]),log1pf(degree[i])};linear(x,3,h[i],w,p);}
    const float *q=p+4*w;
    for(size_t l=0;l<3;l++){
        const float *msg2=q+w*(w+2),*up=msg2+w*(w+1),*ln=up+w*(2*w+1);
        for(size_t i=0;i<n;i++)for(size_t j=0;j<w;j++)agg[i][j]=0;
        for(size_t direction=0;direction<2;direction++)for(size_t j=0;j<k;j++){
            size_t a=(size_t)edges[2*j+direction],b=(size_t)edges[2*j+1-direction];float v=weights[j]/den;
            float x[W+1],z[W],y[W];for(size_t t=0;t<w;t++)x[t]=h[a][t];x[w]=log1pf(v);
            linear(x,w+1,z,w,q);for(size_t t=0;t<w;t++)z[t]=silu(z[t]);linear(z,w,y,w,msg2);
            for(size_t t=0;t<w;t++)agg[b][t]+=y[t]*v;
        }
        for(size_t i=0;i<n;i++){
            float x[2*W],z[W],mean=0,var=0;float d=deg[i]>1?deg[i]:1;
            for(size_t j=0;j<w;j++){x[j]=h[i][j];x[w+j]=agg[i][j]/d;}
            linear(x,2*w,z,w,up);for(size_t j=0;j<w;j++){z[j]=silu(z[j]);mean+=z[j];}mean/=(float)w;
            for(size_t j=0;j<w;j++){float v=z[j]-mean;var+=v*v;}var/=(float)w;
            float inv=1/sqrtf(var+1e-5f);
            for(size_t j=0;j<w;j++)h[i][j]+=(z[j]-mean)*inv*ln[j]+ln[w+j];
        }q+=layer;
    }
    const float *qp=q+w+1,*kp=qp+w*(w+1),*bp=kp+w*(w+1);float edge_scale=bp[w+1];
    for(size_t i=0;i<m;i++){linear(h[i],w,start+i,1,q);linear(h[i],w,query[i],w,qp);linear(h[i],w,key[i],w,kp);linear(h[i],w,bias+i,1,bp);}
    for(size_t i=0;i<m;i++)for(size_t j=0;j<m;j++){
        float v=0;for(size_t t=0;t<w;t++)v+=query[i][t]*key[j][t];pair[i*m+j]=v/sqrtf((float)w)+bias[j]+edge_scale*log1pf(aff[i][j]);
    }
    return finite_array(start,m)&&finite_array(pair,m*m)?0:-1;
}
