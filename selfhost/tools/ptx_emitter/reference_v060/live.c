float ncc_ptx_as_f32(unsigned x);
unsigned ncc_ptx_as_u32(float x);
int ncc_ptx_atomic_or_i32(int *p,int v);
void ncc_ptx_barrier(void);
unsigned ncc_ptx_ctaid_x(void);
unsigned ncc_ptx_ctz64(unsigned long long x);
unsigned ncc_ptx_ntid_x(void);
int *ncc_ptx_shared_i32(unsigned count);
unsigned ncc_ptx_tid_x(void);
float ncc_dev_lut_gelu(float x,const float *table){if(x<=-8.f)return 0.f;if(x>=8.f)return x;float t=(x+8.f)*512.f;int i=(int)t;if(i>=8192)return table[8192];float f=t-(float)i;return table[i]+f*(table[i+1]-table[i]);}
void ncc_p16_gelu(const float *x,const float *table,float *out,int n){unsigned i=ncc_ptx_ctaid_x()*ncc_ptx_ntid_x()+ncc_ptx_tid_x();if(i<(unsigned)n)out[i]=ncc_dev_lut_gelu(x[i],table);}
void ncc_live_linear_lut(const float*x,const float*w,const float*b,const float*t,float*y,int r,int ni,int no){
    unsigned i=ncc_ptx_ctaid_x()*ncc_ptx_ntid_x()+ncc_ptx_tid_x();if(i>=(unsigned)r*no)return;
    int a=i/no,j=i%no;float v=b[j];for(int k=0;k<ni;k++)v+=x[a*ni+k]*w[j*ni+k];y[i]=v!=v?v:ncc_dev_lut_gelu(v,t);
}
float ncc_dev_live_from_bits(unsigned u){
    return ncc_ptx_as_f32(u);

}
unsigned ncc_dev_live_bits(float x){
    return ncc_ptx_as_u32(x);

}
float ncc_dev_live_exp_neg(float x){
    if(x < -80.f)return 0.f;
    int k=(int)(x*1.4426950408889634f-0.5f);
    float r=(x-(float)k*0.693145751953125f)-(float)k*0.000001428606765330187f;
    float p=1.f/5040.f;p=1.f/720.f+r*p;p=1.f/120.f+r*p;p=1.f/24.f+r*p;p=1.f/6.f+r*p;p=0.5f+r*p;p=1.f+r*p;p=1.f+r*p;
    return p*ncc_dev_live_from_bits((unsigned)(k+127)<<23);
}
float ncc_dev_live_log_sum(float x){
    unsigned u=ncc_dev_live_bits(x);int k=(int)((u>>23)&255)-127;
    float m=ncc_dev_live_from_bits((u&0x7fffffU)|0x3f800000U),t=(m-1.f)/(m+1.f),q=t*t;
    float p=1.f/15.f;p=1.f/13.f+q*p;p=1.f/11.f+q*p;p=1.f/9.f+q*p;p=1.f/7.f+q*p;p=1.f/5.f+q*p;p=1.f/3.f+q*p;p=1.f+q*p;
    return (float)k*0.6931471805599453f+2.f*t*p;
}
int ncc_dev_live_norm_row(float *z,int n){
    float mx=z[0];for(int i=0;i<n;i++){if(!(z[i]<=3.402823466e38f&&z[i]>=-3.402823466e38f))return 1;if(z[i]>mx)mx=z[i];}
    float sum=0.f;for(int i=0;i<n;i++)sum+=ncc_dev_live_exp_neg(z[i]-mx);
    float l=ncc_dev_live_log_sum(sum);for(int i=0;i<n;i++)z[i]=(z[i]-mx)-l;return 0;
}
void ncc_live_normalize(float *z,int *active,int live){
    unsigned j=ncc_ptx_ctaid_x()*ncc_ptx_ntid_x()+ncc_ptx_tid_x();if(j>=(unsigned)live||!active[j])return;
    if(ncc_dev_live_norm_row(z+j*186,186))active[j]=-1;
}
void ncc_live_traceback(const int *history,long long *trace,int *status,int step,int parent,int width,int len){
    if(ncc_ptx_ctaid_x()||ncc_ptx_tid_x())return;
    *status=0;
    for(int i=step-1;i>=0;i--){
        if(parent<0||parent>=width){*status=1;return;}
        const int *e=history+(i*width+parent)*3;
        if(e[1]<0||e[1]>=478||e[2]<0||e[2]>len){*status=1;return;}
        trace[i]=e[1];trace[step+i]=e[2];parent=e[0];
    }
    if(parent!=0)*status=1;
}
unsigned ncc_dev_tr_slot(const int *key){unsigned h=(unsigned)key[0];for(int i=1;i<5;i++)h=h*16777619u+(unsigned)key[i];return h&(8192-1);}
void ncc_live_neural_publish(const int *keys,int *cache_keys,float *cache_z,const float *z,const int *active,const int *miss,int live){
    int j=(int)ncc_ptx_ctaid_x(),lane=(int)ncc_ptx_tid_x();if(j>=live||active[j]<=0||!miss[j])return;
    const int *key=keys+j*5;unsigned slot=ncc_dev_tr_slot(key);
    for(int k=j+1;k<live;k++)if(active[k]>0&&miss[k]&&ncc_dev_tr_slot(keys+k*5)==slot)return;
    if(lane<5)cache_keys[slot*5+lane]=key[lane];
    if(lane<186)cache_z[slot*186+lane]=z[j*186+lane];
}
void ncc_dev_chart_seed(unsigned long long *bits,const int *accept,const int *next,int n,int ns,int w,int p,int z){
    unsigned long long *v=bits+((unsigned long long)p*ns+z)*w;int nx=next[p*ns+z];
    for(int j=0;j<w;j++)v[j]=(p<n&&nx>=0)?bits[((unsigned long long)(p+1)*ns+nx)*w+j]:0;
    if(accept[z])v[p/64]|=1ull<<(p%64);
}
int ncc_dev_chart_update(const unsigned long long *bits,unsigned long long *tmp,const int *ptr,const int *edges,int n,int ns,int w,int p,int z){
    const unsigned long long *v=bits+((unsigned long long)p*ns+z)*w;unsigned long long *o=tmp+(unsigned long long)z*w;
    for(int j=0;j<w;j++)o[j]=v[j];
    for(int i=ptr[z];i<ptr[z+1];i++){
        const unsigned long long *child=bits+((unsigned long long)p*ns+edges[2*i])*w;
        for(int j=p/64;j<w;j++){unsigned long long b=child[j];while(b){
            int k=(int)ncc_ptx_ctz64(b);

            b&=b-1;int q=j*64+k;if(q<p||q>n)continue;
            const unsigned long long *r=bits+((unsigned long long)q*ns+edges[2*i+1])*w;for(int a=0;a<w;a++)o[a]|=r[a];
        }}
    }int changed=0;for(int j=0;j<w;j++)changed|=o[j]!=v[j];return changed;
}
void ncc_live_chart_build(unsigned long long *bits,unsigned long long *tmp,const int *ptr,const int *edges,const int *accept,const int *next,int n,int ns,int w,int *stats){
    int *changed=ncc_ptx_shared_i32(1u); int *rounds=ncc_ptx_shared_i32(1u);int lane=ncc_ptx_tid_x();if(!lane)rounds[0]=0;
    for(int p=n;p>=0;p--){
        for(int z=lane;z<ns;z+=ncc_ptx_ntid_x())ncc_dev_chart_seed(bits,accept,next,n,ns,w,p,z);ncc_ptx_barrier();
        do{if(!lane){changed[0]=0;rounds[0]++;}ncc_ptx_barrier();
            int local=0;for(int z=lane;z<ns;z+=ncc_ptx_ntid_x())local|=ncc_dev_chart_update(bits,tmp,ptr,edges,n,ns,w,p,z);if(local)ncc_ptx_atomic_or_i32(changed,1);ncc_ptx_barrier();
            for(int j=lane;j<ns*w;j+=ncc_ptx_ntid_x())bits[(unsigned long long)p*ns*w+j]=tmp[j];ncc_ptx_barrier();
             
            local=changed[0];ncc_ptx_barrier();if(!local)break;
        }while(1);
    }if(!lane)*stats=rounds[0];

}

