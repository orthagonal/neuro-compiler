/* PTX5 source-derived runtime target. Verified B3 Plan/SSA -> text PTX.
 * Scalar and aggregate pointer lowering; reject outside supported subset.
 * No LLVM or CUDA C code generator. */
#include "b3/ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define R(i,j) (s->rows[7*(i)+(j)])
#define A(i,j) (s->args[AW*(i)+(j)])
#define P(i,j) (s->phi[3*(i)+(j)])
#define B(i,j) (p->blocks[4*(i)+(j)])
static int integer(I t){return t>=2&&t<=9;}
static int recordptr(I t){return t>1048576&&t<2097152;}
static int pointer(I t){return (t>=18&&t<=26)||recordptr(t);}
static int pointee(I t){return recordptr(t)?1048576-t:t-16;}
static int scalar(I t){return integer(t)||t==10;}
static int width(I t){return t==2||t==3?8:t==4||t==5?16:t==8||t==9||pointer(t)?64:32;}
static int value(I t){return scalar(t)||pointer(t);}
static char *ty(I t){switch(t){case 2:return "s8";case 3:return "u8";case 4:return "s16";case 5:return "u16";case 6:return "s32";case 7:return "u32";case 8:return "s64";case 9:return "u64";case 10:return "f32";default:return pointer(t)?"u64":NULL;}}
static char *regty(I t){return t==10?"f32":width(t)==64?"b64":"b32";}
static char *paramty(I t){return t==10?"f32":width(t)==64?"u64":"u32";}
static int ident(const char *s){if(!s||strncmp(s,"ncc_",4))return 0;for(;*s;s++)if(!(*s=='_'||(*s>='a'&&*s<='z')||(*s>='A'&&*s<='Z')||(*s>='0'&&*s<='9')))return 0;return 1;}
static char *name(const Ast *a,I n){if(n<0||n>=a->na)return "";I t=a->desc[4*n+2];return t>=0&&t<a->t?a->word[t]:"";}
static int src(const SSA *s,I i,I f){return i>=0&&i<s->n&&s->live[i]&&R(i,3)==f&&value(R(i,1));}
static int unsupported(const SSA *s,I i,const char *why){fprintf(stderr,"PTX4 rejects row %lld opcode %lld type %lld: %s\n",(long long)i,(long long)R(i,0),(long long)R(i,1),why);return 0;}
static int edge(FILE *o,const Plan *p,const SSA *s,I from,I to){
 if(to<0||to>=p->nb||!s->reach[to]||B(to,0)!=B(from,0))return 0;
 int found=0;for(I j=0;j<s->nedge;j++)if(s->edges[2*j]==from&&s->edges[2*j+1]==to)found=1;if(!found)return 0;
 /* Two passes implement simultaneous phi assignment, including cycles. */
 for(I j=0;j<s->nphi;j++){I v=P(j,0),x=P(j,2);if(!s->live[v]||R(v,1)==1||R(v,2)!=to||P(j,1)!=from)continue;
  if(!src(s,x,B(from,0))||R(v,1)!=R(x,1))return 0;
  fprintf(o,"    mov.%s %%t%lld, %%v%lld;\n",regty(R(v,1)),(long long)v,(long long)x);}
 for(I j=0;j<s->nphi;j++){I v=P(j,0);if(!s->live[v]||R(v,1)==1||R(v,2)!=to||P(j,1)!=from)continue;
  fprintf(o,"    mov.%s %%v%lld, %%t%lld;\n",regty(R(v,1)),(long long)v,(long long)v);}
 fprintf(o,"    bra B%lld;\n",(long long)to);return 1;
}
static char *builtin(const Ast *a,I n){const char *x=name(a,n);if(!strcmp(x,"ncc_ptx_ctaid_x"))return "%ctaid.x";if(!strcmp(x,"ncc_ptx_ntid_x"))return "%ntid.x";if(!strcmp(x,"ncc_ptx_tid_x"))return "%tid.x";return NULL;}
static int dev(const Ast *a,const Plan *p,I f){return !strncmp(name(a,p->origins[f]),"ncc_dev_",8);}
static I ret_type(const SSA *s,I f){I t=-1;for(I i=0;i<s->n;i++)if(s->live[i]&&R(i,3)==f&&R(i,0)==OP_ret){I x=A(i,0),q=x<0?0:R(x,1);if(t>=0&&t!=q)return -1;t=q;}return t;}
static I formal(const SSA *s,I f,I j){for(I i=0;i<s->n;i++)if(s->live[i]&&R(i,3)==f&&R(i,0)==OP_arg&&R(i,5)==j)return i;return -1;}
static int argc_is(const SSA *s,I i,int n){for(int j=0;j<AW;j++)if((A(i,j)>=0)!=(j<n))return 0;return 1;}
static I shared_count(const Ast *a,const SSA *s,I i){const char *n=name(a,R(i,5));I t=R(i,1),x=A(i,0);if(R(i,0)!=OP_extcall||t<22||t>26||!argc_is(s,i,1)||x<0||R(x,0)!=OP_const||R(x,1)!=7)return 0;
 char *names[]={"ncc_ptx_shared_i32","ncc_ptx_shared_u32","ncc_ptx_shared_i64","ncc_ptx_shared_u64","ncc_ptx_shared_f32"};if(strcmp(n,names[t-22]))return 0;I c=R(x,5);return c>0&&c<=49152/(width(t-16)/8)?c:0;}
/* Pointer origin lattice: 1 global, 2 shared, 4 local. Generic device pointer
 * parameters may point to global/shared only; local addresses cannot escape. */
static int local_count(const SSA *s,I i){I t=R(i,1),n=R(i,5);int unit=recordptr(t)?1:width(pointee(t))/8;return R(i,0)==OP_alloca&&pointer(t)&&n>0&&n<=65536/unit?(int)n:0;}
static int local_unit(I t){return recordptr(t)?1:width(pointee(t))/8;}
static I global_index(const Plan *p,I origin){for(I i=0;i<p->ng;i++)if(p->globals[5*i]==origin)return i;return -1;}
/* Explicit job ABI: a typed descriptor word loaded from global memory. */
static int job_address(const Ast *a,const SSA *s,I i){I t=R(i,1),x=A(i,0);if(R(i,0)!=OP_extcall||!pointer(t)||!argc_is(s,i,1)||x<0||R(x,1)!=9||R(x,0)!=OP_load)return 0;
 const char *n=name(a,R(i,5));return (t==19&&!strcmp(n,"ncc_ptx_job_u8"))||(t==24&&!strcmp(n,"ncc_ptx_job_i64"))||(t==26&&!strcmp(n,"ncc_ptx_job_f32"))||(t==25&&!strcmp(n,"ncc_ptx_job_u64"))||(t==22&&!strcmp(n,"ncc_ptx_job_i32"))||(recordptr(t)&&!strcmp(n,"ncc_ptx_job_beam"));}
static int null_pointer(const SSA *s,I i){return R(i,0)==OP_const&&pointer(R(i,1))&&R(i,5)==0;}
static unsigned char *spaces(const Ast *a,const Plan *p,const SSA *s){unsigned char *sp=calloc(s->n,1);if(!sp)return NULL;
 for(I i=0;i<s->n;i++)if(s->live[i]&&pointer(R(i,1))){if(R(i,0)==OP_arg&&!dev(a,p,R(i,3)))sp[i]=1;else if(R(i,0)==OP_globaladdr&&global_index(p,R(i,5))>=0)sp[i]=8;else if(shared_count(a,s,i))sp[i]=2;else if(local_count(s,i))sp[i]=4;else if(job_address(a,s,i)||null_pointer(s,i))sp[i]=1;}
 /* Interprocedural origin union. Device calls cannot return/store pointers, so
    private local addresses remain within their calling thread. */
 for(int pass=0;pass<2;pass++){int changed=1;while(changed){changed=0;for(I i=0;i<s->n;i++)if(s->live[i]){
 if(pointer(R(i,1))&&(R(i,0)==OP_gep||R(i,0)==OP_fieldptr||R(i,0)==OP_ptrcast)){I x=A(i,0);if(x>=0&&(sp[i]|sp[x])!=sp[i]){sp[i]|=sp[x];changed=1;}}
 if(R(i,0)==OP_call){I f=s->call[i];if(f>=0&&f<p->nf)for(int n=0;n<AW;n++){I v=formal(s,f,n),x=A(i,n);if(v<0||x<0)break;if(pointer(R(v,1))&&(sp[v]|sp[x])!=sp[v]){sp[v]|=sp[x];changed=1;}}}}
 for(I j=0;j<s->nphi;j++){I v=P(j,0),x=P(j,2);if(s->live[v]&&pointer(R(v,1))&&x>=0&&(sp[v]|sp[x])!=sp[v]){sp[v]|=sp[x];changed=1;}}}
 if(!pass)for(I i=0;i<s->n;i++)if(s->live[i]&&pointer(R(i,1))&&R(i,0)==OP_arg&&!sp[i])sp[i]=3;}
 for(I i=0;i<s->n;i++)if(s->live[i]&&pointer(R(i,1))&&(!sp[i]||((sp[i]&8)&&sp[i]!=8))){free(sp);return NULL;}return sp;}
static int intrinsic(FILE *o,const Ast *a,const SSA *s,I i,const unsigned char *space){I t=R(i,1),f=R(i,3),x=A(i,0),y=A(i,1),z=A(i,2);const char *n=name(a,R(i,5)),*sp=builtin(a,R(i,5));long long v=i,l=x,r=y,k=z;I xt=x>=0?R(x,1):-1,yt=y>=0?R(y,1):-1,zt=z>=0?R(z,1):-1;
 /* Explicit approximate operations for separately qualified neural candidates. */
 if(t==10&&xt==10&&argc_is(s,i,1)){
  const char *mn=!strcmp(n,"ncc_ptx_rsqrt_f32")?"rsqrt.approx.f32":!strcmp(n,"ncc_ptx_sqrt_f32")?"sqrt.rn.f32":!strcmp(n,"ncc_ptx_abs_f32")?"abs.f32":!strcmp(n,"ncc_ptx_log2_f32")?"lg2.approx.f32":NULL;
  if(!strcmp(n,"ncc_ptx_erf_f32")){fprintf(o,"    abs.f32 %%er0, %%v%lld;\n    fma.rn.f32 %%er1, %%er0, 0f3ea7ba05, 0f3f800000;\n    rcp.rn.f32 %%er1, %%er1;\n    mov.f32 %%er2, 0f3f87dc22;\n    fma.rn.f32 %%er2, %%er2, %%er1, 0fbfba00e3;\n    fma.rn.f32 %%er2, %%er2, %%er1, 0f3fb5f0e3;\n    fma.rn.f32 %%er2, %%er2, %%er1, 0fbe91a98e;\n    fma.rn.f32 %%er2, %%er2, %%er1, 0f3e827906;\n    mul.rn.f32 %%er2, %%er2, %%er1;\n    mul.rn.f32 %%er3, %%er0, %%er0;\n    mul.rn.f32 %%er3, %%er3, 0fbfb8aa3b;\n    ex2.approx.f32 %%er3, %%er3;\n    neg.f32 %%er2, %%er2;\n    fma.rn.f32 %%er2, %%er2, %%er3, 0f3f800000;\n    mov.b32 %%erbits, %%v%lld;\n    and.b32 %%erbits, %%erbits, 0x80000000;\n    mov.b32 %%bits, %%er2;\n    or.b32 %%bits, %%bits, %%erbits;\n    mov.b32 %%v%lld, %%bits;\n",l,l,v);return 1;}
  if(mn){fprintf(o,"    %s %%v%lld, %%v%lld;\n",mn,v,l);return 1;}
  if(!strcmp(n,"ncc_ptx_exp_f32")){fprintf(o,"    mul.rn.f32 %%v%lld, %%v%lld, 0f3fb8aa3b;\n    ex2.approx.f32 %%v%lld, %%v%lld;\n",v,l,v,v);return 1;}
 }
 if(t==10&&xt==10&&yt==10&&argc_is(s,i,2)&&!strcmp(n,"ncc_ptx_max_f32")){
  fprintf(o,"    max.f32 %%v%lld, %%v%lld, %%v%lld;\n",v,l,r);return 1;
 }
 if(t==7&&argc_is(s,i,0)){char *names[]={"ncc_ptx_laneid","ncc_ptx_tid_y","ncc_ptx_tid_z","ncc_ptx_ctaid_y","ncc_ptx_ctaid_z","ncc_ptx_ntid_y","ncc_ptx_ntid_z","ncc_ptx_nctaid_x","ncc_ptx_nctaid_y","ncc_ptx_nctaid_z"};char *regs[]={"%laneid","%tid.y","%tid.z","%ctaid.y","%ctaid.z","%ntid.y","%ntid.z","%nctaid.x","%nctaid.y","%nctaid.z"};for(int j=0;j<10;j++)if(!strcmp(n,names[j]))sp=regs[j];if(sp){fprintf(o,"    mov.u32 %%v%lld, %s;\n",v,sp);return 1;}}
 if(argc_is(s,i,1)&&((t==10&&xt==7&&!strcmp(n,"ncc_ptx_as_f32"))||(t==7&&xt==10&&!strcmp(n,"ncc_ptx_as_u32")))){fprintf(o,"    mov.b32 %%v%lld, %%v%lld;\n",v,l);return 1;}
 if(job_address(a,s,i)){if(space[A(A(i,0),0)]!=1)return 0;fprintf(o,"    mov.b64 %%v%lld, %%v%lld;\n",v,l);return 1;}
 if(shared_count(a,s,i)){fprintf(o,"    cvta.shared.u64 %%v%lld, S%lld;\n",v,v);return 1;}
 if(t==0&&argc_is(s,i,0)&&!strcmp(n,"ncc_ptx_barrier")){fprintf(o,"    bar.sync 0;\n");return 1;}
 if(t==0&&argc_is(s,i,1)&&xt==7&&!strcmp(n,"ncc_ptx_syncwarp")){fprintf(o,"    bar.warp.sync %%v%lld;\n",l);return 1;}
 if(t==0&&argc_is(s,i,0)&&!strcmp(n,"ncc_ptx_fence")){fprintf(o,"    membar.gl;\n");return 1;}
 if(t==7&&argc_is(s,i,0)&&!strcmp(n,"ncc_ptx_activemask")){fprintf(o,"    activemask.b32 %%v%lld;\n",v);return 1;}
 if(t==7&&argc_is(s,i,2)&&xt==7&&yt==6&&!strcmp(n,"ncc_ptx_ballot")){fprintf(o,"    setp.ne.s32 %%p, %%v%lld, 0;\n    vote.sync.ballot.b32 %%v%lld, %%p, %%v%lld;\n",r,v,l);return 1;}
 if(argc_is(s,i,3)&&xt==7&&zt==7&&t==yt&&(t==6||t==7||t==10)){const char *mode=NULL;char *idx[]={"ncc_ptx_shfl_i32","ncc_ptx_shfl_u32","ncc_ptx_shfl_f32"};char *down[]={"ncc_ptx_down_i32","ncc_ptx_down_u32","ncc_ptx_down_f32"};int j=t==10?2:t-6;if(!strcmp(n,idx[j]))mode="idx";if(!strcmp(n,down[j]))mode="down";if(mode){if(t==10)fprintf(o,"    mov.b32 %%bits, %%v%lld;\n    shfl.sync.%s.b32 %%bits, %%bits, %%v%lld, 31, %%v%lld;\n    mov.b32 %%v%lld, %%bits;\n",r,mode,k,l,v);else fprintf(o,"    shfl.sync.%s.b32 %%v%lld, %%v%lld, %%v%lld, 31, %%v%lld;\n",mode,v,r,k,l);return 1;}}
 if(argc_is(s,i,2)&&pointer(xt)&&xt-16==yt&&t==yt&&src(s,x,f)&&src(s,y,f)&&!(space[x]&12)){const char *op=NULL,*suffix=NULL;
 if((t==6&&!strcmp(n,"ncc_ptx_atomic_add_i32"))||(t==7&&!strcmp(n,"ncc_ptx_atomic_add_u32"))||(t==9&&!strcmp(n,"ncc_ptx_atomic_add_u64"))){op="add";suffix=t==9?"u64":"u32";}
 if((t==6&&!strcmp(n,"ncc_ptx_atomic_or_i32"))||(t==7&&!strcmp(n,"ncc_ptx_atomic_or_u32"))||(t==9&&!strcmp(n,"ncc_ptx_atomic_or_u64"))){op="or";suffix=t==9?"b64":"b32";}
 if(t==10&&!strcmp(n,"ncc_ptx_atomic_add_f32")){op="add";suffix="f32";}if(op){fprintf(o,"    atom.%s.%s %%v%lld, [%%v%lld], %%v%lld;\n",op,suffix,v,l,r);return 1;}}
 if((t==7||t==9)&&xt==t+16&&yt==t&&src(s,x,f)&&!(space[x]&12)){const char *suf=t==7?"b32":"b64";if(argc_is(s,i,2)&&!strcmp(n,t==7?"ncc_ptx_atomic_exch_u32":"ncc_ptx_atomic_exch_u64")){fprintf(o,"    atom.exch.%s %%v%lld, [%%v%lld], %%v%lld;\n",suf,v,l,r);return 1;}if(argc_is(s,i,3)&&zt==t&&!strcmp(n,t==7?"ncc_ptx_atomic_cas_u32":"ncc_ptx_atomic_cas_u64")){fprintf(o,"    atom.cas.%s %%v%lld, [%%v%lld], %%v%lld, %%v%lld;\n",suf,v,l,r,k);return 1;}}
 if(t==7&&argc_is(s,i,1)&&(xt==7||xt==9)&&!strcmp(n,xt==7?"ncc_ptx_popc32":"ncc_ptx_popc64")){fprintf(o,"    popc.b%d %%v%lld, %%v%lld;\n",width(xt),v,l);return 1;}
 if(t==7&&argc_is(s,i,1)&&xt==9&&!strcmp(n,"ncc_ptx_ctz64")){fprintf(o,"    brev.b64 %%off, %%v%lld;\n    clz.b64 %%v%lld, %%off;\n",l,v);return 1;}
 return unsupported(s,i,"external call outside typed PTX4 intrinsic contract");}
static int call_dev(FILE *o,const Ast *a,const Plan *p,const SSA *s,I i,const unsigned char *space){I f=s->call[i],t=R(i,1),caller=R(i,3);long long v=i;if(f<0||f>=caller||!dev(a,p,f)||ret_type(s,f)!=t||pointer(t))return unsupported(s,i,"only earlier scalar device functions callable");int n=0;for(;n<AW&&formal(s,f,n)>=0;n++){I x=A(i,n);if(!src(s,x,caller)||R(x,1)!=R(formal(s,f,n),1)||(pointer(R(x,1))&&(space[x]&8)))return 0;}if(!argc_is(s,i,n))return 0;
 fprintf(o,"    {\n");if(t)fprintf(o,"    .param .%s rv%lld;\n",paramty(t),v);for(int j=0;j<n;j++)fprintf(o,"    .param .%s ca%lld_%d;\n",paramty(R(A(i,j),1)),v,j);for(int j=0;j<n;j++)fprintf(o,"    st.param.%s [ca%lld_%d], %%v%lld;\n",paramty(R(A(i,j),1)),v,j,(long long)A(i,j));fprintf(o,"    call ");if(t)fprintf(o,"(rv%lld), ",v);fprintf(o,"%s, (",name(a,p->origins[f]));for(int j=0;j<n;j++)fprintf(o,"%sca%lld_%d",j?", ":"",v,j);fprintf(o,");\n");if(t)fprintf(o,"    ld.param.%s %%v%lld, [rv%lld];\n",paramty(t),v,v);fprintf(o,"    }\n");return 1;}
static int op1(FILE *o,const Ast *a,const Plan *p,const SSA *s,I i,const unsigned char *space){
 I op=R(i,0),t=R(i,1),f=R(i,3),x=A(i,0),y=A(i,1),z=R(i,5);int sx=src(s,x,f),sy=src(s,y,f);I xt=sx?R(x,1):-1,yt=sy?R(y,1):-1;const char *mn=NULL,*suffix=NULL;long long v=i,l=x,r=y;
 if(op==OP_mem_start||op==OP_phi)return 1;
 if(op==OP_arg){if(!value(t)||z<0||z>=AW)return 0;fprintf(o,"    ld.param.%s %%v%lld, [arg%lld];\n",paramty(t),v,(long long)z);return 1;}
 if(op==OP_extcall)return intrinsic(o,a,s,i,space);
 if(op==OP_call)return call_dev(o,a,p,s,i,space);
 if(op==OP_const){if(null_pointer(s,i))fprintf(o,"    mov.b64 %%v%lld, 0;\n",v);else if(t==10)fprintf(o,"    mov.f32 %%v%lld, 0f%08x;\n",v,(unsigned)z);else if(integer(t)&&width(t)<=32)fprintf(o,"    mov.b32 %%v%lld, 0x%08x;\n",v,(unsigned)z);else if(integer(t))fprintf(o,"    mov.b64 %%v%lld, 0x%016llx;\n",v,(unsigned long long)z);else return unsupported(s,i,"constant type");return 1;}
 if(op==OP_cast){if(!sx||!scalar(t)||!scalar(xt))return unsupported(s,i,"cast");if(integer(t)&&integer(xt)&&width(t)==width(xt))fprintf(o,"    mov.%s %%v%lld, %%v%lld;\n",regty(t),v,l);else if(t==10&&integer(xt))fprintf(o,"    cvt.rn.f32.%s %%v%lld, %%v%lld;\n",ty(xt),v,l);else if(integer(t)&&xt==10)fprintf(o,"    cvt.rzi.%s.f32 %%v%lld, %%v%lld;\n",ty(t),v,l);else if(integer(t)&&integer(xt))fprintf(o,"    cvt.%s.%s %%v%lld, %%v%lld;\n",ty(t),ty(xt),v,l);else return 0;return 1;}
 if(op==OP_alloca){if(!local_count(s,i))return 0;fprintf(o,"    cvta.local.u64 %%v%lld, L%lld;\n",v,v);return 1;}
 if(op==OP_globaladdr){I g=global_index(p,z);if(g<0||space[i]!=8)return 0;fprintf(o,"    mov.u64 %%v%lld, G%lld;\n",v,(long long)g);return 1;}
 if(op==OP_ptrcast){if(!pointer(t)||!pointer(xt))return 0;fprintf(o,"    mov.b64 %%v%lld, %%v%lld;\n",v,l);return 1;}
 if(op==OP_fieldptr){if(!pointer(t)||!pointer(xt)||z<0)return 0;fprintf(o,"    add.u64 %%v%lld, %%v%lld, %lld;\n",v,l,(long long)z);return 1;}
 if(op==OP_gep){if(!pointer(t)||recordptr(t)||xt!=t||yt!=8)return unsupported(s,i,"global pointer index");fprintf(o,"    mul.lo.s64 %%off, %%v%lld, %d;\n    add.u64 %%v%lld, %%v%lld, %%off;\n",r,width(t-16)/8,v,l);return 1;}
 if(op==OP_load){if(!pointer(xt)||xt-16!=t)return unsupported(s,i,"load type/address space");fprintf(o,"    ld.%s%s %%v%lld, [%%v%lld];\n",space[x]==8?"const.":"",ty(t),v,l);return 1;}
 if(op==OP_store){if(!pointer(xt)||xt-16!=yt||t!=0||(space[x]&8))return unsupported(s,i,"store type/address space");fprintf(o,"    st.%s [%%v%lld], %%v%lld;\n",ty(yt),l,r);return 1;}
 if(op==OP_ret){if(y!=-1||t!=0)return 0;if(x>=0){if(!dev(a,p,f)||!scalar(xt))return 0;fprintf(o,"    st.param.%s [retval], %%v%lld;\n",paramty(xt),l);}fprintf(o,"    ret;\n");return 1;}
 if(op==OP_br)return edge(o,p,s,R(i,2),s->targets[2*i]);
 if(op==OP_cbr){if(!integer(xt))return unsupported(s,i,"condition type");fprintf(o,"    setp.ne.%s %%p, %%v%lld, 0;\n    @%%p bra E%lld_0;\n    bra E%lld_1;\nE%lld_0:\n",ty(xt),l,v,v,v);if(!edge(o,p,s,R(i,2),s->targets[2*i]))return 0;fprintf(o,"E%lld_1:\n",v);return edge(o,p,s,R(i,2),s->targets[2*i+1]);}
 if(op==OP_bool||op==OP_lnot){if(t!=6||xt==2||(!integer(xt)&&!pointer(xt)))return unsupported(s,i,"boolean conversion");fprintf(o,"    setp.%s.%s %%p, %%v%lld, 0;\n    selp.u32 %%v%lld, 1, 0, %%p;\n",op==OP_bool?"ne":"eq",xt==3?"u32":ty(xt),l,v);return 1;}
 if(op>=OP_eq&&op<=OP_uge){if(t!=6||(!integer(xt)&&!(pointer(xt)&&(op==OP_eq||op==OP_ne)))||xt!=yt)return unsupported(s,i,"integer comparison");switch(op){case OP_eq:mn="eq";break;case OP_ne:mn="ne";break;case OP_slt:case OP_ult:mn="lt";break;case OP_sle:case OP_ule:mn="le";break;case OP_sgt:case OP_ugt:mn="gt";break;case OP_sge:case OP_uge:mn="ge";break;}if(op>=OP_slt&&op<=OP_sge&&xt!=6&&xt!=8)return 0;if(op>=OP_ult&&xt!=7&&xt!=9)return 0;suffix=ty(xt);}
 if(op>=OP_feq&&op<=OP_fge){if(t!=6||xt!=10||yt!=10)return unsupported(s,i,"float comparison");switch(op){case OP_feq:mn="eq";break;case OP_fne:mn="neu";break;case OP_flt:mn="lt";break;case OP_fle:mn="le";break;case OP_fgt:mn="gt";break;case OP_fge:mn="ge";break;}suffix="f32";}
 if(mn){fprintf(o,"    setp.%s.%s %%p, %%v%lld, %%v%lld;\n    selp.u32 %%v%lld, 1, 0, %%p;\n",mn,suffix,l,r,v);return 1;}
 if(op==OP_neg||op==OP_not||op==OP_fneg){if(xt!=t||(op==OP_fneg?t!=10:!integer(t)))return 0;fprintf(o,"    %s.%s %%v%lld, %%v%lld;\n",op==OP_not?"not":"neg",op==OP_not?regty(t):op==OP_fneg?"f32":width(t)==64?"s64":"s32",v,l);return 1;}
 if(op==OP_shl||op==OP_ashr||op==OP_lshr){if(!integer(t)||xt!=t||!integer(yt))return 0;if(width(yt)==64)fprintf(o,"    cvt.u32.u64 %%bits, %%v%lld;\n",r);else fprintf(o,"    mov.b32 %%bits, %%v%lld;\n",r);fprintf(o,"    %s.%s %%v%lld, %%v%lld, %%bits;\n",op==OP_shl?"shl":"shr",op==OP_shl?regty(t):op==OP_ashr?(width(t)==64?"s64":"s32"):(width(t)==64?"u64":"u32"),v,l);return 1;}
 if(op==OP_and||op==OP_or||op==OP_xor){if(!integer(t)||xt!=t||yt!=t)return 0;fprintf(o,"    %s.%s %%v%lld, %%v%lld, %%v%lld;\n",op==OP_and?"and":op==OP_or?"or":"xor",regty(t),v,l,r);return 1;}
 if(op==OP_fadd||op==OP_fsub||op==OP_fmul||op==OP_fdiv){if(t!=10||xt!=10||yt!=10)return 0;mn=op==OP_fadd?"add.rn":op==OP_fsub?"sub.rn":op==OP_fmul?"mul.rn":"div.rn";}
 else {if(!integer(t)||t<6||xt!=t||yt!=t)return unsupported(s,i,"arithmetic type/opcode");switch(op){case OP_add:mn="add";break;case OP_sub:mn="sub";break;case OP_mul:mn="mul.lo";break;case OP_sdiv:case OP_udiv:mn="div";break;case OP_srem:case OP_urem:mn="rem";break;default:return unsupported(s,i,"opcode outside initial kernel subset");}if((op==OP_sdiv||op==OP_srem)&&t!=6&&t!=8)return 0;if((op==OP_udiv||op==OP_urem)&&t!=7&&t!=9)return 0;}
 fprintf(o,"    %s.%s %%v%lld, %%v%lld, %%v%lld;\n",mn,ty(t),v,l,r);return 1;
}
static int launch_bound(const char *n){if(!strcmp(n,"ncc_live_chunk4")||!strcmp(n,"ncc_live_first_batch"))return 128;if(!strcmp(n,"ncc_live_chunk"))return 256;if(!strcmp(n,"ncc_live_chunk16"))return 512;return 0;}
static int kernel(FILE *o,const Ast *a,const Plan *p,const SSA *s,I f,const unsigned char *space){
 const char *nm=name(a,p->origins[f]);I rt=ret_type(s,f);int d=dev(a,p,f);if(!ident(nm)||rt<0||(d?rt!=0&&!scalar(rt):rt!=0))return 0;I args[AW],count=0,entry=-1,shared_bytes=0,local_bytes=0;for(int j=0;j<AW;j++)args[j]=-1;
 for(I b=0;b<p->nb;b++)if(B(b,0)==f&&B(b,2)){if(entry>=0)return 0;entry=b;}if(entry<0)return 0;
 for(I i=0;i<s->n;i++)if(s->live[i]&&R(i,3)==f){I t=R(i,1),op=R(i,0);if(t!=0&&t!=1&&!value(t))return unsupported(s,i,"register type");if(pointer(t)&&op!=OP_arg&&op!=OP_gep&&op!=OP_phi&&op!=OP_fieldptr&&op!=OP_ptrcast&&op!=OP_globaladdr&&!shared_count(a,s,i)&&!local_count(s,i)&&!job_address(a,s,i)&&!null_pointer(s,i))return unsupported(s,i,"unproven pointer provenance");I lc=local_count(s,i);if(lc){local_bytes+=lc*local_unit(t)+7;if(local_bytes>65536)return unsupported(s,i,"local storage limit");}I sh=shared_count(a,s,i);if(sh){if(d)return unsupported(s,i,"shared allocations only in kernel entries");shared_bytes+=sh*(width(t-16)/8)+7;if(shared_bytes>49152)return unsupported(s,i,"shared storage limit");}if(op==OP_arg){I j=R(i,5);if(j<0||j>=AW||args[j]>=0||R(i,2)!=entry)return 0;args[j]=i;if(j>=count)count=j+1;}}
 if(d){fprintf(o,"\n.func ");if(rt)fprintf(o,"(.param .%s retval) ",paramty(rt));fprintf(o,"%s(\n",nm);}else fprintf(o,"\n.visible .entry %s(\n",nm);for(I j=0;j<count;j++){I i=args[j];if(i<0||!value(R(i,1)))return 0;fprintf(o,"    .param .%s arg%lld%s\n",paramty(R(i,1)),(long long)j,j+1<count?",":"");}fprintf(o,")\n");int bound=launch_bound(nm);if(!d&&bound)fprintf(o,".maxntid %d, 1, 1\n.minnctapersm 1\n",bound);fprintf(o,"{\n    .reg .pred %%p;\n    .reg .b64 %%off;\n    .reg .b32 %%bits;\n    .reg .b32 %%erbits;\n    .reg .f32 %%er0, %%er1, %%er2, %%er3;\n");
 for(I i=0;i<s->n;i++)if(s->live[i]&&R(i,3)==f){I n=shared_count(a,s,i);if(n)fprintf(o,"    .shared .align %d .b8 S%lld[%lld];\n",width(R(i,1)-16)/8,(long long)i,(long long)(n*(width(R(i,1)-16)/8)));n=local_count(s,i);if(n)fprintf(o,"    .local .align %d .b8 L%lld[%lld];\n",recordptr(R(i,1))?8:local_unit(R(i,1)),(long long)i,(long long)(n*local_unit(R(i,1))));}
 for(I i=0;i<s->n;i++)if(s->live[i]&&R(i,3)==f&&value(R(i,1))){fprintf(o,"    .reg .%s %%v%lld;\n",regty(R(i,1)),(long long)i);if(R(i,0)==OP_phi)fprintf(o,"    .reg .%s %%t%lld;\n",regty(R(i,1)),(long long)i);}
 fprintf(o,"    bra B%lld;\n",(long long)entry);
 for(I b=0;b<p->nb;b++)if(B(b,0)==f&&s->reach[b]){fprintf(o,"B%lld:\n",(long long)b);int term=0;for(I j=0;j<s->ne;j++){I i=s->order[j];if(!s->live[i]||R(i,2)!=b)continue;if(term||!op1(o,a,p,s,i,space))return 0;I op=R(i,0);term=op==OP_br||op==OP_cbr||op==OP_ret;}if(!term)return 0;}
 fprintf(o,"}\n");return !ferror(o);
}
static int emit(FILE *o,const Ast *a,const Plan *p,const SSA *s){if(p->nu!=1||!s->accepted[0]||p->nr||p->nd>65536||!b3_verify(p,s))return 0;fprintf(o,".version 7.0\n.target sm_75\n.address_size 64\n");for(I i=0;i<p->ng;i++){I off=p->globals[5*i+1],n=p->globals[5*i+2],al=p->globals[5*i+3];if(off<0||n<=0||off+n>p->nd||al<1||al>8)return 0;fprintf(o,".const .align %lld .b8 G%lld[%lld] = {",(long long)al,(long long)i,(long long)n);for(I j=0;j<n;j++)fprintf(o,"%s%u",j?", ":"",(unsigned)p->data[off+j]);fprintf(o,"};\n");}unsigned char *space=spaces(a,p,s);if(!space)return 0;int ok=1;for(I f=0;f<p->nf;f++)if(!kernel(o,a,p,s,f,space)){ok=0;break;}free(space);return ok&&!ferror(o);}
int main(int argc,char **argv){if(argc!=5){fprintf(stderr,"usage: native_ptx normalized.c input.ast output.ptx metadata.json\n");return 1;}remove(argv[3]);Ast a;Plan p;SSA s;if(!b3_ast_read(argv[1],argv[2],&a))return 2;if(!b3_native_plan(&a,&p,argv[4])){b3_ast_free(&a);return 3;}int ok=b3_ssa(&p,&s);FILE *o=NULL;if(ok){o=fopen(argv[3],"wb");ok=o&&emit(o,&a,&p,&s);if(o&&fclose(o))ok=0;}b3_free(&s);b3_plan_free(&p);b3_ast_free(&a);if(!ok){remove(argv[3]);fprintf(stderr,"PTX4 generation rejected\n");}return ok?0:4;}
