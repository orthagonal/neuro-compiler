#include "runtime/gpu/native_ptx/launch.cuh"
#include <cuda_runtime.h>
#include <thrust/device_vector.h>
#include <thrust/host_vector.h>
#include <thrust/sort.h>
#include <thrust/fill.h>
#include <thrust/scan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "r9_allocate.h"
using I=E2I; static constexpr I INF=0x7fffffffffffffffLL;
static void r9_diag(const char*name,const void*d,size_t bytes){const char*dir=getenv("NCC_R9_DIAG_DIR");if(!dir||!*dir||!d||!bytes)return;if(cudaDeviceSynchronize()!=cudaSuccess)return;void*h=malloc(bytes);if(!h)return;if(cudaMemcpy(h,d,bytes,cudaMemcpyDeviceToHost)==cudaSuccess){char p[1024];if(snprintf(p,sizeof p,"%s\\%s.bin",dir,name)>0&&strlen(p)<sizeof p){FILE*f=fopen(p,"wb");if(f){fwrite(h,1,bytes,f);fclose(f);}}}free(h);}
struct R9Scratch{unsigned reserved,bad,present,possible;};
__device__ static void r9_or(unsigned*p,unsigned x){atomicOr(p,x);}
__device__ static I r9_min(I a,I b){return a<b?a:b;}
__device__ static I r9_max(I a,I b){return a>b?a:b;}
__device__ static I* r9_scan(I*a,I*b,I s,I e,int tid,int stride,bool rev,bool mn){for(I d=1;d<e-s;d*=2){for(I j=s+tid;j<e;j+=stride){I q=rev?j+d:j-d,x=a[j];if(q>=s&&q<e)x=mn?r9_min(x,a[q]):r9_max(x,a[q]);b[j]=x;}__syncthreads();I*t=a;a=b;b=t;}return a;}
__device__ static void r9_block(I s,I e,I V,I W,const I*st,const I*en,const I*up,I*h,const I*bank,const unsigned char*safe,const unsigned char*exc,const I*orig,const unsigned char*local,const I*inverse,const unsigned*active,I*a,I*b,unsigned char*cand,unsigned char*good,bool holes,bool vol,R9Scratch&sh,int tid,int stride){
 if(s==e){if(!tid)*good=1;return;}if(!tid)sh={0,0,0,0};__syncthreads();unsigned reserved=0;
 for(I w=tid;w<W;w+=stride){unsigned bits=active[w];for(int k=0;k<32;k++){I q=32*w+k;if(q>=V)break;I v=inverse?inverse[q]:q;if(v>=0&&v<V&&(bits&(1u<<k))&&!local[v]){I r=orig[v];if(r>=0&&r<32)reserved|=1u<<r;}}}if(reserved)r9_or(&sh.reserved,reserved);
 unsigned present=0,possible=0;for(I j=s+tid;j<e;j+=stride){I r=h[j];if(r>=0&&r<32)present|=1u<<r;else if(r==-1&&!exc[j]){if(bank[j]==0){possible|=(1u<<3)|(1u<<6)|(1u<<7)|(1u<<12)|(1u<<13)|(1u<<14)|(1u<<15);if(safe[j])possible|=(1u<<8)|(1u<<9);}if(bank[j]==1){possible|=0xffc00000u;if(safe[j])possible|=(1u<<20)|(1u<<21);}}}if(present)r9_or(&sh.present,present);if(possible)r9_or(&sh.possible,possible);__syncthreads();
 const int regs[21]={8,9,20,21,3,6,7,12,13,14,15,22,23,24,25,26,27,28,29,30,31};for(int ri=0;ri<21;ri++){if((ri<4&&!vol)||(ri>=4&&!holes))continue;int r=regs[ri];bool blocked=(sh.reserved&(1u<<r))!=0,occupied=(sh.present&(1u<<r))!=0,possible_here=!blocked&&(sh.possible&(1u<<r));if(!occupied&&!possible_here)continue;I*pre=a;if(possible_here){if(occupied)for(I j=s+tid;j<e;j+=stride)a[j]=h[j]==r?en[j]:-1;__syncthreads();pre=r9_scan(a,b,s,e,tid,stride,false,false);for(I j=s+tid;j<e;j+=stride){I q=up[j];bool can=h[j]==-1&&!exc[j]&&bank[j]==(r>=16)&&(ri>=4||safe[j]);if(q<s||q>=e){r9_or(&sh.bad,1);can=false;}else if(occupied)can=can&&pre[q]<st[j];cand[j]=can;}__syncthreads();for(I j=s+tid;j<e;j+=stride)a[j]=cand[j]?en[j]:INF;__syncthreads();I*suf=r9_scan(a,b,s,e,tid,stride,true,true);for(I j=s+tid;j<e;j+=stride)cand[j]=cand[j]&&en[j]<=suf[j];__syncthreads();for(I j=s+tid;j<e;j+=stride)a[j]=cand[j]?en[j]:-1;__syncthreads();pre=r9_scan(a,b,s,e,tid,stride,false,false);for(I j=s+tid;j<e;j+=stride)if(cand[j]&&(j==s||pre[j-1]<st[j]))h[j]=r;__syncthreads();}for(I j=s+tid;j<e;j+=stride)a[j]=h[j]==r?en[j]:-1;__syncthreads();pre=r9_scan(a,b,s,e,tid,stride,false,false);for(I j=s+tid;j<e;j+=stride)if(h[j]==r&&j>s&&pre[j-1]>=st[j])r9_or(&sh.bad,1);__syncthreads();}if(!tid)*good=sh.bad==0;}

/* Python's R9 binding first assigns dense IDs to defined virtuals.  Keep the
 * entire adapter on the device: the exclusive scan produces the same
 * cumsum(owner>=0)-1 mapping, while inverse maps compact rows back to the
 * original virtual IDs for gathering and the final scatter. */















static int r9_base_allocate(I V,I O,const I*headers,const I*count,const I*owner,const I*begin,const I*end,const I*bank,const I*home){thrust::device_vector<I>key(V),ids(V),endkey(V),candidate(V),existing(V),ordered_end(V),ordered_candidate(V),ordered_existing(V),prefix(V),suffix(V),temp(V);for(I pass=0;pass<20;pass++){NCC_NATIVE_LAUNCH(r9_base_prepare, ((unsigned)((V+127)/128)), (128), V,O,pass%10,headers,count,owner,begin,end,bank,home,thrust::raw_pointer_cast(key.data()),thrust::raw_pointer_cast(ids.data()),thrust::raw_pointer_cast(endkey.data()),thrust::raw_pointer_cast(candidate.data()),thrust::raw_pointer_cast(existing.data()));thrust::stable_sort_by_key(key.begin(),key.end(),ids.begin());NCC_NATIVE_LAUNCH(r9_base_order, ((unsigned)((V+127)/128)), (128), V,thrust::raw_pointer_cast(ids.data()),thrust::raw_pointer_cast(endkey.data()),thrust::raw_pointer_cast(candidate.data()),thrust::raw_pointer_cast(existing.data()),thrust::raw_pointer_cast(ordered_end.data()),thrust::raw_pointer_cast(ordered_candidate.data()),thrust::raw_pointer_cast(ordered_existing.data()));if(pass>=10){NCC_NATIVE_LAUNCH(r9_base_filter_values, ((unsigned)((V+127)/128)), (128), V,thrust::raw_pointer_cast(ids.data()),thrust::raw_pointer_cast(ordered_end.data()),thrust::raw_pointer_cast(ordered_candidate.data()),home,thrust::raw_pointer_cast(temp.data()));thrust::reverse(temp.begin(),temp.end());thrust::inclusive_scan(temp.begin(),temp.end(),temp.begin(),thrust::minimum<I>());thrust::reverse(temp.begin(),temp.end());NCC_NATIVE_LAUNCH(r9_base_filter_apply, ((unsigned)((V+127)/128)), (128), V,thrust::raw_pointer_cast(ids.data()),thrust::raw_pointer_cast(ordered_end.data()),thrust::raw_pointer_cast(ordered_candidate.data()),thrust::raw_pointer_cast(temp.data()),thrust::raw_pointer_cast(candidate.data()));}thrust::inclusive_scan(ordered_end.begin(),ordered_end.end(),prefix.begin(),thrust::maximum<I>());thrust::reverse(ordered_existing.begin(),ordered_existing.end());thrust::inclusive_scan(ordered_existing.begin(),ordered_existing.end(),ordered_existing.begin(),thrust::minimum<I>());thrust::reverse(ordered_existing.begin(),ordered_existing.end());thrust::copy(ordered_existing.begin(),ordered_existing.end(),suffix.begin());NCC_NATIVE_LAUNCH(r9_base_choose, ((unsigned)((V+127)/128)), (128), O,V,thrust::raw_pointer_cast(ids.data()),thrust::raw_pointer_cast(key.data()),thrust::raw_pointer_cast(prefix.data()),thrust::raw_pointer_cast(suffix.data()),thrust::raw_pointer_cast(endkey.data()),begin,owner,thrust::raw_pointer_cast(candidate.data()),(I*)home);}return cudaGetLastError();}




__global__ static void r9_run_block(I V,I W,const I*bound,const I*start,const I*stop,const I*up,I*home,const I*bank,const unsigned char*safe,const unsigned char*exc,const I*orig,const unsigned char*local,const I*inverse,const unsigned*active,I*a,I*b,unsigned char*cand,unsigned char*good,R9Scratch*scratch){I k=(I)blockIdx.x;r9_block(bound[k],bound[k+1],V,W,start,stop,up,home,bank,safe,exc,orig,local,inverse,active+k*W,a,b,cand,good+k,true,true,scratch[k],(int)threadIdx.x,(int)blockDim.x);}
/* Preserve the qualified transaction contract: homes are committed only when
 * every block's independent legality certificate passes. */


extern "C" int e17_r9_allocate(const E2Runtime*rt,I V,I K,I O,I W,const I*owner,const I*block,const I*begin,const I*end,const I*first,const I*last,const I*home,const I*bank,const I*li,const I*lo,const I*use,const I*defs,const I*eu,const I*phi,const I*counts,const I*headers,const I*operands,const I*count,I F,const I*rows,const unsigned char*live,const I*object_owner,const I*object_size,const I*width,I*scratch0,I*scratch1){
 (void)rt;(void)scratch0;(void)scratch1;if(V<1||K<1||O<1||W<1)return 1;cudaError_t e=cudaDeviceSynchronize();if(e!=cudaSuccess)return(int)e;if(getenv("NCC_ENABLE_PORTED_BASE")){int br=r9_base_allocate(V,O,headers,count,owner,begin,end,bank,home);if(br)return br;}
 /* The full-ID transaction is the previously qualified production path.  The
  * compact adapter is retained for differential diagnosis, but it must not be
  * selected by default until its generated machine code passes the executable
  * correctness gate.  NCC_USE_FULL_R9 remains an explicit alias for the
  * production path; NCC_USE_COMPACT_R9 opts into the experimental adapter. */
 if(!getenv("NCC_USE_COMPACT_R9")||getenv("NCC_USE_FULL_R9")){
 thrust::device_vector<I>key(V),ids(V),orig(V),start(V),stop(V),up(V),hs(V),bs(V),bound(K+1),aa(V),bb(V),packed(V),packed_scan(V),inverse(V);thrust::device_vector<unsigned char>local(V),safe(V),exc(V),ls(V),ss(V),es(V),cand(V),good(K);thrust::device_vector<unsigned>mark(V),active((size_t)K*W),cm_use((size_t)K*W),cm_defs((size_t)K*W),cm_eu((size_t)K*W),cm_li((size_t)K*W),cm_lo((size_t)K*W);
 cudaMemset(thrust::raw_pointer_cast(mark.data()),0,V*sizeof(unsigned));
 NCC_NATIVE_LAUNCH(r9_mark_phi, ((unsigned)((V+127)/128)), (128), V,phi,counts,V,thrust::raw_pointer_cast(mark.data()));
 NCC_NATIVE_LAUNCH(r9_compact_marks, ((unsigned)((V+127)/128)), (128), V,owner,thrust::raw_pointer_cast(packed_scan.data()));thrust::exclusive_scan(packed_scan.begin(),packed_scan.end(),packed_scan.begin());NCC_NATIVE_LAUNCH(r9_compact_finish, ((unsigned)((V+127)/128)), (128), V,owner,thrust::raw_pointer_cast(packed_scan.data()),thrust::raw_pointer_cast(packed.data()));thrust::fill(inverse.begin(),inverse.end(),V);NCC_NATIVE_LAUNCH(r9_compact_inverse, ((unsigned)((V+127)/128)), (128), V,V,thrust::raw_pointer_cast(packed.data()),owner,thrust::raw_pointer_cast(inverse.data()));
 thrust::fill(cm_use.begin(),cm_use.end(),0);thrust::fill(cm_defs.begin(),cm_defs.end(),0);thrust::fill(cm_eu.begin(),cm_eu.end(),0);thrust::fill(cm_li.begin(),cm_li.end(),0);thrust::fill(cm_lo.begin(),cm_lo.end(),0);
 NCC_NATIVE_LAUNCH(r9_compact_bits, ((unsigned)(((size_t)K*V+127)/128)), (128), K,V,W,W,thrust::raw_pointer_cast(inverse.data()),(const unsigned*)use,thrust::raw_pointer_cast(cm_use.data()));
 NCC_NATIVE_LAUNCH(r9_compact_bits, ((unsigned)(((size_t)K*V+127)/128)), (128), K,V,W,W,thrust::raw_pointer_cast(inverse.data()),(const unsigned*)defs,thrust::raw_pointer_cast(cm_defs.data()));
 NCC_NATIVE_LAUNCH(r9_compact_bits, ((unsigned)(((size_t)K*V+127)/128)), (128), K,V,W,W,thrust::raw_pointer_cast(inverse.data()),(const unsigned*)eu,thrust::raw_pointer_cast(cm_eu.data()));
 NCC_NATIVE_LAUNCH(r9_compact_bits, ((unsigned)(((size_t)K*V+127)/128)), (128), K,V,W,W,thrust::raw_pointer_cast(inverse.data()),(const unsigned*)li,thrust::raw_pointer_cast(cm_li.data()));
 NCC_NATIVE_LAUNCH(r9_compact_bits, ((unsigned)(((size_t)K*V+127)/128)), (128), K,V,W,W,thrust::raw_pointer_cast(inverse.data()),(const unsigned*)lo,thrust::raw_pointer_cast(cm_lo.data()));
 /* Python expands CFG liveness hulls with the dense IDs, not the sparse
  * resident virtual IDs.  Apply that same device-side hull before R9's
  * local transaction; this also makes the exported interval boundary exact. */
 NCC_NATIVE_LAUNCH(r9_compact_hulls, ((unsigned)((V+127)/128)), (128), V,K,W,W,owner,thrust::raw_pointer_cast(packed.data()),thrust::raw_pointer_cast(cm_li.data()),thrust::raw_pointer_cast(cm_lo.data()),first,last,(I*)begin,(I*)end,V);
 r9_diag("full_compact_li",thrust::raw_pointer_cast(cm_li.data()),(size_t)K*W*sizeof(unsigned));
 r9_diag("full_compact_lo",thrust::raw_pointer_cast(cm_lo.data()),(size_t)K*W*sizeof(unsigned));
 r9_diag("full_begin_after_hulls",begin,(size_t)V*sizeof(I));
 r9_diag("full_mark",thrust::raw_pointer_cast(mark.data()),(size_t)V*sizeof(unsigned));
 r9_diag("full_packed",thrust::raw_pointer_cast(packed.data()),(size_t)V*sizeof(I));
 NCC_NATIVE_LAUNCH(r9_prepare, ((unsigned)((V+127)/128)), (128), V,K,O,W,owner,block,begin,end,thrust::raw_pointer_cast(packed.data()),first,last,home,bank,thrust::raw_pointer_cast(cm_li.data()),thrust::raw_pointer_cast(cm_lo.data()),thrust::raw_pointer_cast(cm_use.data()),thrust::raw_pointer_cast(cm_defs.data()),thrust::raw_pointer_cast(cm_eu.data()),thrust::raw_pointer_cast(mark.data()),thrust::raw_pointer_cast(key.data()),thrust::raw_pointer_cast(ids.data()),thrust::raw_pointer_cast(orig.data()),thrust::raw_pointer_cast(local.data()),thrust::raw_pointer_cast(safe.data()),thrust::raw_pointer_cast(exc.data()),thrust::raw_pointer_cast(active.data()));
 r9_diag("full_local",thrust::raw_pointer_cast(local.data()),(size_t)V);
 r9_diag("full_active",thrust::raw_pointer_cast(active.data()),(size_t)K*W*sizeof(unsigned));
 if(!getenv("NCC_TEST_SKIP_REMAT_EXCLUDE"))NCC_NATIVE_LAUNCH(r9_exclude, ((unsigned)((V+127)/128)), (128), V,V/3,rows,live,owner,home,bank,width,object_size,object_owner,thrust::raw_pointer_cast(mark.data()),thrust::raw_pointer_cast(exc.data()));
 NCC_NATIVE_LAUNCH(r9_safe, ((unsigned)((V+127)/128)), (128), V,O,F,headers,operands,count,owner,begin,end,thrust::raw_pointer_cast(safe.data()));
 e=cudaGetLastError();if(e!=cudaSuccess)return(int)e;
 thrust::stable_sort_by_key(key.begin(),key.end(),ids.begin());NCC_NATIVE_LAUNCH(r9_bounds, ((unsigned)((K+1+127)/128)), (128), K,V,O,thrust::raw_pointer_cast(key.data()),thrust::raw_pointer_cast(bound.data()));NCC_NATIVE_LAUNCH(r9_gather, ((unsigned)((V+127)/128)), (128), V,O,thrust::raw_pointer_cast(ids.data()),thrust::raw_pointer_cast(key.data()),block,end,home,bank,thrust::raw_pointer_cast(local.data()),thrust::raw_pointer_cast(safe.data()),thrust::raw_pointer_cast(exc.data()),thrust::raw_pointer_cast(bound.data()),thrust::raw_pointer_cast(bound.data()+1),thrust::raw_pointer_cast(start.data()),thrust::raw_pointer_cast(stop.data()),thrust::raw_pointer_cast(up.data()),thrust::raw_pointer_cast(hs.data()),thrust::raw_pointer_cast(bs.data()),thrust::raw_pointer_cast(ls.data()),thrust::raw_pointer_cast(ss.data()),thrust::raw_pointer_cast(es.data()));thrust::device_vector<R9Scratch>scratch(K);thrust::fill(good.begin(),good.end(),0);r9_run_block<<<(unsigned)K,128>>>(V,W,thrust::raw_pointer_cast(bound.data()),thrust::raw_pointer_cast(start.data()),thrust::raw_pointer_cast(stop.data()),thrust::raw_pointer_cast(up.data()),thrust::raw_pointer_cast(hs.data()),thrust::raw_pointer_cast(bs.data()),thrust::raw_pointer_cast(ss.data()),thrust::raw_pointer_cast(es.data()),thrust::raw_pointer_cast(orig.data()),thrust::raw_pointer_cast(local.data()),thrust::raw_pointer_cast(inverse.data()),thrust::raw_pointer_cast(active.data()),thrust::raw_pointer_cast(aa.data()),thrust::raw_pointer_cast(bb.data()),thrust::raw_pointer_cast(cand.data()),thrust::raw_pointer_cast(good.data()),thrust::raw_pointer_cast(scratch.data()));e=cudaGetLastError();if(e!=cudaSuccess)return(int)e;NCC_NATIVE_LAUNCH(r9_commit, (1), (1), V,K,thrust::raw_pointer_cast(ids.data()),thrust::raw_pointer_cast(hs.data()),thrust::raw_pointer_cast(good.data()),(I*)home);e=cudaDeviceSynchronize();if(e!=cudaSuccess)return(int)e;return e==cudaSuccess?0:(int)e;
 } else {
 /* Match round9_allocate.allocate exactly.  The producer arrays remain in
  * original-ID space; only the R9 transaction uses the dense compact view. */
 I cap=V<O?V:O,Wc=(cap+31)/32;
 thrust::device_vector<I>packed(V),packed_scan(V),inverse(cap),cowner(cap),cblock(cap),cbegin(cap),cend(cap),chome(cap),cbank(cap),cphi((size_t)V*3),key(cap),ids(cap),orig(cap),start(cap),stop(cap),up(cap),hs(cap),bs(cap),bound(K+1),aa(cap),bb(cap);
 thrust::device_vector<unsigned char>local(cap),safe(cap),exc(cap),ls(cap),ss(cap),es(cap),cand(cap),good(K),exc_full(V);
 thrust::device_vector<unsigned>mark(V),markc(cap),active((size_t)K*Wc),cm_use((size_t)K*Wc),cm_defs((size_t)K*Wc),cm_eu((size_t)K*Wc),cm_li((size_t)K*Wc),cm_lo((size_t)K*Wc);
 cudaMemset(thrust::raw_pointer_cast(mark.data()),0,V*sizeof(unsigned));
 NCC_NATIVE_LAUNCH(r9_mark_phi, ((unsigned)((V+127)/128)), (128), V,phi,counts,V,thrust::raw_pointer_cast(mark.data()));
 if(!getenv("NCC_TEST_SKIP_REMAT_EXCLUDE"))NCC_NATIVE_LAUNCH(r9_exclude, ((unsigned)((V+127)/128)), (128), V,V/3,rows,live,owner,home,bank,width,object_size,object_owner,thrust::raw_pointer_cast(mark.data()),thrust::raw_pointer_cast(exc_full.data()));
 else cudaMemset(thrust::raw_pointer_cast(exc_full.data()),0,V*sizeof(unsigned char));
 NCC_NATIVE_LAUNCH(r9_compact_marks, ((unsigned)((V+127)/128)), (128), V,owner,thrust::raw_pointer_cast(packed_scan.data()));
 thrust::exclusive_scan(packed_scan.begin(),packed_scan.end(),packed_scan.begin());
 NCC_NATIVE_LAUNCH(r9_compact_finish, ((unsigned)((V+127)/128)), (128), V,owner,thrust::raw_pointer_cast(packed_scan.data()),thrust::raw_pointer_cast(packed.data()));
 thrust::fill(inverse.begin(),inverse.end(),V);
 NCC_NATIVE_LAUNCH(r9_compact_inverse, ((unsigned)((V+127)/128)), (128), V,cap,thrust::raw_pointer_cast(packed.data()),owner,thrust::raw_pointer_cast(inverse.data()));
 NCC_NATIVE_LAUNCH(r9_compact_i64, ((unsigned)((cap+127)/128)), (128), cap,V,thrust::raw_pointer_cast(inverse.data()),owner,thrust::raw_pointer_cast(cowner.data()),-1);
 NCC_NATIVE_LAUNCH(r9_compact_i64, ((unsigned)((cap+127)/128)), (128), cap,V,thrust::raw_pointer_cast(inverse.data()),block,thrust::raw_pointer_cast(cblock.data()),-1);
 NCC_NATIVE_LAUNCH(r9_compact_i64, ((unsigned)((cap+127)/128)), (128), cap,V,thrust::raw_pointer_cast(inverse.data()),begin,thrust::raw_pointer_cast(cbegin.data()),INF);
 NCC_NATIVE_LAUNCH(r9_compact_i64, ((unsigned)((cap+127)/128)), (128), cap,V,thrust::raw_pointer_cast(inverse.data()),end,thrust::raw_pointer_cast(cend.data()),0);
 NCC_NATIVE_LAUNCH(r9_compact_i64, ((unsigned)((cap+127)/128)), (128), cap,V,thrust::raw_pointer_cast(inverse.data()),home,thrust::raw_pointer_cast(chome.data()),-2);
 NCC_NATIVE_LAUNCH(r9_compact_i64, ((unsigned)((cap+127)/128)), (128), cap,V,thrust::raw_pointer_cast(inverse.data()),bank,thrust::raw_pointer_cast(cbank.data()),0);
 thrust::device_vector<unsigned char>exc_compact(cap);
 NCC_NATIVE_LAUNCH(r9_compact_phi, ((unsigned)((V+127)/128)), (128), V,cap,thrust::raw_pointer_cast(packed.data()),counts,phi,thrust::raw_pointer_cast(cphi.data()));
 cudaMemset(thrust::raw_pointer_cast(markc.data()),0,cap*sizeof(unsigned));
  cudaMemset(thrust::raw_pointer_cast(cm_use.data()),0,(size_t)K*Wc*sizeof(unsigned));cudaMemset(thrust::raw_pointer_cast(cm_defs.data()),0,(size_t)K*Wc*sizeof(unsigned));cudaMemset(thrust::raw_pointer_cast(cm_eu.data()),0,(size_t)K*Wc*sizeof(unsigned));cudaMemset(thrust::raw_pointer_cast(cm_li.data()),0,(size_t)K*Wc*sizeof(unsigned));cudaMemset(thrust::raw_pointer_cast(cm_lo.data()),0,(size_t)K*Wc*sizeof(unsigned));
 NCC_NATIVE_LAUNCH(r9_mark_phi, ((unsigned)((cap+127)/128)), (128), cap,thrust::raw_pointer_cast(cphi.data()),counts,cap,thrust::raw_pointer_cast(markc.data()));
 /* The liveness tensors already use the compact IDs produced by the native
  * resident allocator.  Re-indexing them through inverse[] would turn a
  * compact bitset back into sparse-ID space and drops reservations such as
  * the R14/R6 blockers observed in the Python reference. */
 thrust::copy((const unsigned*)use,(const unsigned*)use+(size_t)K*Wc,cm_use.begin());
 thrust::copy((const unsigned*)defs,(const unsigned*)defs+(size_t)K*Wc,cm_defs.begin());
 thrust::copy((const unsigned*)eu,(const unsigned*)eu+(size_t)K*Wc,cm_eu.begin());
 thrust::copy((const unsigned*)li,(const unsigned*)li+(size_t)K*Wc,cm_li.begin());
 thrust::copy((const unsigned*)lo,(const unsigned*)lo+(size_t)K*Wc,cm_lo.begin());
 r9_diag("compact_use",thrust::raw_pointer_cast(cm_use.data()),(size_t)K*Wc*sizeof(unsigned));r9_diag("compact_defs",thrust::raw_pointer_cast(cm_defs.data()),(size_t)K*Wc*sizeof(unsigned));r9_diag("compact_eu",thrust::raw_pointer_cast(cm_eu.data()),(size_t)K*Wc*sizeof(unsigned));r9_diag("compact_li",thrust::raw_pointer_cast(cm_li.data()),(size_t)K*Wc*sizeof(unsigned));r9_diag("compact_lo",thrust::raw_pointer_cast(cm_lo.data()),(size_t)K*Wc*sizeof(unsigned));
 /* Python round9_allocate gathers the original interval endpoints.  The
  * compact liveness masks are used only by local_mask/block reservations;
  * widening begin/end to CFG hulls changes the qualified candidate set. */
 NCC_NATIVE_LAUNCH(r9_compact_i64, ((unsigned)((cap+127)/128)), (128), cap,V,thrust::raw_pointer_cast(inverse.data()),begin,thrust::raw_pointer_cast(cbegin.data()),INF);
 NCC_NATIVE_LAUNCH(r9_compact_i64, ((unsigned)((cap+127)/128)), (128), cap,V,thrust::raw_pointer_cast(inverse.data()),end,thrust::raw_pointer_cast(cend.data()),0);
 e=cudaGetLastError();if(e!=cudaSuccess)return(int)e;
 /* Byte masks are gathered by the same inverse map without a host copy. */
 NCC_NATIVE_LAUNCH(r9_compact_u8, ((unsigned)((cap+127)/128)), (128), cap,V,thrust::raw_pointer_cast(inverse.data()),thrust::raw_pointer_cast(exc_full.data()),thrust::raw_pointer_cast(exc_compact.data()),0);
 NCC_NATIVE_LAUNCH(r9_prepare, ((unsigned)((cap+127)/128)), (128), cap,K,O,Wc,thrust::raw_pointer_cast(cowner.data()),thrust::raw_pointer_cast(cblock.data()),thrust::raw_pointer_cast(cbegin.data()),thrust::raw_pointer_cast(cend.data()),nullptr,first,last,thrust::raw_pointer_cast(chome.data()),thrust::raw_pointer_cast(cbank.data()),thrust::raw_pointer_cast(cm_li.data()),thrust::raw_pointer_cast(cm_lo.data()),thrust::raw_pointer_cast(cm_use.data()),thrust::raw_pointer_cast(cm_defs.data()),thrust::raw_pointer_cast(cm_eu.data()),thrust::raw_pointer_cast(markc.data()),thrust::raw_pointer_cast(key.data()),thrust::raw_pointer_cast(ids.data()),thrust::raw_pointer_cast(orig.data()),thrust::raw_pointer_cast(local.data()),thrust::raw_pointer_cast(safe.data()),thrust::raw_pointer_cast(exc.data()),thrust::raw_pointer_cast(active.data()));
 thrust::copy(exc_compact.begin(),exc_compact.end(),exc.begin());
 r9_diag("compact_packed",thrust::raw_pointer_cast(packed.data()),(size_t)V*sizeof(I));r9_diag("compact_owner",thrust::raw_pointer_cast(cowner.data()),(size_t)cap*sizeof(I));r9_diag("compact_block",thrust::raw_pointer_cast(cblock.data()),(size_t)cap*sizeof(I));r9_diag("compact_begin",thrust::raw_pointer_cast(cbegin.data()),(size_t)cap*sizeof(I));r9_diag("compact_end",thrust::raw_pointer_cast(cend.data()),(size_t)cap*sizeof(I));r9_diag("compact_home",thrust::raw_pointer_cast(chome.data()),(size_t)cap*sizeof(I));r9_diag("compact_bank",thrust::raw_pointer_cast(cbank.data()),(size_t)cap*sizeof(I));r9_diag("compact_local",thrust::raw_pointer_cast(local.data()),(size_t)cap);r9_diag("compact_safe",thrust::raw_pointer_cast(safe.data()),(size_t)cap);r9_diag("compact_exclude",thrust::raw_pointer_cast(exc.data()),(size_t)cap);r9_diag("compact_active",thrust::raw_pointer_cast(active.data()),(size_t)K*Wc*sizeof(unsigned));
 NCC_NATIVE_LAUNCH(r9_safe, ((unsigned)((cap+127)/128)), (128), cap,O,F,headers,operands,count,thrust::raw_pointer_cast(cowner.data()),thrust::raw_pointer_cast(cbegin.data()),thrust::raw_pointer_cast(cend.data()),thrust::raw_pointer_cast(safe.data()));
 e=cudaGetLastError();if(e!=cudaSuccess)return(int)e;
 thrust::stable_sort_by_key(key.begin(),key.end(),ids.begin());NCC_NATIVE_LAUNCH(r9_bounds, ((unsigned)((K+1+127)/128)), (128), K,cap,O,thrust::raw_pointer_cast(key.data()),thrust::raw_pointer_cast(bound.data()));NCC_NATIVE_LAUNCH(r9_gather, ((unsigned)((cap+127)/128)), (128), cap,O,thrust::raw_pointer_cast(ids.data()),thrust::raw_pointer_cast(key.data()),thrust::raw_pointer_cast(cblock.data()),thrust::raw_pointer_cast(cend.data()),thrust::raw_pointer_cast(chome.data()),thrust::raw_pointer_cast(cbank.data()),thrust::raw_pointer_cast(local.data()),thrust::raw_pointer_cast(safe.data()),thrust::raw_pointer_cast(exc.data()),thrust::raw_pointer_cast(bound.data()),thrust::raw_pointer_cast(bound.data()+1),thrust::raw_pointer_cast(start.data()),thrust::raw_pointer_cast(stop.data()),thrust::raw_pointer_cast(up.data()),thrust::raw_pointer_cast(hs.data()),thrust::raw_pointer_cast(bs.data()),thrust::raw_pointer_cast(ls.data()),thrust::raw_pointer_cast(ss.data()),thrust::raw_pointer_cast(es.data()));thrust::device_vector<R9Scratch>scratch(K);thrust::fill(good.begin(),good.end(),0);r9_diag("sorted_bounds",thrust::raw_pointer_cast(bound.data()),(size_t)(K+1)*sizeof(I));r9_diag("sorted_start",thrust::raw_pointer_cast(start.data()),(size_t)cap*sizeof(I));r9_diag("sorted_end",thrust::raw_pointer_cast(stop.data()),(size_t)cap*sizeof(I));r9_diag("sorted_upper",thrust::raw_pointer_cast(up.data()),(size_t)cap*sizeof(I));r9_diag("sorted_home",thrust::raw_pointer_cast(hs.data()),(size_t)cap*sizeof(I));r9_diag("sorted_bank",thrust::raw_pointer_cast(bs.data()),(size_t)cap*sizeof(I));r9_diag("sorted_safe",thrust::raw_pointer_cast(ss.data()),(size_t)cap);r9_diag("sorted_exclude",thrust::raw_pointer_cast(es.data()),(size_t)cap);r9_diag("sorted_original",thrust::raw_pointer_cast(orig.data()),(size_t)cap*sizeof(I));r9_diag("sorted_local",thrust::raw_pointer_cast(ls.data()),(size_t)cap);r9_diag("sorted_active",thrust::raw_pointer_cast(active.data()),(size_t)K*Wc*sizeof(unsigned));r9_run_block<<<(unsigned)K,128>>>(cap,Wc,thrust::raw_pointer_cast(bound.data()),thrust::raw_pointer_cast(start.data()),thrust::raw_pointer_cast(stop.data()),thrust::raw_pointer_cast(up.data()),thrust::raw_pointer_cast(hs.data()),thrust::raw_pointer_cast(bs.data()),thrust::raw_pointer_cast(ss.data()),thrust::raw_pointer_cast(es.data()),thrust::raw_pointer_cast(orig.data()),thrust::raw_pointer_cast(ls.data()),nullptr,thrust::raw_pointer_cast(active.data()),thrust::raw_pointer_cast(aa.data()),thrust::raw_pointer_cast(bb.data()),thrust::raw_pointer_cast(cand.data()),thrust::raw_pointer_cast(good.data()),thrust::raw_pointer_cast(scratch.data()));e=cudaGetLastError();if(e!=cudaSuccess)return(int)e;NCC_NATIVE_LAUNCH(r9_commit, (1), (1), cap,K,thrust::raw_pointer_cast(ids.data()),thrust::raw_pointer_cast(hs.data()),thrust::raw_pointer_cast(good.data()),thrust::raw_pointer_cast(chome.data()));NCC_NATIVE_LAUNCH(r9_compact_home, ((unsigned)((V+127)/128)), (128), V,cap,thrust::raw_pointer_cast(packed.data()),owner,thrust::raw_pointer_cast(chome.data()),(I*)home);e=cudaDeviceSynchronize();return e==cudaSuccess?0:(int)e;
 r9_diag("sorted_bounds",thrust::raw_pointer_cast(bound.data()),(size_t)(K+1)*sizeof(I));r9_diag("sorted_start",thrust::raw_pointer_cast(start.data()),(size_t)cap*sizeof(I));r9_diag("sorted_end",thrust::raw_pointer_cast(stop.data()),(size_t)cap*sizeof(I));r9_diag("sorted_upper",thrust::raw_pointer_cast(up.data()),(size_t)cap*sizeof(I));r9_diag("sorted_home",thrust::raw_pointer_cast(hs.data()),(size_t)cap*sizeof(I));r9_diag("sorted_bank",thrust::raw_pointer_cast(bs.data()),(size_t)cap*sizeof(I));r9_diag("sorted_safe",thrust::raw_pointer_cast(ss.data()),(size_t)cap);r9_diag("sorted_exclude",thrust::raw_pointer_cast(es.data()),(size_t)cap);r9_diag("sorted_original",thrust::raw_pointer_cast(orig.data()),(size_t)cap*sizeof(I));r9_diag("sorted_local",thrust::raw_pointer_cast(ls.data()),(size_t)cap);r9_diag("sorted_active",thrust::raw_pointer_cast(active.data()),(size_t)K*Wc*sizeof(unsigned));
}
}
