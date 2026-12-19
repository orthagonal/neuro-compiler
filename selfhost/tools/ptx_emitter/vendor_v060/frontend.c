/* Frozen A19/A22 inference. Checked outer dimensions, per-unit scratch buffers.
   The input is token IDs and raw delimiter codes, not C source text. */
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "math_subset.h"
#include "tensor.h"
#ifdef NCC_ACCEL
#include "accel.h"
#include "live_search.h"
#include "live_chunk.h"
#endif
#include "assets/weights.h"
#define LIMIT 4096
#define W(name) (weights+W_##name)
static float gelu_lut[8193];
static int gelu_mode=-1;
static int lut_enabled(void){
    if(gelu_mode>=0)return gelu_mode;
    const char *path=getenv("NCC_LUT_GELU_TABLE");if(!path||!*path)return gelu_mode=0;
    FILE *f=fopen(path,"rb");if(!f||fread(gelu_lut,sizeof(float),8193,f)!=8193||fgetc(f)!=EOF||ferror(f)){fprintf(stderr,"invalid GELU LUT asset\n");exit(70);}
    fclose(f);return gelu_mode=1;
}
static float lut_value(float x){if(x!=x)return x;if(x<=-8.f)return 0.f;if(x>=8.f)return x;float t=(x+8.f)*512.f;int i=(int)t;if(i>=8192)return gelu_lut[8192];float f=t-(float)i;return gelu_lut[i]+f*(gelu_lut[i+1]-gelu_lut[i]);}
static void gelu(float *x,int n) {
    if(lut_enabled()){for(int i=0;i<n;i++)x[i]=lut_value(x[i]);return;}
    for(int i=0;i<n;i++) x[i]=0.5f*x[i]*(1.0f+erff(x[i]*0.7071067811865475f));
}
static void norm(float *x,const float *w,const float *b,int rows,int d) {
    for(int r=0;r<rows;r++) {
        float *p=x+r*d; double m=0.0,v=0.0;
        for(int k=0;k<d;k++) m+=p[k]; m/=d;
        for(int k=0;k<d;k++){double a=p[k]-m;v+=a*a;} v/=d;
        double scale=1.0/sqrt(v+0.00001);
        for(int k=0;k<d;k++) p[k]=(float)((p[k]-m)*scale)*w[k]+b[k];
    }
}
static void mask_rows(float *x,const int64_t *ids,int n,int d) {
    for(int i=0;i<n;i++) if(!ids[i]) for(int j=0;j<d;j++) x[i*d+j]=0;
}
/* Features follow lexical_device.feature_flags on balanced input. */
int ncc_flags(const int64_t *raw,int n,int length,float *f) {
    if(n<2 || n>LIMIT || length<1 || length>=n) return -1;
    int *stack=malloc((size_t)n*sizeof(int));int *match=malloc((size_t)n*sizeof(int));
    if(!stack||!match){free(stack);free(match);return -2;}
    int sp=0,body=n,name=0,depth[3]={0,0,0};
    for(int i=0;i<n;i++) match[i]=-1;
    for(int i=0;i<length;i++){
        int64_t a=raw[i];if(a>3||a< -3)goto bad;
        if(a==1&&body==n)body=i;
        if(a>0)stack[sp++]=i;
        if(a<0){if(!sp||raw[stack[sp-1]]!=-a)goto bad;int j=stack[--sp];match[j]=i;match[i]=j;}
    }
    if(sp)goto bad;
    for(int i=1;i<body&&i<length;i++)if(raw[i]==2){name=i-1;break;}
    for(int i=0;i<n;i++){
        float *p=f+i*11;for(int j=0;j<11;j++)p[j]=0;
        if(i>=length)continue;
        for(int j=0;j<3;j++){int d=depth[j];if(d>16)d=16;p[j]=(float)d/8.0f;}
        p[3]=i<body;p[4]=i<name;p[5]=i>name&&i<body;p[6]=i==name;p[7]=i==body;
        if(match[i]>=0){int d=abs(match[i]-i);if(d>128)d=128;p[8]=(float)d/32.0f;p[9]=1;}
        p[10]=(float)i/(length>1?length-1:1);
        if(raw[i]>0)depth[raw[i]-1]++;if(raw[i]<0)depth[-raw[i]-1]--;
    }
    free(stack);free(match);return 0;
bad: free(stack);free(match);return -3;
}
/* TransformerEncoderLayer (post norm, ReLU, 4 heads, no dropout). */
static int transformer(float *x,int n,int d,int batch,const int64_t *mask,const float *qkvw,const float *qkvb,const float *ow,const float *ob,const float *f1w,const float *f1b,const float *f2w,const float *f2b,const float *n1w,const float *n1b,const float *n2w,const float *n2b){
    int rows=n*batch;
    float *qkv=malloc((size_t)rows*3*d*sizeof(float));float *a=malloc((size_t)rows*d*sizeof(float));float *z=malloc((size_t)rows*d*sizeof(float));float *ff=malloc((size_t)rows*2*d*sizeof(float));float *score=malloc((size_t)n*sizeof(float));
    if(!qkv||!a||!z||!ff||!score){free(qkv);free(a);free(z);free(ff);free(score);return -2;}
    ncc_linear(x,qkvw,qkvb,qkv,rows,d,3*d);int hd=d/4;float scale=1.0f/sqrtf((float)hd);
#ifdef NCC_ACCEL
    if(!(batch>1&&ncc_accel_attention_batch(qkv,mask,a,n,d,batch))){
#endif
    for(int q=0;q<batch;q++){
        const float *qk=qkv+(size_t)q*n*3*d;const int64_t *m=mask+(size_t)q*n;float *vout=a+(size_t)q*n*d;
#ifdef NCC_ACCEL
        if(ncc_accel_attention(qk,m,vout,n,d))continue;
#endif
        for(int i=0;i<n;i++)for(int h=0;h<4;h++){
            int off=h*hd;float peak=-3.402823466e38f;
            for(int j=0;j<n;j++){float v=0;for(int k=0;k<hd;k++)v+=qk[i*3*d+off+k]*qk[j*3*d+d+off+k];score[j]=m[j]?v*scale:-3.402823466e38f;if(score[j]>peak)peak=score[j];}
            float sum=0;for(int j=0;j<n;j++){score[j]=m[j]?expf(score[j]-peak):0;sum+=score[j];}
            for(int k=0;k<hd;k++){float v=0;for(int j=0;j<n;j++)v+=(score[j]/sum)*qk[j*3*d+2*d+off+k];vout[i*d+off+k]=v;}
        }
    }
#ifdef NCC_ACCEL
    }
#endif
    ncc_linear(a,ow,ob,z,rows,d,d);ncc_add(x,z,rows*d);norm(x,n1w,n1b,rows,d);
#ifdef NCC_ACCEL
    if(!ncc_accel_ff(x,f1w,f1b,f2w,f2b,z,rows,d)){
#endif
    ncc_linear(x,f1w,f1b,ff,rows,d,2*d);ncc_relu(ff,rows*2*d);ncc_linear(ff,f2w,f2b,z,rows,2*d,d);
#ifdef NCC_ACCEL
    }
#endif
    ncc_add(x,z,rows*d);norm(x,n2w,n2b,rows,d);free(qkv);free(a);free(z);free(ff);free(score);return 0;
}
#define TRANS(p,x,n,d,m) transformer(x,n,d,batch,m,W(p##_self_attn_in_proj_weight),W(p##_self_attn_in_proj_bias),W(p##_self_attn_out_proj_weight),W(p##_self_attn_out_proj_bias),W(p##_linear1_weight),W(p##_linear1_bias),W(p##_linear2_weight),W(p##_linear2_bias),W(p##_norm1_weight),W(p##_norm1_bias),W(p##_norm2_weight),W(p##_norm2_bias))
static void conv(float *h,float *z,const float *w,const float *b,const float *nw,const float *nb,const int64_t *ids,int n,int batch,int dilation){
#ifdef NCC_ACCEL
    if(!(batch>1&&ncc_accel_conv_batch(h,z,w,b,n,dilation,batch))){
#endif
    for(int q=0;q<batch;q++){
        float *hh=h+(size_t)q*n*64,*zz=z+(size_t)q*n*64;
#ifdef NCC_ACCEL
        if(ncc_accel_backend()){ncc_accel_conv(hh,zz,w,b,n,dilation);continue;}
#endif
        for(int i=0;i<n;i++)for(int j=0;j<64;j++){float v=b[j];for(int k=0;k<64;k++)for(int t=0;t<5;t++){int p=i+(t-2)*dilation;if(p>=0&&p<n)v+=hh[p*64+k]*w[(j*64+k)*5+t];}zz[i*64+j]=v;}
    }
#ifdef NCC_ACCEL
    }
#endif
    int rows=n*batch;gelu(z,rows*64);ncc_add(h,z,rows*64);norm(h,nw,nb,rows,64);
    for(int q=0;q<batch;q++)mask_rows(h+(size_t)q*n*64,ids+(size_t)q*(n+1),n,64);
}
#define CONV(i,d) conv(h,z,W(probe_base_old_conv_##i##_weight),W(probe_base_old_conv_##i##_bias),W(probe_base_old_norm_##i##_weight),W(probe_base_old_norm_##i##_bias),ids,n,batch,d)
static int encode_group(const float *weights,const int64_t *ids,const int64_t *raw,const int64_t *length,int batch,int t,float *out){
    if(t<2||t>LIMIT||batch<1||batch>32)return -1;
    for(int q=0;q<batch;q++){int len=(int)length[q];if(len<1||len>=t)return -1;for(int i=0;i<t;i++)if(ids[q*t+i]<0||ids[q*t+i]>=110||(i<len)!=(ids[q*t+i]!=0))return -1;}
    int n=t-1,rows=n*batch,total=t*batch,rc=-2;
    float *f=malloc((size_t)t*11*sizeof(float));float *ef=malloc((size_t)rows*43*sizeof(float));float *h=malloc((size_t)rows*64*sizeof(float));float *z=malloc((size_t)total*64*sizeof(float));float *cat=malloc((size_t)rows*107*sizeof(float));float *mid=malloc((size_t)rows*96*sizeof(float));float *boundary=malloc((size_t)total*128*sizeof(float));int64_t *mask=malloc((size_t)total*sizeof(int64_t));int64_t *base_mask=malloc((size_t)rows*sizeof(int64_t));
    if(!f||!ef||!h||!z||!cat||!mid||!boundary||!mask||!base_mask)goto done;
    for(int q=0;q<batch;q++){
        rc=ncc_flags(raw+(size_t)q*t,t,(int)length[q],f);if(rc)goto done;
        for(int i=0;i<n;i++){int j=q*n+i;int64_t id=ids[q*t+i];base_mask[j]=id;const float *e=id<57?W(probe_base_old_emb_weight)+id*32:W(probe_base_newemb_weight)+(id-57)*32;memcpy(ef+j*43,e,32*sizeof(float));memcpy(ef+j*43+32,f+i*11,11*sizeof(float));}
    }
    ncc_linear(ef,W(probe_base_old_inp_weight),W(probe_base_old_inp_bias),h,rows,43,64);mask_rows(h,base_mask,rows,64);
    CONV(0,1);CONV(1,2);CONV(2,4);
    for(int i=0;i<rows;i++){memcpy(cat+i*107,h+i*64,64*sizeof(float));memcpy(cat+i*107+64,ef+i*43,43*sizeof(float));}
    ncc_linear(cat,W(probe_base_adapter_0_weight),W(probe_base_adapter_0_bias),mid,rows,107,96);gelu(mid,rows*96);ncc_linear(mid,W(probe_base_adapter_2_weight),W(probe_base_adapter_2_bias),z,rows,96,64);ncc_add(h,z,rows*64);
    rc=TRANS(probe_base_ctx,h,n,64,base_mask);if(rc)goto done;mask_rows(h,base_mask,rows,64);
    for(int q=0;q<batch;q++){
        float *zz=z+(size_t)q*t*64,*hh=h+(size_t)q*n*64;int len=(int)length[q];
        for(int j=0;j<64;j++){float sum=0;for(int i=0;i<n;i++)sum+=hh[i*64+j];zz[j]=sum/len+W(probe_lane)[j];}
        memcpy(zz+64,hh,(size_t)n*64*sizeof(float));mask[q*t]=1;for(int i=0;i<n;i++)mask[q*t+i+1]=ids[q*t+i];
    }
    rc=TRANS(probe_ctx,z,t,64,mask);if(rc)goto done;mask_rows(z,mask,total,64);
    for(int q=0;q<batch;q++)for(int i=0;i<t;i++)for(int j=0;j<64;j++){
        int r=q*t+i;boundary[r*128+j]=i>0?z[r*64+j]:0;boundary[r*128+64+j]=i+1<t?z[(r+1)*64+j]:0;
    }
    ncc_linear(boundary,W(boundary_bound_weight),W(boundary_bound_bias),out,total,128,96);
    for(int i=0;i<t;i++)for(int j=0;j<48;j++){float a=i*expf(-(float)(j*2)*9.21f/96),sn=sinf(a),cs=cosf(a);for(int q=0;q<batch;q++){out[(q*t+i)*96+j*2]+=sn;out[(q*t+i)*96+j*2+1]+=cs;}}
    for(int q=0;q<batch;q++)for(int i=0;i<t;i++)mask[q*t+i]=i<=length[q];
    rc=TRANS(boundary_ctx,out,t,96,mask);
 done:free(f);free(ef);free(h);free(z);free(cat);free(mid);free(boundary);free(mask);free(base_mask);return rc;
}
int ncc_encode(const float *weights,const int64_t *ids,const int64_t *raw,const int64_t *length,int b,int t,float *out){
    if(!weights||!ids||!raw||!length||!out||b<1||b>1024||t<2||t>LIMIT)return -1;
    for(int i=0;i<b;i++)if(length[i]<1||length[i]>=t)return -1;
    if(b>1&&b<=32&&getenv("NCC_BATCH_ENCODE"))return encode_group(weights,ids,raw,length,b,t,out);
    for(int i=0;i<b;i++){int rc=encode_group(weights,ids+i*t,raw+i*t,length+i,1,t,out+i*t*96);if(rc)return rc;}return 0;
}
int ncc_transition(const float *weights,const float *features,const int64_t *ctx,int rows,float *out){
    if(!weights||!features||!ctx||!out||rows<1||rows>65536)return -1;
#ifdef NCC_ACCEL
    if(ncc_accel_backend()&&(rows>1||getenv("NCC_GPU_GELU"))){
        float *x=malloc((size_t)rows*176*sizeof(float)),*h=malloc((size_t)rows*128*sizeof(float));
        if(!x||!h){free(x);free(h);return -2;}
        for(int i=0;i<rows;i++){
            float *v=x+i*176;memcpy(v,features+i*96,96*sizeof(float));
            for(int j=0;j<3;j++){int64_t a=ctx[i*4+j];if(a<0||a>=NCC_CLASSES+112){free(x);free(h);return -1;}memcpy(v+96+j*24,W(transition_sym_weight)+a*24,24*sizeof(float));}
            int64_t d=ctx[i*4+3];if(d<0){free(x);free(h);return -1;}if(d>127)d=127;memcpy(v+168,W(transition_dep_weight)+d*8,8*sizeof(float));
        }
        if(lut_enabled()&&ncc_accel_lut_pair(x,W(transition_net_0_weight),W(transition_net_0_bias),W(transition_net_2_weight),W(transition_net_2_bias),gelu_lut,out,rows,176,128,NCC_CLASSES)){free(x);free(h);return 0;}
        if(!lut_enabled()&&ncc_accel_transition_pair(x,W(transition_net_0_weight),W(transition_net_0_bias),W(transition_net_2_weight),W(transition_net_2_bias),out,rows,176,128,NCC_CLASSES)){free(x);free(h);return 0;}
        ncc_linear(x,W(transition_net_0_weight),W(transition_net_0_bias),h,rows,176,128);gelu(h,rows*128);
        ncc_linear(h,W(transition_net_2_weight),W(transition_net_2_bias),out,rows,128,NCC_CLASSES);free(x);free(h);return 0;
    }
#endif
    for(int i=0;i<rows;i++){
        float x[176],h[128];memcpy(x,features+i*96,96*sizeof(float));
        for(int j=0;j<3;j++){int64_t a=ctx[i*4+j];if(a<0||a>=NCC_CLASSES+112)return -1;memcpy(x+96+j*24,W(transition_sym_weight)+a*24,24*sizeof(float));}
        int64_t d=ctx[i*4+3];if(d<0)return -1;if(d>127)d=127;memcpy(x+168,W(transition_dep_weight)+d*8,8*sizeof(float));
        ncc_linear(x,W(transition_net_0_weight),W(transition_net_0_bias),h,1,176,128);gelu(h,128);ncc_linear(h,W(transition_net_2_weight),W(transition_net_2_bias),out+i*NCC_CLASSES,1,128,NCC_CLASSES);
    }return 0;
}

#ifdef NCC_ACCEL
int ncc_front_batch_first(const float *weights,const unsigned char *grammar,NccFirstInput *in,int n,int cap){
    if(!lut_enabled()||!getenv("NCC_DETERMINISTIC_NORM"))return 1;
    return ncc_live_batch_first(grammar,W(transition_sym_weight),gelu_lut,in,n,cap);
}
int ncc_front_live_neural_begin(const float *weights,const float *features,int len){
    if(!lut_enabled()||!getenv("NCC_DETERMINISTIC_NORM"))return 1;
    return ncc_live_neural_begin(W(transition_sym_weight),features,gelu_lut,len);
}
#endif
