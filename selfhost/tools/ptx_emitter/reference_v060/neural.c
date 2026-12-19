float ncc_ptx_as_f32(unsigned x);
unsigned ncc_ptx_as_u32(float x);
int ncc_ptx_atomic_add_i32(int *p,int v);
void ncc_ptx_barrier(void);
unsigned ncc_ptx_ctaid_x(void);
float *ncc_ptx_shared_f32(unsigned count);
unsigned ncc_ptx_tid_x(void);
typedef struct {int action,state,last,opened,own,left,chosen;} Frame;
typedef struct {float score;int pos,dep,prev;Frame frame[128];} Beam;
int ncc_dev_neural_get(const unsigned char *g,int off,int index){const unsigned char *p=g+off+(unsigned long long)index*8;unsigned v=(unsigned)p[0]|((unsigned)p[1]<<8)|((unsigned)p[2]<<16)|((unsigned)p[3]<<24);return (int)v;}
int ncc_dev_neural_remap(const unsigned char *g,int a){return ncc_dev_neural_get(g,0,a);}
float ncc_dev_neural_lut_gelu(float x,const float *table){if(x<=-8.f)return 0.f;if(x>=8.f)return x;float t=(x+8.f)*512.f;int i=(int)t;if(i>=8192)return table[8192];float f=t-(float)i;return table[i]+f*(table[i+1]-table[i]);}
float ncc_dev_neural_live_from_bits(unsigned u){
    return ncc_ptx_as_f32(u);

}
unsigned ncc_dev_neural_live_bits(float x){
    return ncc_ptx_as_u32(x);

}
float ncc_dev_neural_live_exp_neg(float x){
    if(x < -80.f)return 0.f;
    int k=(int)(x*1.4426950408889634f-0.5f);
    float r=(x-(float)k*0.693145751953125f)-(float)k*0.000001428606765330187f;
    float p=1.f/5040.f;p=1.f/720.f+r*p;p=1.f/120.f+r*p;p=1.f/24.f+r*p;p=1.f/6.f+r*p;p=0.5f+r*p;p=1.f+r*p;p=1.f+r*p;
    return p*ncc_dev_neural_live_from_bits((unsigned)(k+127)<<23);
}
float ncc_dev_neural_live_log_sum(float x){
    unsigned u=ncc_dev_neural_live_bits(x);int k=(int)((u>>23)&255)-127;
    float m=ncc_dev_neural_live_from_bits((u&0x7fffffU)|0x3f800000U),t=(m-1.f)/(m+1.f),q=t*t;
    float p=1.f/15.f;p=1.f/13.f+q*p;p=1.f/11.f+q*p;p=1.f/9.f+q*p;p=1.f/7.f+q*p;p=1.f/5.f+q*p;p=1.f/3.f+q*p;p=1.f+q*p;
    return (float)k*0.6931471805599453f+2.f*t*p;
}
int ncc_dev_neural_live_norm_row(float *z,int n){
    float mx=z[0];for(int i=0;i<n;i++){if(!(z[i]<=3.402823466e38f&&z[i]>=-3.402823466e38f))return 1;if(z[i]>mx)mx=z[i];}
    float sum=0.f;for(int i=0;i<n;i++)sum+=ncc_dev_neural_live_exp_neg(z[i]-mx);
    float l=ncc_dev_neural_live_log_sum(sum);for(int i=0;i<n;i++)z[i]=(z[i]-mx)-l;return 0;
}
unsigned ncc_dev_neural_tr_slot(const int *key){unsigned h=(unsigned)key[0];for(int i=1;i<5;i++)h=h*16777619u+(unsigned)key[i];return h&(8192-1);}
void ncc_dev_neural_tr_key(const unsigned char *g,const Beam *v,int *key){int d=v->dep;key[0]=v->pos;key[1]=ncc_dev_neural_remap(g,d?v->frame[d-1].action:588);key[2]=ncc_dev_neural_remap(g,d?v->frame[d-1].last:588);key[3]=ncc_dev_neural_remap(g,v->prev);key[4]=d;}
int ncc_dev_neural_tr_equal(const int *a,const int *b){for(int i=0;i<5;i++)if(a[i]!=b[i])return 0;return 1;}
float ncc_dev_neural_tr_input(const float *f,const float *w,const int *key,int i){if(i<96)return f[key[0]*96+i];if(i<168){int j=(i-96)/24;return w[key[j+1]*24+(i-96)%24];}return w[7152+(key[4]>127?127:key[4])*8+i-168];}
float ncc_dev_neural_tr_hidden(const float *x,const float *w,const float *t,int j,int layout){float v=w[30704+j];for(int k=0;k<176;k++)v+=x[k]*w[8176+(layout?k*128+j:j*176+k)];return v!=v?v:ncc_dev_neural_lut_gelu(v,t);}
float ncc_dev_neural_tr_output(const float *h,const float *w,int j,int layout){float v=w[54640+j];for(int k=0;k<128;k++)v+=h[k]*w[30832+(layout?k*186+j:j*128+k)];return v;}
void ncc_live_neural(const unsigned char *g,const Beam *beams,const float *f,const float *w,const float *t,int *keys,const int *cache_keys,const float *cache_z,float *z,int *active,int *miss,int *stats,int live,int len,float best,int caching){int layout=0;
    int j=(int)ncc_ptx_ctaid_x(),lane=(int)ncc_ptx_tid_x();if(j>=live)return;
    const Beam *v=beams+j;float *row=z+j*186;int *key=keys+j*5;
    float *x=ncc_ptx_shared_f32(176u); float *h=ncc_ptx_shared_f32(128u);
    if(!lane){active[j]=v->score>best&&v->dep<128;miss[j]=0;
        if(active[j]){if(v->pos<0||v->pos>len||v->dep<0)active[j]=-1;else {ncc_dev_neural_tr_key(g,v,key);for(int k=1;k<=3;k++)if(key[k]<0||key[k]>=298)active[j]=-1;}}
        if(active[j]>0){int hit=caching&&ncc_dev_neural_tr_equal(key,cache_keys+ncc_dev_neural_tr_slot(key)*5);miss[j]=!hit;
            ncc_ptx_atomic_add_i32(stats+(hit?0:1),1);
        }
    }
    ncc_ptx_barrier();
    if(active[j]<=0)return;
    if(!miss[j]){
        if(lane<186)row[lane]=cache_z[ncc_dev_neural_tr_slot(key)*186+lane];
        return;
    }
    if(lane<176)x[lane]=ncc_dev_neural_tr_input(f,w,key,lane);ncc_ptx_barrier();
    if(lane<128)h[lane]=ncc_dev_neural_tr_hidden(x,w,t,lane,layout);ncc_ptx_barrier();
    if(lane<186)row[lane]=ncc_dev_neural_tr_output(h,w,lane,layout);ncc_ptx_barrier();
    if(!lane&&ncc_dev_neural_live_norm_row(row,186))active[j]=-1;
}

