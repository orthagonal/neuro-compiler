long long ncc_dev_r9_min(long long a,long long b){return a<b?a:b;}

long long ncc_dev_r9_max(long long a,long long b){return a>b?a:b;}

int ncc_dev_r9_reg(int ri){return ri==0?8:(ri==1?9:(ri==2?20:(ri==3?21:(ri==4?3:(ri==5?6:(ri==6?7:(ri==7?12:(ri==8?13:(ri==9?14:(ri==10?15:(ri==11?22:(ri==12?23:(ri==13?24:(ri==14?25:(ri==15?26:(ri==16?27:(ri==17?28:(ri==18?29:(ri==19?30:(31))))))))))))))))))));}

void ncc_dev_r9_scan(long long*a,long long*b,long long s,long long e,int tid,int stride,int rev,int mn){int flip=0;for(long long d=1;d<e-s;d*=2){for(long long j=s+tid;j<e;j+=stride){long long q=rev?j+d:j-d,x=a[j];if(q>=s&&q<e)x=mn?ncc_dev_r9_min(x,a[q]):ncc_dev_r9_max(x,a[q]);b[j]=x;}__syncthreads();long long*t=a;a=b;b=t;flip=1-flip;}if(flip){for(long long j=s+tid;j<e;j+=stride)b[j]=a[j];__syncthreads();}}

void ncc_dev_r9_block(long long s,long long e,long long V,long long W,const long long*st,const long long*en,const long long*up,long long*h,const long long*bank,const unsigned char*safe,const unsigned char*exc,const long long*orig,const unsigned char*local,const long long*inverse,const unsigned*active,long long*a,long long*b,unsigned char*cand,unsigned char*good,int holes,int vol,unsigned*sh,int tid,int stride){
 if(s==e){if(!tid)*good=1;return;}if(!tid){sh[0]=0;sh[1]=0;sh[2]=0;sh[3]=0;};__syncthreads();unsigned reserved=0;
 for(long long w=tid;w<W;w+=stride){unsigned bits=active[w];for(int k=0;k<32;k++){long long q=32*w+k;if(q>=V)break;long long v=inverse?inverse[q]:q;if(v>=0&&v<V&&(bits&(1u<<k))&&!local[v]){long long r=orig[v];if(r>=0&&r<32)reserved|=1u<<r;}}}if(reserved)ncc_ptx_atomic_or_u32(&sh[0],reserved);
 unsigned present=0,possible=0;for(long long j=s+tid;j<e;j+=stride){long long r=h[j];if(r>=0&&r<32)present|=1u<<r;else if(r==-1&&!exc[j]){if(bank[j]==0){possible|=(1u<<3)|(1u<<6)|(1u<<7)|(1u<<12)|(1u<<13)|(1u<<14)|(1u<<15);if(safe[j])possible|=(1u<<8)|(1u<<9);}if(bank[j]==1){possible|=0xffc00000u;if(safe[j])possible|=(1u<<20)|(1u<<21);}}}if(present)ncc_ptx_atomic_or_u32(&sh[2],present);if(possible)ncc_ptx_atomic_or_u32(&sh[3],possible);__syncthreads();
 for(int ri=0;ri<21;ri++){if((ri<4&&!vol)||(ri>=4&&!holes))continue;int r=ncc_dev_r9_reg(ri);int blocked=(sh[0]&(1u<<r))!=0,occupied=(sh[2]&(1u<<r))!=0,possible_here=!blocked&&(sh[3]&(1u<<r));if(!occupied&&!possible_here)continue;long long*pre=a;if(possible_here){if(occupied)for(long long j=s+tid;j<e;j+=stride)a[j]=h[j]==r?en[j]:-1;__syncthreads();ncc_dev_r9_scan(a,b,s,e,tid,stride,0,0);pre=a;for(long long j=s+tid;j<e;j+=stride){long long q=up[j];int can=h[j]==-1&&!exc[j]&&bank[j]==(r>=16)&&(ri>=4||safe[j]);if(q<s||q>=e){ncc_ptx_atomic_or_u32(&sh[1],1);can=0;}else if(occupied)can=can&&pre[q]<st[j];cand[j]=can;}__syncthreads();for(long long j=s+tid;j<e;j+=stride)a[j]=cand[j]?en[j]:9223372036854775807LL;__syncthreads();long long*suf=a;ncc_dev_r9_scan(a,b,s,e,tid,stride,1,1);for(long long j=s+tid;j<e;j+=stride)cand[j]=cand[j]&&en[j]<=suf[j];__syncthreads();for(long long j=s+tid;j<e;j+=stride)a[j]=cand[j]?en[j]:-1;__syncthreads();ncc_dev_r9_scan(a,b,s,e,tid,stride,0,0);pre=a;for(long long j=s+tid;j<e;j+=stride)if(cand[j]&&(j==s||pre[j-1]<st[j]))h[j]=r;__syncthreads();}for(long long j=s+tid;j<e;j+=stride)a[j]=h[j]==r?en[j]:-1;__syncthreads();ncc_dev_r9_scan(a,b,s,e,tid,stride,0,0);pre=a;for(long long j=s+tid;j<e;j+=stride)if(h[j]==r&&j>s&&pre[j-1]>=st[j])ncc_ptx_atomic_or_u32(&sh[1],1);__syncthreads();}if(!tid)*good=sh[1]==0;}

void ncc_dev_g15_inc(unsigned*p,long long v,long long n){if(v>=0&&v<n)ncc_ptx_atomic_add_u32(p+v,1u);}

long long ncc_dev_r20_region_difference(long long j,const long long* s_counts,const unsigned* s_producer,long long s_C,const unsigned char* s_live,const long long* s_rows,long long s_F,long long* m_count,unsigned* m_mir_status,long long m_O,long long* m_row_offsets,long long* m_row_order,long long* m_headers,long long* m_operands,const long long*old_n,const long long*old_order,const long long*old_ro,const long long*old_h,const long long*old_o){
 long long n0=*old_n,n1=*m_count,ct=s_counts[0];
 if(*s_producer||*m_mir_status||ct<0||ct>s_C||n0<0||n0>m_O||n1<0||n1>m_O||old_ro[0]!=0||m_row_offsets[0]!=0||old_ro[s_C]!=n0||m_row_offsets[s_C]!=n1)return -2;
 long long id=m_row_order[j],a=old_ro[j],b=old_ro[j+1],c=m_row_offsets[j],d=m_row_offsets[j+1];
 if(id<0||id>=s_C||old_order[j]!=id||a<0||b<a||b>n0||c<0||d<c||d>n1)return -2;
 if(a==b&&c==d)return -1;
 if(id>=ct||!s_live[id])return -2;
 long long fn=s_rows[7*id+3];if(fn<0||fn>=s_F)return -2;
 if(b-a!=d-c)return fn;
 for(long long k=0;k<b-a;k++){
  for(int l=0;l<16;l++)if(old_h[(a+k)*16+l]!=m_headers[(c+k)*16+l])return fn;
  for(int l=0;l<14;l++)if(old_o[(a+k)*14+l]!=m_operands[(c+k)*14+l])return fn;
 }
 return -1;
}

int ncc_dev_r20_fixed_binding(const long long* s_counts,const unsigned* s_producer,long long s_C,long long s_P,const unsigned char* s_live,const long long* s_rows,const long long* s_args,const long long* s_mem,const long long* s_phi,const long long*b){
 long long n=s_counts[0],np=s_counts[4],ad=b[0],ef=b[1],base=b[2];
 if(*s_producer||n<1||n>s_C||np<0||np>s_P||ad<0||ad>=n||ef<0||ef>=n||base<0||base>=n||!s_live[ad]||!s_live[ef]||!s_live[base])return 0;
 if(s_rows[7*ad]!=44||s_rows[7*ad+5]!=b[3]||s_args[32*ad]!=base||s_rows[7*ef]!=(b[5]?37:38)||s_args[32*ef]!=ad||s_rows[7*ad+2]!=s_rows[7*ef+2]||s_rows[7*ad+3]!=s_rows[7*ef+3])return 0;
 long long uses=0;
 for(long long j=0;j<n;j++)if(s_live[j]){for(int k=0;k<32;k++)if(s_args[32*j+k]==ad){if(j!=ef||k!=0)return 0;uses++;}if(s_mem[j]==ad)return 0;}
 for(long long j=0;j<np;j++){long long dest=s_phi[3*j];if(dest>=0&&dest<n&&s_live[dest]&&s_phi[3*j+2]==ad)return 0;}
 return uses==1;
}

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

__device__ void ncc_dev_g15_edit_row(long long O,long long j,const int*take,const long long*h,const long long*o,long long*dh,long long*do_){
 for(int k=0;k<16;k++)dh[k]=h[16*j+k];for(int k=0;k<14;k++)do_[k]=o[14*j+k];
 if(j>=4&&take[j-4]>=0){const long long*src=h+16*(j-2);dh[0]=src[0];dh[1]=src[1];dh[12]=src[12];for(int k=0;k<14;k++)do_[k]=o[14*(j-2)+k];}
 if(j>=5&&take[j-5]>=0)dh[13]=take[j-5];
}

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

__global__ void ncc_native_r9_run_block(long long V,long long W,const long long*bound,const long long*start,const long long*stop,const long long*up,long long*home,const long long*bank,const unsigned char*safe,const unsigned char*exc,const long long*orig,const unsigned char*local,const long long*inverse,const unsigned*active,long long*a,long long*b,unsigned char*cand,unsigned char*good,unsigned*scratch){long long k=(long long)blockIdx.x;ncc_dev_r9_block(bound[k],bound[k+1],V,W,start,stop,up,home,bank,safe,exc,orig,local,inverse,active+k*W,a,b,cand,good+k,1,1,scratch+4*k,(int)threadIdx.x,(int)blockDim.x);}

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

__global__ void ncc_native_collect_calls(const unsigned* s_producer, long long s_C, const long long* s_counts, const unsigned char* s_live, const long long* s_rows, long long *list, unsigned *num){long long i=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(s_producer[0]||i>=s_C||i>=s_counts[0]||!s_live[i]||s_rows[7*i]!=39)return;unsigned j=ncc_ptx_atomic_add_u32(num,1u);list[j]=i;}

__global__ void ncc_native_capacity_gate(const long long* s_counts, long long s_C, long long s_E, long long* p, const unsigned char*active, const long long*rep){if(!threadIdx.x&&!blockIdx.x&&!(p[0]>=0 && s_counts[0]>=1 && s_counts[0]<=s_C && s_counts[3]>=0 && s_counts[3]<=s_E && p[0]<s_counts[0] && active[p[0]] && rep[p[0]]==p[0] && p[2]>=0 && p[2]<=16 && p[2]<=s_C-s_counts[0] && p[2]<=s_E-s_counts[3]))p[0]=-1;}

__global__ void ncc_native_stage_write(const long long* s_counts, const unsigned* s_producer, long long s_C, const long long* s_rows, const long long* s_args, const long long* s_targets, const long long* s_mem, const long long* s_call, const unsigned char* s_live, const long long* s_phi, long long s_P, long long s_E, const long long* s_order, const long long* d_counts, const unsigned* d_producer, long long d_C, const long long* d_rows, const long long* d_args, const long long* d_targets, const long long* d_mem, const long long* d_call, const unsigned char* d_live, long long d_P, const long long* d_phi, long long d_E, const long long* d_order, const long long* p, unsigned char*active, long long*rep){long long i=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(p[0]<0)return;{long long b=0;const long long *plans=p;
 const long long *p=plans+56*b;const long long *c=s_counts+8*b;long long n=c[0],ne=c[3];int take=p[0]>=0;long long add=take?p[2]:0;
 if(i<8)((long long*)d_counts)[8*b+i]=c[i]+(i==0||i==3?add:0);
 if(i==0)((unsigned*)d_producer)[b]=s_producer[b];
 if(i<d_C){long long dst=b*d_C+i,src=-1,j=-1;if(i<s_C)src=b*s_C+i;if(take&&(i==p[0]||(i>=n&&i<n+add))){j=i==p[0]?add:i-n;src=b*s_C+p[5+(j)];}
  long long *r=(long long*)d_rows+7*dst,*a=(long long*)d_args+32*dst,*t=(long long*)d_targets+2*dst;
  for(long long k=0;k<7;k++)r[k]=src>=0?s_rows[7*src+k]:-1;
  for(long long k=0;k<32;k++)a[k]=src>=0?s_args[32*src+k]:-1;
  for(long long k=0;k<2;k++)t[k]=src>=0?s_targets[2*src+k]:-1;
  long long oldmem=src>=0?s_mem[src]:-1;((long long*)d_mem)[dst]=take&&oldmem==p[0]?p[4]:oldmem;((long long*)d_call)[dst]=src>=0?s_call[src]:-1;((unsigned char*)d_live)[dst]=src>=0?s_live[src]:0;
  if(j>=0){long long old=b*s_C+p[0];r[2]=s_rows[7*old+2];r[3]=s_rows[7*old+3];/* source origin belongs to caller */r[4]=s_rows[7*old+4];for(long long k=0;k<32;k++)a[k]=k<2?p[22+2*(j)+(k)]:-1;}
 }
 if(i<d_P){long long *ph=(long long*)d_phi+(b*d_P+i)*3;const long long *old=s_phi+(b*s_P+i)*3;for(long long k=0;k<3;k++)ph[k]=old[k];if(take&&i<c[4]&&ph[2]==p[0]&&(ph[0]>=0&&ph[0]<n)&&s_rows[(b*s_C+ph[0])*7+1]==1)ph[2]=p[4];}
 if(i<d_E){long long v=-1;if(i<ne+add&&ne>=0&&ne<=s_E){if(!take||i<p[1])v=s_order[b*s_E+i];else if(i<p[1]+add)v=n+i-p[1];else v=s_order[b*s_E+i-add];}((long long*)d_order)[b*d_E+i]=v;}
}{if(i>=s_counts[0]&&i<s_counts[0]+p[2]){active[i]=1;rep[i]=i;}}}

__global__ void ncc_native_stage_commit(const long long* a_counts, long long a_C, const long long* a_rows, const long long* a_args, const long long* a_targets, const long long* a_mem, const long long* a_call, const unsigned char* a_live, long long a_P, const long long* a_phi, long long a_E, const long long* a_order, const long long* b_counts, const long long* b_rows, const long long* b_args, const long long* b_targets, const long long* b_mem, const long long* b_call, const unsigned char* b_live, const long long* b_phi, const long long* b_order, const long long* p, unsigned*stats){
 long long i=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(p[0]<0)return;
 if(i==0){ncc_ptx_atomic_add_u32(stats,1u);ncc_ptx_atomic_add_u32(stats+1,(unsigned)p[2]);}
 if(i<8)((long long*)a_counts)[i]=b_counts[i];
 if(i<a_C){for(int j=0;j<7;j++)((long long*)a_rows)[7*i+j]=b_rows[7*i+j];for(int j=0;j<32;j++)((long long*)a_args)[32*i+j]=b_args[32*i+j];for(int j=0;j<2;j++)((long long*)a_targets)[2*i+j]=b_targets[2*i+j];((long long*)a_mem)[i]=b_mem[i];((long long*)a_call)[i]=b_call[i];((unsigned char*)a_live)[i]=b_live[i];}
 if(i<a_P)for(int j=0;j<3;j++)((long long*)a_phi)[3*i+j]=b_phi[3*i+j];if(i<a_E)((long long*)a_order)[i]=b_order[i];
}

__global__ void ncc_native_ncc_unified_ssa_cfg_literal(long long C,long long K,long long*rows,long long*args,long long*targets,
    const unsigned char*live){
 long long q=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(q>=C||!live[q])return;
 long long*r=rows+7*q;if(r[0]!=41||r[1]!=0)return;long long cond=args[32*q];
 if(cond<0||cond>=C||!live[cond])return;
 for(int j=1;j<32;j++)if(args[32*q+j]!=-1)return;
 const long long*c=rows+7*cond;if(c[0]!=3||(c[1]!=6&&c[1]!=8)||c[2]!=r[2]||c[3]!=r[3])return;
 long long value=c[5],t0=targets[2*q],t1=targets[2*q+1];
 if((value!=0&&value!=1)||t0<0||t0>=K||t1<0||t1>=K||t0==t1)return;
 r[0]=40;for(int j=0;j<32;j++)args[32*q+j]=-1;
 targets[2*q]=value==1?t0:t1;targets[2*q+1]=-1;
}

__global__ void ncc_native_ncc_unified_ssa_r13_flags(long long F,const long long*meta,long long*accepted){
 long long f=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(f<F){long long p=meta[16*f];accepted[f]=(p>=0&&p<4)?1:0;}
}

__global__ void ncc_native_r20_region_flags(long long Q, long long* c_reason, long long* c_meta, long long*flags){long long q=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(q<Q)flags[q]=(c_reason[q]==1 && c_meta[q*7+6]==0 && c_meta[q*7+3]>0 && c_meta[q*7+3]==c_meta[q*7+5]);}

__global__ void ncc_native_r20_region_diff(long long s_C, const long long* s_counts, const unsigned* s_producer, const unsigned char* s_live, const long long* s_rows, long long s_F, long long* m_count, unsigned* m_mir_status, long long m_O, long long* m_row_offsets, long long* m_row_order, long long* m_headers, long long* m_operands, const long long*old_n, const long long*old_order, const long long*old_ro, const long long*old_h, const long long*old_o, unsigned*changed, unsigned*bad){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=s_C)return;long long fn=ncc_dev_r20_region_difference(j,s_counts,s_producer,s_C,s_live,s_rows,s_F,m_count,m_mir_status,m_O,m_row_offsets,m_row_order,m_headers,m_operands,old_n,old_order,old_ro,old_h,old_o);if(fn==-2)ncc_ptx_atomic_or_u32(bad,1u);else if(fn>=0)ncc_ptx_atomic_or_u32(changed+fn,1u);}

__global__ void ncc_native_r20_fixed_check(const long long* s_counts, const unsigned* s_producer, long long s_C, long long s_P, const unsigned char* s_live, const long long* s_rows, const long long* s_args, const long long* s_mem, const long long* s_phi, const long long*good, const long long*bind, unsigned*bad){int j=threadIdx.x;if(j<72&&*good&&!ncc_dev_r20_fixed_binding(s_counts,s_producer,s_C,s_P,s_live,s_rows,s_args,s_mem,s_phi,bind+6*j))ncc_ptx_atomic_or_u32(bad,1u);}

__global__ void ncc_native_biasrelu(float *x,const float *bias,int rows,int n){int i=blockIdx.x*blockDim.x+threadIdx.x;if(i<rows*n){float z=x[i]+bias[i%rows];x[i]=z>0?z:0;}}

__global__ void ncc_native_locator_decision(const float*x,const float*b,int*result,int n){int i=blockIdx.x*blockDim.x+threadIdx.x;if(i<n){float z=x[i]+b[0];result[i]=((ncc_ptx_as_u32(z)&0x7f800000u)!=0x7f800000u)?(z>0?1:0):-1;}}

__global__ void ncc_native_selector_decision(const float*x,const float*b,int*result,int n){int i=blockIdx.x,t=threadIdx.x;if(i>=n)return;__shared__ float val[128];__shared__ int idx[128];__shared__ int bad[128];float best=-3.402823466e38f;int id=4395,err=0;
 for(int j=t;j<4395;j+=128){float z=x[i*4395+j]+b[j];if(!((ncc_ptx_as_u32(z)&0x7f800000u)!=0x7f800000u)){err=1;continue;}if(z>best||(z==best&&j<id)){best=z;id=j;}}
 val[t]=best;idx[t]=id;bad[t]=err;__syncthreads();for(int step=64;step;step/=2){if(t<step){if(val[t+step]>val[t]||(val[t+step]==val[t]&&idx[t+step]<idx[t])){val[t]=val[t+step];idx[t]=idx[t+step];}bad[t]|=bad[t+step];}__syncthreads();}if(!t)result[i]=bad[0]?-1:idx[0];}

__global__ void ncc_native_g15_keep(long long O,const long long*n,const int*take,int*keep){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=O)return;int k=j<*n;for(int d=0;d<4;d++)if(j>=d&&take[j-d]>=0)k=0;keep[j]=k;}

__global__ void ncc_native_g15_pack(long long O,const int*take,const int*keep,const int*prefix,const unsigned*stats,const long long*h,const long long*o,long long*dh,long long*do_){
 long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=O||!stats[3])return;long long total=prefix[O-1]+keep[O-1],dest=keep[j]?prefix[j]:total+j-prefix[j];ncc_dev_g15_edit_row(O,j,take,h,o,dh+16*dest,do_+14*dest);
}

__global__ void ncc_native_g15_commit(long long O,long long C,long long K,const int*keep,const int*prefix,const unsigned*stats,const long long*dh,const long long*do_,long long*h,long long*o,long long*ro,long long*bo,long long*n){
 long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(!stats[3])return;long long total=prefix[O-1]+keep[O-1];
 if(j<O){for(int k=0;k<16;k++)h[j*16+k]=dh[j*16+k];for(int k=0;k<14;k++)o[j*14+k]=do_[j*14+k];}
 if(j<=C){long long v=ro[j];ro[j]=v<=0?0:v>=O?total:prefix[v];}if(j<=K){long long v=bo[j];bo[j]=v<=0?0:v>=O?total:prefix[v];}if(j==0)*n=total;
}

__global__ void ncc_native_g15b_imm_drop(long long O,const int*take,const long long*idef,int*drop){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<O&&take[j]&&idef[j]<O)drop[idef[j]]=1;}

__global__ void ncc_native_g15b_imm_keep(long long O,const long long*n,const int*drop,int*keep){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j<O)keep[j]=j<*n&&!drop[j];}

__global__ void ncc_native_g15b_imm_pack(long long O,const int*take,const long long*ival,const int*keep,const int*prefix,const unsigned*stats,const long long*h,const long long*o,long long*dh,long long*do_){long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x;if(j>=O||!stats[3])return;long long total=prefix[O-1]+keep[O-1],dest=keep[j]?prefix[j]:total+j-prefix[j];for(int k=0;k<16;k++)dh[16*dest+k]=h[16*j+k];for(int k=0;k<14;k++)do_[14*dest+k]=o[14*j+k];if(take[j]){dh[16*dest]+=1;do_[14*dest+2]=4;do_[14*dest+3]=ival[j];}}

__global__ void ncc_native_g15_refs(long long s_C, const long long* s_counts, const unsigned* s_producer, long long s_P, const unsigned char* s_live, const long long* s_args, const long long* s_mem, const long long* s_call, const long long* s_phi, long long O, const long long*n, const unsigned*status, const long long*h, const long long*o, const long long*guard, unsigned*su, unsigned*mu, unsigned*prot, unsigned*defs){
 long long j=(long long)blockIdx.x*blockDim.x+threadIdx.x,V=3*s_C,ct=s_counts[0],np=s_counts[4];if(*s_producer||*status||ct<0||ct>s_C||np<0||np>s_P||*n<0||*n>O)return;
 if(j<ct&&s_live[j]){for(int k=0;k<32;k++)ncc_dev_g15_inc(su,s_args[32*j+k],s_C);ncc_dev_g15_inc(prot,s_mem[j],V);if(s_mem[j]>=0||s_call[j]>=0)ncc_dev_g15_inc(prot,j,V);}
 if(j<s_C&&guard&&guard[j])ncc_dev_g15_inc(prot,j,V);
 if(j<np){ncc_dev_g15_inc(prot,s_phi[3*j],V);ncc_dev_g15_inc(prot,s_phi[3*j+2],V);}
 if(j<*n){const long long*q=h+16*j,*p=o+14*j;long long d=q[11];ncc_dev_g15_inc(defs,d,V);for(int k=0;k<7;k++)if(p[2*k]==1&&(k||p[1]!=d||d<0))ncc_dev_g15_inc(mu,p[2*k+1],V);}
}

__global__ void ncc_native_ncc_g4b16c_keep_kernel(long long rows,const long long *count,const unsigned *drop,long long *keep){long long j=(long long)blockIdx.x*(long long)blockDim.x+(long long)threadIdx.x;if(j<rows)keep[j]=(j<count[0]&&!drop[j])?1:0;}
