/* R4 pilot: GPU-only proposal and transaction. CPU mode is qualification only. */
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#ifdef __CUDACC__
#define XR_DATA static __device__ const
#define XR_FN static __device__
#define XR_KERNEL extern "C" __global__
#define LANE ((I)blockIdx.x*blockDim.x+threadIdx.x)
#else
#define XR_DATA static const
#define XR_FN static
#define XR_KERNEL extern "C"
static long long test_lane;
#define LANE test_lane
#endif
typedef long long I; typedef unsigned long long W; typedef unsigned char U8;
static_assert(sizeof(I)==8 && sizeof(float)==4,"native ABI");
#include "graph.h"
#include "generated/isel.inc"
XR_FN int mapop(I o){switch(o){case 7:return 3;case 8:return 4;case 9:return 5;case 14:return 6;case 15:return 7;case 16:return 8;case 17:return 9;case 19:return 10;case 18:return 11;default:return 0;}}
namespace rotcheck {
#include "rotate_core.h"
}
struct RotRecipe {int id,w,root,lhs,rhs,a,b,dir,k;};
#include "generated/rotate.inc"
XR_FN int isel_site(I i,I n,const I*r,const I*a,const U8*l){auto s=rotcheck::inspect(n,(const rotcheck::I*)r,(const rotcheck::I*)a,l,i);if(!s.valid||!mapop(s.op0)||!mapop(s.op1)||!mapop(s.op2))return -1;pg::Graph g={};g.w=s.w;int x=pg::leaf(g,1,0),c=pg::leaf(g,2,s.a),u=pg::binary(g,mapop(s.op1),x,c);int y=pg::leaf(g,1,s.same?0:1),b=pg::leaf(g,2,s.b),v=pg::binary(g,mapop(s.op2),y,b);g.root=pg::binary(g,mapop(s.op0),u,v);float f[1024],z;pg::pack(g,f);int id=isel_predict(f,&z);if(!(z>0)||!s.same)return -1;for(int j=0;j<7;j++){const RotRecipe&t=rot_recipes[j];if(t.id==id&&t.w==s.w&&t.root==s.op0&&t.lhs==s.op1&&t.rhs==s.op2&&t.a==s.a&&t.b==s.b)return id;}return -1;}
// New opcode is deliberately outside the frozen MIR and x86 opcode spaces.
// Win64 only. No mutation of SSA; certified single-use MIR nodes are erased
// before liveness. Frozen lower/encode kernels remain byte-identical.
#define ROT 139LL
#define TAG (-160001LL)
#define FL (1LL<<32)
#ifdef __CUDACC__
#define BATCH ((I)blockIdx.y)
#else
#define BATCH 0LL
#endif
XR_FN void statadd(I*x,I v){
#ifdef __CUDACC__
 atomicAdd((unsigned long long*)x,(unsigned long long)v);
#else
 *x+=v;
#endif
}
XR_FN I mirdef(I m,const I*h,I v){I d=-1;for(I j=0;j<m;j++)if(h[16*j+11]==v){if(d>=0)return -1;d=j;}return d;}
XR_FN bool onlymir(I m,const I*h,const I*o,I v){int n=0;for(I j=0;j<m;j++)for(int k=0;k<7;k++)if(o[14*j+2*k]==1&&o[14*j+2*k+1]==v&&!(k==0&&h[16*j+11]==v)){if(++n>1)return false;}return n==1;}
XR_FN bool onlyssa(I n,const I*a,const U8*l,const I*mem,I p,const I*phi,I v){int c=0;for(I j=0;j<n;j++)if(l[j]){for(int k=0;k<32;k++)if(a[j*32+k]==v&&++c>1)return false;if(mem[j]==v&&++c>1)return false;}for(I j=0;j<p;j++){I d=phi[3*j];if(d<0||d>=n)return false;if(l[d]&&phi[3*j+2]==v&&++c>1)return false;}return c==1;}
XR_FN bool flags_dead(I m,const I*h,I j){I f=h[16*j+5],b=h[16*j+4];for(I k=j+1;k<m;k++){if(h[16*k+5]!=f||h[16*k+4]!=b)return false;if(h[16*k+14]&FL)return false;if(h[16*k+15]&FL)return true;}return false;}
XR_FN bool exactrow(const I*h,const I*o,I j,I v,I w,I f,I b,I code,I src,I rhs,I implicit){const I*z=h+16*j,*a=o+14*j;if(z[0]!=code||z[1]!=w||z[2]!=v||z[3]||z[4]!=b||z[5]!=f||z[10]!=64||z[11]!=v||z[14]!=implicit||z[15]!=FL||a[0]!=1||a[1]!=v||a[2]!=1||a[3]!=src||a[4]!=1||a[5]!=rhs)return false;for(int k=6;k<14;k++)if(a[k])return false;return true;}
XR_FN bool effectfree(I x,const I*mem,const I*call,const I*target){return mem[x]==-1&&call[x]==-1&&target[2*x]==-1&&target[2*x+1]==-1;}
// One lane per SSA root. All candidate reads are immutable; the subsequent
// commit has disjoint write sets because each shift has exactly one user and
// roots are OR operations, never another candidate's deleted shift.
XR_KERNEL void ncc_r16_rotate_plan(I C,I O,I P,const I*counts,const I*r,const I*a,const U8*l,const I*mem,const I*call,const I*target,const I*phi,const unsigned*prod,const unsigned*ms,const I*mc,const I*h,const I*o,I*root,I*left,I*right,I*input,I*imm,I*stats){I i=LANE;if(i>=C)return;root[i]=-1;if(BATCH||*prod||*ms||counts[0]<0||counts[0]>C||counts[4]<0||counts[4]>P||*mc<0||*mc>O||i>=counts[0]||!l[i])return;I n=counts[0],m=*mc;int id=isel_site(i,n,r,a,l);if(id<0)return;statadd(stats,1);auto s=rotcheck::inspect(n,(const rotcheck::I*)r,(const rotcheck::I*)a,l,i);const RotRecipe*t=nullptr;for(int z=0;z<7;z++)if(rot_recipes[z].id==id)t=rot_recipes+z;if(!t||t->dir||!s.valid||!s.same||!effectfree(i,mem,call,target)||!effectfree(s.lhs,mem,call,target)||!effectfree(s.rhs,mem,call,target))return;
 I j=mirdef(m,h,s.lhs),k=mirdef(m,h,s.rhs),u=mirdef(m,h,i),f=r[7*i+3],b=r[7*i+2];if(j<0||k<0||u<0||j==k||j>=u||k>=u)return;
 if(!exactrow(h,o,j,s.lhs,s.w,f,b,94,s.input,a[32*s.lhs+1],2)||!exactrow(h,o,k,s.rhs,s.w,f,b,96,s.input,a[32*s.rhs+1],2)||!exactrow(h,o,u,i,s.w,f,b,s.w==32?58:71,s.lhs,s.rhs,0))return;
 if(!onlymir(m,h,o,s.lhs)||!onlymir(m,h,o,s.rhs)||!onlyssa(n,a,l,mem,counts[4],phi,s.lhs)||!onlyssa(n,a,l,mem,counts[4],phi,s.rhs)||!flags_dead(m,h,j)||!flags_dead(m,h,k)||!flags_dead(m,h,u))return;
 root[i]=u;left[i]=j;right[i]=k;input[i]=s.input;imm[i]=t->k;statadd(stats+1,1);}
XR_FN void erase(I*h,I*a){h[0]=2;h[10]=0;h[11]=-1;h[14]=h[15]=0;for(int k=0;k<14;k++)a[k]=0;}
XR_KERNEL void ncc_r16_rotate_commit(I C,const I*root,const I*left,const I*right,const I*input,const I*imm,I*h,I*o,I*stats){I i=LANE;if(i>=C||root[i]<0)return;I u=root[i];I*z=h+16*u,*a=o+14*u;z[0]=ROT;z[14]=0;a[2]=1;a[3]=input[i];a[4]=4;a[5]=imm[i];erase(h+16*left[i],o+14*left[i]);erase(h+16*right[i],o+14*right[i]);statadd(stats+2,1);}
XR_FN void fail(unsigned*p){
#ifdef __CUDACC__
 atomicOr(p,2u);
#else
 *p|=2u;
#endif
}
// Temporary descriptor for the frozen count/write lowerer. It emits exactly
// one register-register-immediate IMUL row with the same tied register and
// immediate. Restore the physical opcode before ANY subsequent optimizer.
XR_KERNEL void ncc_r16_lower_mask(I N,I H,const I*pc,I*ph,const I*pa,const U8*valid,unsigned*err){I i=LANE,b=BATCH;if(i>=N||!valid[b]||i>=pc[b])return;I*z=ph+(b*H+i)*16;const I*a=pa+(b*H+i)*14;if(z[0]!=ROT)return;if((z[1]!=32&&z[1]!=64)||z[13]!=-1||a[0]!=2||a[2]!=2||a[1]!=a[3]||a[1]<0||a[1]>15||a[1]==4||a[4]!=4||a[5]<=0||a[5]>=z[1]){fail(err+b);return;}z[0]=z[1]==32?56:69;z[13]=TAG;}
XR_KERNEL void ncc_r16_lower_restore(I N,I H,I M,const I*pc,I*ph,const I*pa,const I*rowmap,const I*nc,I*h,I*a,const U8*valid,unsigned*err){I i=LANE,b=BATCH;if(i>=N||!valid[b]||i>=pc[b])return;I*z=ph+(b*H+i)*16;if(z[13]!=TAG)return;z[0]=ROT;z[13]=-1;const I*o=pa+(b*H+i)*14;I j=rowmap[b*(N+1)+i];if(j<0||j>=nc[b]||j>=M){fail(err+b);return;}I*q=h+(b*M+j)*8,*v=a+(b*M+j)*21;
 // X_imul = 42 (asserted against archive by installer). Exact descriptors only.
 if(q[0]!=42||q[2]!=i||q[7]!=i||q[3]||q[4]!=-1||q[5]||q[6]!=-1||v[0]!=1||v[7]!=1||v[14]!=2||v[1]!=o[1]||v[8]!=o[1]||v[2]!=z[1]||v[9]!=z[1]||v[19]!=o[5]){fail(err+b);return;}
 q[0]=ROT;for(int k=0;k<7;k++)v[7+k]=v[14+k];for(int k=14;k<21;k++)v[k]=0;v[17]=-1;v[18]=1;v[20]=-1;}
// At encoder input only, mask the extension opcode as an empty row. The
// original encoder initializes its ordinary no-relocation fields. Then write
// the certified ROL encoding and restore the header before layout/relaxation.
XR_KERNEL void ncc_r16_encode_mask(I M,const I*nc,I*h,const U8*valid){I i=LANE,b=BATCH;if(i>=M||!valid[b]||i>=nc[b])return;I*q=h+(b*M+i)*8;if(q[0]==ROT&&q[6]==-1){q[0]=-1;q[6]=TAG;}}
XR_KERNEL void ncc_r16_encode_restore(I M,const I*nc,I*h,const I*a,const U8*valid,U8*wide,U8*shorter,I*ll,I*sl,unsigned*err,int*cursor){I i=LANE,b=BATCH;if(i>=M||!valid[b]||i>=nc[b])return;I j=b*M+i,*q=h+j*8;if(q[6]!=TAG)return;q[0]=ROT;q[6]=-1;const I*v=a+j*21;if(q[3]||q[4]!=-1||q[5]||v[0]!=1||v[7]!=2||v[14]||v[1]<0||v[1]>15||v[19]||v[13]!=-1){fail(err+b);return;}U8 bytes[15]={0};int n=rotcheck::encode_rotate((int)v[2],0,(int)v[12],(int)v[1],1,bytes);if(!n){fail(err+b);return;}for(int k=0;k<15;k++)wide[j*15+k]=shorter[j*15+k]=bytes[k];ll[j]=sl[j]=n;cursor[j]=n;}
XR_KERNEL void ncc_r16_rotate_changed(I M,I F,const I*nc,const I*h,const U8*valid,I*changed){I i=LANE,b=BATCH;if(b||i>=M||!*valid||i>=*nc)return;const I*q=h+i*8;if(q[0]!=ROT||q[1]<0||q[1]>=F)return;
#ifdef __CUDACC__
 atomicExch((unsigned long long*)(changed+q[1]),1ULL);
#else
 changed[q[1]]=1;
#endif
}
XR_KERNEL void ncc_r16_rotate_report(const I*stats){if(!LANE&&!BATCH)printf("R16 ISEL proposed=%lld certified=%lld committed=%lld\n",stats[0],stats[1],stats[2]);}
#ifndef __CUDACC__
extern "C" void r16_lane(I i){test_lane=i;}
#endif
#include "generated/mir.inc"
#include "generated/regalloc.inc"
// Exact normalized source-shape equality comes from the existing R11
// preparation and match kernels. Independent permutation legality is cert.
// Legacy R11 proposal stays unchanged if the new network abstains.
XR_KERNEL void ncc_r16_mir_select(I S,I N,const I*cnt,const I*compat,const I*cert,const unsigned*bad,I*proposal,I*flags,I*stats){I s=LANE;if(s>=S)return;flags[s]=0;if(cnt[s]!=N||bad[s])return;int shape=0;for(int k=1;k<18;k++)if(compat[s*18+k]){if(!shape)shape=k;else for(int i=0;i<1024;i++)if(mir_shapes[1024*shape+i]!=mir_shapes[1024*k+i])return;}if(!shape)return;statadd(stats,1);float z;int id=mir_predict(mir_shapes+1024*shape,&z);if(!(z>0))return;int k=mir_map[id];if(k<=0||k>=18||!compat[s*18+k]||!cert[s*18+k])return;proposal[s]=k;flags[s]=k;statadd(stats+1,1);}
XR_KERNEL void ncc_r16_mir_commits(I S,const I*flags,const I*pick,I*stats){I s=LANE;if(s<S&&flags[s]>0&&flags[s]==pick[s])statadd(stats+2,1);}
XR_KERNEL void ncc_r16_mir_report(const I*stats){if(!LANE&&!BATCH)printf("R16 MIR exact_shapes=%lld selected=%lld picked=%lld\n",stats[0],stats[1],stats[2]);}
// Native RegAlloc diagnostic: an honest source-only tied-value graph. The
// R13 RegAlloc output IDs are teacher snapshots, NOT executable Win64 IDs.
// No home is changed. Features intentionally include current home and
// liveness; this is a new native input distribution, not a parity claim.
XR_FN void ra_feature(float*x,I code,I w,I src,I dst,const I*begin,const I*end,const I*home){for(int i=0;i<1024;i++)x[i]=0;const char*op="native_tied";pg::tok(x,1,"abi","win64");pg::tok(x,1,"substage","pre_ra");pg::tok(x,1,"size",3);pg::tok(x,2,"root",op,(int)w);pg::tok(x,1,"node",op,(int)w,true);pg::tok(x,1,"position",0,op,(int)w);pg::tok(x,1,"attr",op,"native_opcode",(int)code,true);pg::tok(x,1,"positionattr",0,"native_opcode",(int)code);I v[2]={src,dst};I base=begin[src]<begin[dst]?begin[src]:begin[dst];for(int k=0;k<2;k++){int j=k+1;pg::tok(x,1,"node","register",(int)w,false);pg::tok(x,1,"position",j,"register",(int)w);pg::tok(x,1,"attr","register","port",k,false);pg::tok(x,1,"positionattr",j,"port",k);pg::tok(x,1,"attr","register","physical",false,false);pg::tok(x,1,"positionattr",j,"physical",false);pg::tok(x,1,"attr","register","first",(pg::U)(begin[v[k]]-base),false);pg::tok(x,1,"positionattr",j,"first",(pg::U)(begin[v[k]]-base));pg::tok(x,1,"attr","register","last",(pg::U)(end[v[k]]-base),false);pg::tok(x,1,"positionattr",j,"last",(pg::U)(end[v[k]]-base));if(home[v[k]]>=0){pg::tok(x,1,"attr","register","home",(pg::U)home[v[k]],false);pg::tok(x,1,"positionattr",j,"home",(pg::U)home[v[k]]);}else{pg::tok(x,1,"attr","register","home","spill",false);pg::tok(x,1,"positionattr",j,"home","spill");}}
 pg::tok(x,1,"edge","register",op,"read",0,false,true);pg::tok(x,1,"edge-position",1,0,"read",0);pg::tok(x,1,"edge",op,"register","write",0,true,false);pg::tok(x,1,"edge-position",0,2,"write",0);pg::Text t={{0},0};pg::raw(t,"[\"rootpath\",[[\"read\",0,\"register\",");pg::num(t,w);pg::raw(t,"]]]");pg::add(x,t,2);float norm=0;for(int k=0;k<1024;k++)norm+=x[k]*x[k];float s=8.0f/fmaxf(1.0f,sqrtf(norm));for(int k=0;k<1024;k++)x[k]*=s;}
XR_KERNEL void ncc_r16_ra_probe(I O,I V,const I*count,const I*h,const I*a,const I*owner,const I*bank,const I*width,const I*begin,const I*end,const I*home,const unsigned*ms,const unsigned*rs,const unsigned*prod,I*stats){I i=LANE;if(BATCH||i>=O||*ms||*rs||*prod||*count<0||*count>O||i>=*count)return;const I*z=h+16*i,*o=a+14*i;I d=z[11],s=o[3],w=z[1];if(z[10]!=64||o[0]!=1||o[1]!=d||o[2]!=1||d<0||s<0||d>=V||s>=V||d==s||(w!=32&&w!=64)||owner[d]<0||owner[d]!=owner[s]||width[d]!=w||width[s]!=w||bank[d]!=0||bank[s]!=0||begin[d]<0||begin[s]<0||end[d]<begin[d]||end[s]<begin[s]||end[d]>=O||end[s]>=O)return;statadd(stats,1);float f[1024],score;ra_feature(f,z[0],w,s,d,begin,end,home);int id=regalloc_predict(f,&score);if(score>0){statadd(stats+1,1);if(id>=0)statadd(stats+2,1);}}
XR_KERNEL void ncc_r16_ra_report(const I*stats){if(!LANE&&!BATCH)printf("R16 RegAlloc diagnostic_sites=%lld positive=%lld unbound=%lld committed=0\n",stats[0],stats[1],stats[2]);}
XR_KERNEL void ncc_r16_encoded_report(I M,const I*count,const I*h,const U8*valid,const unsigned*status){if(LANE||BATCH)return;I n=0;if(*valid&&!*status&&*count>=0&&*count<=M)for(I j=0;j<*count;j++)n+=h[j*8]==ROT;printf("R16 encoded_rotates=%lld status=%u\n",n,*status);}
// Qualification-only teacher capture, immediately before the original R6
// commit. A positive gain is an actual independently certified neural choice.
// No captured record participates in this compilation's decisions.
XR_KERNEL void ncc_r16_ra_teacher_capture(I O,I V,I F,I round,const I*count,const I*h,const I*a,const I*gain,const I*map,const I*length,const I*base,const I*begin,const I*end,const I*home,const I*table){I f=LANE;if(BATCH||f>=F||*count<0||*count>O)return;I best=-1,g=0;for(I k=0;k<length[f];k++){I j=map[base[f]*64+k];if(j<0||j>=*count||h[j*16+5]!=f)return;if(gain[j]>g){best=j;g=gain[j];}}if(best<0)return;I d=h[16*best+11],s=a[14*best+3],op=h[16*best],w=h[16*best+1];if(d<0||s<0||d>=V||s>=V)return;I id=-1;for(int k=0;k<15;k++)if(table[k]==op){if(id>=0)return;id=k;}if(id<0)return;printf("R16 RA_TEACHER round=%lld fn=%lld row=%lld bank_id=%lld opcode=%lld width=%lld src=%lld dst=%lld src_begin=%lld src_end=%lld dst_begin=%lld dst_end=%lld src_home=%lld dst_home=%lld new_dst_home=%lld gain=%lld\n",round,f,best,id,op,w,s,d,begin[s],end[s],begin[d],end[d],home[s],home[d],home[s],g);}
