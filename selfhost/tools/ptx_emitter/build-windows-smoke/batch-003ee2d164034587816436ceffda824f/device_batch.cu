__device__ long long ncc_dev_r7_region_flag(long long j,long long n,const long long*cand){return j<n&&cand[26*j]>=0;}

__device__ long long ncc_dev_r7_free_flag(long long j,long long C,const long long*tab){long long v=C+j,V=3*C;return !tab[v]&&!tab[2*V+v]&&!tab[4*V+v]&&!tab[5*V+v];}

__device__ int ncc_dev_r7_region_choose_lane(long long j,long long O,long long n,const long long*cand,const long long*rank,const long long*freeid,long long freecount,unsigned bad,long long*map,long long*keep){
 long long*m=map+21*j;m[0]=-1;keep[j]=j<n;
 if(bad||n<0||n>O||j>=n||cand[26*j]<0)return 0;
 const long long*q=cand+26*j;long long L=q[1],r=rank[j]-1;
 if(L<1||L>20||L>n-j||r<0||r>=freecount/20)return 0;
 long long lo=j>19?j-19:0,hi=j+L;
 for(long long k=lo;k<hi;k++)if(k!=j&&cand[26*k]>=0&&k+cand[26*k+1]>j)return 0;
 for(int k=0;k<20;k++)m[k+1]=freeid[20*r+k];m[0]=r;return 1;
}

__device__ long long ncc_dev_r7_r13_flag(long long j,const long long*meta){return meta[16*j]>=0&&meta[16*j]<4;}

__device__ void ncc_dev_r7_r13_pack_lane(long long j,const long long*meta,const long long*prefix,long long*packed,long long*ids){
 if(!ncc_dev_r7_r13_flag(j,meta))return;long long k=prefix[j]-1;ids[k]=j;for(int a=0;a<16;a++)packed[16*k+a]=meta[16*j+a];
}

__device__ int ncc_dev_r20_region_blocked(long long q,long long F,const long long*meta,const unsigned*changed,const unsigned*bad){long long fn=meta[7*q+1];return *bad||fn<0||fn>=F||changed[fn]!=0;}

__global__ void ncc_native_r9_compact_marks(long long V,const long long*owner,long long*out){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<V)out[j]=owner[j]>=0?1:0;}

__global__ void ncc_native_r9_compact_finish(long long V,const long long*owner,const long long*scan,long long*out){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<V)out[j]=owner[j]>=0?scan[j]:-1;}

__global__ void ncc_native_r9_compact_inverse(long long V,long long cap,const long long*packed,const long long*owner,long long*out){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<V){long long q=packed[j];if(owner[j]>=0&&q>=0&&q<cap)out[q]=j;}}

__global__ void ncc_native_r9_compact_i64(long long cap,long long V,const long long*inverse,const long long*src,long long*dst,long long fill){long long q=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(q<cap){long long v=inverse[q];dst[q]=(v>=0&&v<V)?src[v]:fill;}}

__global__ void ncc_native_r9_compact_u8(long long cap,long long V,const long long*inverse,const unsigned char*src,unsigned char*dst,unsigned char fill){long long q=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(q<cap){long long v=inverse[q];dst[q]=(v>=0&&v<V)?src[v]:fill;}}

__global__ void ncc_native_r9_compact_bits(long long K,long long cap,long long Wfull,long long Wcompact,const long long*inverse,const unsigned*src,unsigned*dst){long long q=(long long)blockIdx.x*blockDim.x+threadIdx.x;long long n=K*cap;if(q>=n)return;long long k=q/cap,c=q%cap,v=inverse[c];if(v<0)return;unsigned x=src[k*Wfull+v/32]&(1u<<(v%32));if(x)ncc_ptx_atomic_or_u32(dst+k*Wcompact+c/32,1u<<(c%32));}

__global__ void ncc_native_r9_compact_phi(long long V,long long cap,const long long*packed,const long long*counts,const long long*src,long long*dst){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=V||j>=counts[4])return;for(int z=0;z<3;z++){long long v=src[3*j+z];dst[3*j+z]=v;if((z==0||z==2)&&(v<0||v>=V||packed[v]<0||packed[v]>=cap))dst[3*j+z]=-1;else if(z==0||z==2)dst[3*j+z]=packed[v];}}

__global__ void ncc_native_r9_compact_home(long long V,long long cap,const long long*packed,const long long*owner,const long long*compact,long long*home){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<V){long long q=packed[j];if(owner[j]>=0&&q>=0&&q<cap)home[j]=compact[q];}}

__global__ void ncc_native_r9_bounds(long long K,long long V,long long O,const long long*key,long long*bound){long long k=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(k>K)return;long long x=k*(O+1),lo=0,hi=V;while(lo<hi){long long m=lo+(hi-lo)/2;if(key[m]<x)lo=m+1;else hi=m;}bound[k]=lo;}

__global__ void ncc_native_r9_base_order(long long V,const long long*ids,const long long*endkey,const long long*candidate,const long long*existing,long long*ordered_end,long long*ordered_candidate,long long*ordered_existing){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=V)return;long long v=ids[j];ordered_end[j]=endkey[v];ordered_candidate[j]=candidate[v];ordered_existing[j]=existing[v];}

__global__ void ncc_native_r9_base_filter_values(long long V,const long long*ids,const long long*ordered_end,const long long*ordered_candidate,const long long*home,long long*out){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=V)return;long long v=ids[j];out[j]=(ordered_candidate[j]>=0&&home[v]<0)?ordered_end[j]:9223372036854775807LL;}

__global__ void ncc_native_r9_base_filter_apply(long long V,const long long*ids,long long*ordered_end,const long long*ordered_candidate,const long long*suffix,long long*candidate){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=V)return;if(ordered_candidate[j]>=0&&ordered_end[j]>suffix[j]){candidate[ids[j]]=-1;ordered_end[j]=0;}}

__global__ void ncc_native_r9_commit(long long V,long long K,const long long*ids,const long long*hs,const unsigned char*good,long long*home){if(blockIdx.x||threadIdx.x)return;for(long long k=0;k<K;k++)if(!good[k])return;for(long long j=0;j<V;j++)home[ids[j]]=hs[j];}

__global__ void ncc_native_r9_mark_phi(long long P,const long long*phi,const long long*counts,long long V,unsigned*mark){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=P||j>=counts[4])return;for(int z=0;z<3;z+=2){long long v=phi[3*j+z];if(v>=0&&v<V)ncc_ptx_atomic_or_u32(mark+v,1u);}}

__global__ void ncc_native_r9_compact_hulls(long long V,long long K,long long W,long long Wc,const long long*owner,const long long*packed,const unsigned*li,const unsigned*lo,const long long*first,const long long*last,long long*begin,long long*end,long long cap){long long v=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(v>=V||owner[v]<0)return;long long q=packed[v];if(q<0||q>=cap)return;long long a=begin[v],z=end[v];unsigned mask=1u<<(q%32);for(long long k=0;k<K;k++){if(li[k*Wc+q/32]&mask)a=a<first[k]?a:first[k];if(lo[k*Wc+q/32]&mask)z=z>last[k]?z:last[k];}begin[v]=a;end[v]=z;}

__global__ void ncc_native_r9_exclude(long long V,long long C,const long long*rows,const unsigned char*live,const long long*owner,const long long*home,const long long*bank,const long long*width,const long long*object_size,const long long*object_owner,const unsigned*mark,unsigned char*out){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=V)return;unsigned char x=0;if(j<C&&home[j]==-1&&owner[j]>=0&&live[j]&&!(mark[j]&1u)){long long op=rows[7*j],kind=rows[7*j+1];int constant=op==3&&(kind==6||kind==7);int address=op==35&&owner[j]==object_owner[j]&&object_size[j]>0&&bank[j]==0&&width[j]==64;x=(unsigned char)(constant||address);}out[j]=x;}

__global__ void ncc_native_r9_base_prepare(long long V,long long O,long long pass,const long long*headers,const long long*count,const long long*owner,const long long*begin,const long long*end,const long long*bank,const long long*home,long long*key,long long*ids,long long*endkey,long long*candidate,long long*existing){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=V)return;ids[j]=j;candidate[j]=-1;existing[j]=9223372036854775807LL;endkey[j]=0;key[j]=9223372036854775807LL;if(owner[j]<0)return;long long a=begin[j],z=end[j];if(a<0||z<0||a>=O||z>=O||z<a)return;int crossing=0;if(bank[j])for(long long q=a+1;q<=z&&q<count[0];q++){long long c=headers[16*q];crossing|=c>=7&&c<=9;}if(bank[j]&&crossing)return;int gprs[7]={3,6,7,12,13,14,15};long long reg=home[j]>=0?home[j]:(bank[j]?24+(j+pass)%8:gprs[(j+pass)%7]),group=owner[j]*32+reg,k=group*(O+1)+a;key[j]=k;endkey[j]=group*(O+1)+z;candidate[j]=reg;if(home[j]>=0)existing[j]=k;}

__global__ void ncc_native_r9_base_choose(long long O,long long V,const long long*ids,const long long*sorted_key,const long long*prefix,const long long*suffix,const long long*endkey,const long long*begin,const long long*owner,const long long*candidate,long long*home){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=V)return;long long v=ids[j];if(owner[v]<0){home[v]=-2;return;}if(home[v]>=0)return;if(candidate[v]<0)return;long long group=sorted_key[j]/(O+1),prior=j?prefix[j-1]:-1;int future=j+1==V||suffix[j+1]>endkey[v];if(future&&(!j||prior/(O+1)!=group||begin[v]>prior%(O+1)))home[v]=candidate[v];}

__global__ void ncc_native_r9_safe(long long V,long long O,long long F,const long long*headers,const long long*operands,const long long*count,const long long*owner,const long long*begin,const long long*end,unsigned char*out){
 long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=V)return;long long a=begin[j],z=end[j],fn=owner[j];int ok=fn>=0&&fn<F&&a>=0&&z>=a&&z<O;long long last=-1;
 if(ok){for(long long q=0;q<count[0];q++){long long c=headers[16*q],f=headers[16*q+5];if((c==73||c==128)&&f==fn)last=q;}for(long long q=a;q<=z;q++){long long c=headers[16*q];int active=q<count[0];int known=((c>=3&&c<=6)||(c>=10&&c<=20)||(c>=21&&c<=72)||(c>=75&&c<=96)||c==129||c==131);int physical=0;for(int t=0;t<7;t++){long long kind=operands[14*q+2*t];physical|=(kind==2||kind==5||kind==6||kind==7);}if(active&&(!known||physical)){ok=0;break;}}}
 out[j]=(unsigned char)(ok&&a>last);
}

__global__ void ncc_native_r9_prepare(long long V,long long K,long long O,long long W,const long long*owner,const long long*block,const long long*begin,const long long*end,const long long*packed,const long long*first,const long long*last,const long long*home,const long long*bank,const unsigned*li,const unsigned*lo,const unsigned*use,const unsigned*defs,const unsigned*eu,const unsigned*mark,long long*key,long long*ids,long long*original,unsigned char*local,unsigned char*safe,unsigned char*excluded,unsigned*active){
 long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<V){long long k=block[j],q=packed?packed[j]:j;int boundary=q<0||q>=W||((li[k*W+q/32]|lo[k*W+q/32])&(1u<<(q%32)));long long ok=owner[j]>=0&&k>=0&&k<K&&begin[j]>=0&&begin[j]<=end[j]&&begin[j]>=first[k]&&end[j]<=last[k]&&!boundary&&!mark[j];local[j]=(unsigned char)ok;safe[j]=0;excluded[j]=0;original[j]=home[j];key[j]=ok?k*(O+1)+begin[j]:9223372036854775807LL;ids[j]=j;}
 for(long long q=(long long)blockIdx.x*blockDim.x+threadIdx.x;q<K*W;q+=(long long)gridDim.x*blockDim.x)active[q]=use[q]|defs[q]|eu[q]|li[q]|lo[q];
}

__global__ void ncc_native_r9_gather(long long V,long long O,const long long*ids,const long long*key,const long long*block,const long long*end,const long long*home,const long long*bank,const unsigned char*local,const unsigned char*safe,const unsigned char*excluded,const long long*lower,const long long*upper,long long*start,long long*stop,long long*up,long long*hs,long long*bs,unsigned char*ls,unsigned char*ss,unsigned char*es){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=V)return;long long v=ids[j],k=block[v];start[j]=key[j];stop[j]=local[v]?k*(O+1)+end[v]:-1;hs[j]=home[v];bs[j]=bank[v];ls[j]=local[v];ss[j]=safe[v];es[j]=excluded[v];if(!local[v]){up[j]=j;return;}long long lo=lower[k],hi=upper[k];while(lo<hi){long long m=lo+(hi-lo)/2;if(key[m]<=stop[j])lo=m+1;else hi=m;}up[j]=lo-1;}

__global__ void ncc_native_r20_fixed_finish(const long long*good,const unsigned*bad,long long*out){*out=(*good==1&&!*bad);}

__global__ void ncc_native_r7_r13_unmap(long long N,const long long*ids,const long long*accepted,long long*full){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<N)full[ids[j]]=accepted[j];}

__global__ void ncc_native_r7_region_free(long long C,const long long*flags,const long long*prefix,long long*freeid){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<2*C&&flags[j])freeid[prefix[j]-1]=C+j;}

__global__ void ncc_native_choose_next(const long long *list,int n,const int *valid,const int *lp,const int *sp,const int *ids,unsigned char *used,long long *p){
 __shared__ long long best[128];__shared__ int at[128];int t=threadIdx.x;long long b=0x7fffffffffffffffLL;int a=-1;
 for(int i=t;i<n;i+=blockDim.x){if(used[i]||!valid[i]||lp[i]!=1)continue;int k=sp[i];if(k<4390||k>=4395)continue;int id=ids[k];if(id<5245||id>5249||id==5248)continue;long long v=list[i];if(v<b){b=v;a=i;}}
 best[t]=b;at[t]=a;__syncthreads();for(int step=64;step;step/=2){if(t<step&&best[t+step]<best[t]){best[t]=best[t+step];at[t]=at[t+step];}__syncthreads();}
 if(!t){int j=at[0];p[0]=p[1]=-1;if(j>=0){p[0]=list[j];p[1]=ids[sp[j]];used[j]=1;}}
}

__global__ void ncc_native_r7_region_flags(long long C,long long O,const long long*n,const long long*cand,const long long*tab,long long*flags,long long*freeflags){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<O)flags[j]=ncc_dev_r7_region_flag(j,*n,cand);if(j<2*C)freeflags[j]=ncc_dev_r7_free_flag(j,C,tab);}

__global__ void ncc_native_r7_region_choose(long long O,const long long*n,const long long*cand,const long long*rank,const long long*freeid,const long long*freecount,const unsigned*bad,long long*map,long long*keep,long long*stats){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<O&&ncc_dev_r7_region_choose_lane(j,O,*n,cand,rank,freeid,*freecount,*bad,map,keep))ncc_ptx_atomic_add_u64((unsigned long long*)stats,1ULL);}

__global__ void ncc_native_r7_r13_flags(long long F,const long long*meta,long long*flags){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<F)flags[j]=ncc_dev_r7_r13_flag(j,meta);}

__global__ void ncc_native_r7_r13_scatter(long long F,const long long*meta,const long long*prefix,long long*packed,long long*ids){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<F)ncc_dev_r7_r13_pack_lane(j,meta,prefix,packed,ids);}

__global__ void ncc_native_r20_region_mask(long long Q,long long F,const long long*meta,const unsigned*changed,const unsigned*bad,long long*length){long long q=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(q<Q&&length[q]&&ncc_dev_r20_region_blocked(q,F,meta,changed,bad))length[q]=0;}

__global__ void ncc_native_biasrelu(float *x,const float *bias,int rows,int n){int i=blockIdx.x*blockDim.x+threadIdx.x;if(i<rows*n){float z=x[i]+bias[i%rows];x[i]=z>0?z:0;}}

__global__ void ncc_native_locator_decision(const float*x,const float*b,int*result,int n){int i=blockIdx.x*blockDim.x+threadIdx.x;if(i<n){float z=x[i]+b[0];result[i]=((ncc_ptx_as_u32(z)&0x7f800000u)!=0x7f800000u)?(z>0?1:0):-1;}}

__global__ void ncc_native_selector_decision(const float*x,const float*b,int*result,int n){int i=blockIdx.x,t=threadIdx.x;if(i>=n)return;__shared__ float val[128];__shared__ int idx[128];__shared__ int bad[128];float best=-3.402823466e38f;int id=4395,err=0;
 for(int j=t;j<4395;j+=128){float z=x[i*4395+j]+b[j];if(!((ncc_ptx_as_u32(z)&0x7f800000u)!=0x7f800000u)){err=1;continue;}if(z>best||(z==best&&j<id)){best=z;id=j;}}
 val[t]=best;idx[t]=id;bad[t]=err;__syncthreads();for(int step=64;step;step/=2){if(t<step){if(val[t+step]>val[t]||(val[t+step]==val[t]&&idx[t+step]<idx[t])){val[t]=val[t+step];idx[t]=idx[t+step];}bad[t]|=bad[t+step];}__syncthreads();}if(!t)result[i]=bad[0]?-1:idx[0];}

__global__ void ncc_native_g15_keep(long long O,const long long*n,const int*take,int*keep){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=O)return;int k=j<*n;for(int d=0;d<4;d++)if(j>=d&&take[j-d]>=0)k=0;keep[j]=k;}

__global__ void ncc_native_g15b_imm_drop(long long O,const int*take,const long long*idef,int*drop){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<O&&take[j]&&idef[j]<O)drop[idef[j]]=1;}

__global__ void ncc_native_g15b_imm_keep(long long O,const long long*n,const int*drop,int*keep){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<O)keep[j]=j<*n&&!drop[j];}

__global__ void ncc_native_g15b_imm_pack(long long O,const int*take,const long long*ival,const int*keep,const int*prefix,const unsigned*stats,const long long*h,const long long*o,long long*dh,long long*do_){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=O||!stats[3])return;long long total=prefix[O-1]+keep[O-1],dest=keep[j]?prefix[j]:total+j-prefix[j];for(int k=0;k<16;k++)dh[16*dest+k]=h[16*j+k];for(int k=0;k<14;k++)do_[14*dest+k]=o[14*j+k];if(take[j]){dh[16*dest]+=1;do_[14*dest+2]=4;do_[14*dest+3]=ival[j];}}

__global__ void ncc_native_ncc_g4b16c_keep_kernel(long long rows,const long long *count,const unsigned *drop,long long *keep){long long j=(long long)blockIdx.x*(long long)blockDim.x+(long long)threadIdx.x;if(j<rows)keep[j]=(j<count[0]&&!drop[j])?1:0;}
