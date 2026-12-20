float ncc_dev_addr_gelu(float x){return .5f*x*(1.0f+ncc_ptx_erf_f32(x*0.7071067811865475f));}

float ncc_dev_addr_dense(const float*w,const float*b,const float*x,int in,int out,int j){float z=b[j];for(int k=0;k<in;k++)z+=w[j*in+k]*x[k];return z;}

int ncc_dev_addr_argmax(const float*x,int n){int k=0;for(int j=1;j<n;j++)if(x[j]>x[k])k=j;return k;}

float ncc_dev_addr_lit(int i){float a[11];a[0]=0;a[1]=1;a[2]=2;a[3]=3;a[4]=4;a[5]=8;a[6]=12;a[7]=16;a[8]=24;a[9]=32;a[10]=-1;return a[i];}

float ncc_dev_addr_lgabs(long long v){float x=ncc_ptx_abs_f32((float)v)+1.0f;return ncc_ptx_log2_f32(x)/16.0f;}

int ncc_dev_addr_model(const long long*c,const float*w,int *out,float *work){
    const int ld=c[1]!=0, gep=c[2]!=0;const int width=(int)c[3];const long long disp=c[8],scale=c[9],aval=gep?scale:disp;
    float *x=work+0;float *z=work+144;float *kp=work+1168;float *vp=work+2192;float *qp=work+3216;float *att=work+3728;float *v=work+3792;float *hid=work+3856;float *logit=work+3952;float *nz=work+4049;float *pooled=work+5073;for(int k=0;k<144;k++)*(x+k)=0;
    int addr=1+(int)gep,val=addr+1,outn=val+(int)!ld;int op[16];for(int k=0;k<16;k++)op[k]=0;op[0]=1;op[addr]=gep?12:13;op[outn]=ld?14:15;
    x[(0)*9+(0)]=1;x[(0)*9+(1)]=1;
    x[(1)*9+(0)]=gep?1:13;x[(1)*9+(1)]=1;x[(1)*9+(4)]=gep?1:0;
    x[(addr)*9+(0)]=(float)op[addr];x[(addr)*9+(1)]=1;x[(addr)*9+(3)]=(float)addr;x[(addr)*9+(5)]=aval==0;x[(addr)*9+(6)]=aval<0;x[(addr)*9+(7)]=ncc_dev_addr_lgabs(aval);x[(addr)*9+(8)]=(aval>=-128&&aval<=128)?(float)aval/128.0f:0;
    x[(val)*9+(0)]=1;x[(val)*9+(1)]=width==64;x[(val)*9+(4)]=(float)addr;
    x[(outn)*9+(0)]=(float)op[outn];x[(outn)*9+(1)]=width==64;x[(outn)*9+(2)]=1;x[(outn)*9+(3)]=(float)(1+(!ld));
    int mask[16];for(int k=0;k<16;k++)mask[k]=0;for(int i=0;i<=outn;i++)mask[i]=1;
    for(int i=0;i<16;i++)for(int k=0;k<64;k++){
        float in[32];int oi=(int)x[(i)*9+(0)];for(int j=0;j<16;j++)in[j]=w[512+16*oi+j];for(int j=0;j<8;j++)in[16+j]=w[768+8*i+j];for(int j=0;j<8;j++)in[24+j]=x[(i)*9+(j+1)];
        z[(i)*64+(k)]=mask[i]?ncc_dev_addr_dense(w+896,w+2944,in,32,64,k):0;
    }
    for(int layer=0;layer<3;layer++){
        int mw[3];mw[0]=3008;mw[1]=7296;mw[2]=11584;int mb[3];mb[0]=7232;mb[1]=11520;mb[2]=15808;int uw[3];uw[0]=15872;uw[1]=24256;uw[2]=32640;int ub[3];ub[0]=24064;ub[1]=32448;ub[2]=40832;int gg[3];gg[0]=24128;gg[1]=32512;gg[2]=40896;int bb[3];bb[0]=24192;bb[1]=32576;bb[2]=40960;
        for(int i=0;i<16;i++){float msg[64];for(int k=0;k<64;k++)msg[k]=0;if(mask[i])for(int j=0;j<16;j++){float e0=0,e1=0;int edge=0;if(i==addr&&j==0){edge=1;e0=1;}if(i==addr&&j==1&&gep){edge=1;e1=1;}if(i==outn&&j==addr){edge=1;e0=1;}if(i==outn&&j==val&&!ld){edge=1;e1=1;}if(!edge)continue;float in[66];for(int k=0;k<64;k++)in[k]=z[(j)*64+(k)];in[64]=e0;in[65]=e1;for(int k=0;k<64;k++)msg[k]+=ncc_dev_addr_gelu(ncc_dev_addr_dense(w+mw[layer],w+mb[layer],in,66,64,k));}
            float in2[128],u[64];
            for(int k=0;k<64;k++){in2[k]=z[(i)*64+(k)];in2[64+k]=msg[k];}
            for(int k=0;k<64;k++)u[k]=ncc_dev_addr_gelu(ncc_dev_addr_dense(w+uw[layer],w+ub[layer],in2,128,64,k));
            float mean=0,var=0;for(int k=0;k<64;k++)mean+=u[k];mean/=64;for(int k=0;k<64;k++){float d=u[k]-mean;var+=d*d;}float inv=ncc_ptx_rsqrt_f32(var/64+1e-5f);for(int k=0;k<64;k++)nz[(i)*64+(k)]=mask[i]?((u[k]-mean)*inv*w[gg[layer]+k]+w[bb[layer]+k]):0;
        }for(int i=0;i<16;i++)for(int k=0;k<64;k++)z[(i)*64+(k)]=nz[(i)*64+(k)];
    }
    for(int k=0;k<64;k++)pooled[k]=0;int active=outn+1;for(int i=0;i<active;i++)for(int k=0;k<64;k++)pooled[k]+=z[(i)*64+(k)]/active;
    for(int s=0;s<8;s++)for(int k=0;k<64;k++)qp[(s)*64+(k)]=w[0+s*64+k]+pooled[k];
    for(int i=0;i<16;i++)for(int k=0;k<64;k++){kp[(i)*64+(k)]=ncc_dev_addr_dense(w+41024+64*64,w+53312+64,(z+(i)*64),64,64,k);vp[(i)*64+(k)]=ncc_dev_addr_dense(w+41024+128*64,w+53312+128,(z+(i)*64),64,64,k);}
    for(int s=0;s<8;s++){float qproj[64];for(int k=0;k<64;k++)qproj[k]=ncc_dev_addr_dense(w+41024,w+53312,(qp+(s)*64),64,64,k);for(int k=0;k<64;k++)att[k]=0;for(int h=0;h<4;h++){float score[16],mx=-1e30f,den=0;for(int i=0;i<active;i++){float t=0;for(int k=0;k<16;k++)t+=qproj[h*16+k]*kp[(i)*64+(h*16+k)];score[i]=t*.25f;mx=ncc_ptx_max_f32(mx,score[i]);}for(int i=0;i<active;i++){score[i]=ncc_ptx_exp_f32(score[i]-mx);den+=score[i];}for(int k=0;k<16;k++)for(int i=0;i<active;i++)att[h*16+k]+=score[i]/den*vp[(i)*64+(h*16+k)];}for(int k=0;k<64;k++)v[k]=ncc_dev_addr_dense(w+53504,w+57600,att,64,64,k);float outin[128];for(int k=0;k<64;k++){outin[k]=qp[(s)*64+(k)];outin[64+k]=v[k];}for(int k=0;k<96;k++)hid[k]=ncc_dev_addr_gelu(ncc_dev_addr_dense(w+57664,w+69952,outin,128,96,k));for(int k=0;k<97;k++)logit[k]=ncc_dev_addr_dense(w+70048,w+79360,hid,96,97,k);int at=0;for(int h=0;h<7;h++){int n=(h==0?16:(h==1?15:(h==2?4:(h==5?4:(h==6?28:15)))));out[(s)*7+(h)]=ncc_dev_addr_argmax(logit+at,n);at+=n;}}
    return 1;
}


__global__ void ncc_native_ncc_g4b16c_kernel(long long O,const long long*q,const float*w,long long*choice,unsigned*drop){long long j=(long long)blockIdx.x;if(j>=O||!q[11*j])return;int pred[56];float work[5137];ncc_dev_addr_model(q+11*j,w,pred,work);long long ld=q[11*j+1],gep=q[11*j+2],width=q[11*j+3],disp=q[11*j+8],scale=q[11*j+9];int op=ld?14:15,rd=ld?(width==64?1:8):(width==64?3:10);if(pred[(0)*7+(0)]!=op||pred[(0)*7+(1)]!=rd||pred[(0)*7+(2)]!=3||pred[(1)*7+(0)]!=1||pred[(1)*7+(1)]||pred[(1)*7+(2)]||pred[(1)*7+(3)]||pred[(1)*7+(4)]||pred[(1)*7+(5)]||pred[(1)*7+(6)])return;for(int s=2;s<8;s++)if(pred[(s)*7+(0)]!=0)return;int base=pred[(0)*7+(3)],idx=pred[(0)*7+(4)],sc=pred[(0)*7+(5)],imm=pred[(0)*7+(6)];if(gep){if(!((base==2&&idx==3)||(base==3&&idx==2&&sc==0))||(1LL<<sc)!=scale||imm!=0)return;}else{if(base!=2||idx!=0)return;int val=imm<12?(int)ncc_dev_addr_lit(imm):imm==13?disp:(-2147483647-1);if(val!=disp)return;}long long *z=choice+5*j;z[0]=1;z[1]=q[11*j+6];z[2]=q[11*j+7];z[3]=1LL<<sc;z[4]=gep?0:disp;ncc_ptx_atomic_or_u32(drop+q[11*j+5],1u);}
