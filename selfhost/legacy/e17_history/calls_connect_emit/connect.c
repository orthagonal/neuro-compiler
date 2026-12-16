#include "compiler/middleend/members_plan_emit_plan_masks/pointer_ops.h"
#include "compiler/middleend/expressions_plan_emit_plan_masks/plan_common.h"
void ncc_e17ae_call_owner(I N,const I*ac,const I*nodes,const I*info,const I*reference,const I*expr,const I*dfs,const I*sep,const I*q,I*owner,I*keys){
 I b=batch_id(),i=lane_id();if(i>=N)return;I base=b*N,o=base+i,j=q[o],p=nodes[9*(base+j)+4];
 I pa=base+imax(p,0);const I*d=info+14*pa;I x=d[4],r=reference[3*(base+x)+1];
 int live=i<ac[b]&&p>=0&&p<ac[b]&&d[0]&&d[1]==6&&d[3]>=1&&j!=x&&((nodes[9*(base+x)]==14&&r>=0&&r<ac[b]&&nodes[9*(base+r)]==21)||(expr[8*(base+x)+1]>=2097152&&expr[8*(base+x)+1]<2097408));
 owner[o]=live?p:-1;
 I stride=2*N+2;
 keys[o]=live&&!sep[o]?p*stride+dfs[2*o]:N*stride+i;
}

/* Same certified argument type domain as E37 indirect calls. */
static int ncc_dev_e17ae_direct_value(I t,I N,const I*mt,const I*ms,const I*mc,I b){I low=t%16777216,mi=t-1548576;return ncc_dev_e17e_scalar(t)||ncc_dev_e17e_fp(t)||(mi>=0&&mi<1024&&mi<mc[b]&&mt[2*(b*1024+mi)]>=2&&mt[2*(b*1024+mi)]<=11&&ms[b*1024+mi]>0)||(ncc_dev_e17e_ptr(t)&&(low<1048576||low<=1048576+N||(t>=16777216&&ncc_dev_e17e_fp(low))));}
/* E37 structured_plan.py: argument admission and default promotions. */
void ncc_e17ae_call_check(I N,const I*sep,const I*owner,const I*rank,const I*start,const I*argc,const I*info,const I*expr,const I*types,const I*reference,const I*sig,const I*parameter_order,const I*parameter_ptr,const I*indirect,const I*readonly,I*ordinal,I*cast,U*status,const I*mt,const I*ms,const I*mc){
 I b=batch_id(),i=lane_id();if(i>=N)return;I base=b*N,o=base+i,p=owner[o];ordinal[o]=-1;cast[2*o]=cast[2*o+1]=-1;if(p<0||p>=N||sep[o])return;I pa=base+p,a=rank[o]-start[pa];if(indirect[pa]){ordinal[o]=a;return;}
 I x=base+info[14*pa+4],target=reference[3*x+1];if(target<0||target>=N||a<0||a>=32||a>=argc[pa]){ncc_ptx_atomic_or_u32(status+b,8u);return;}
 I resolved=sig[10*(base+target)+9],definition=resolved>=0?resolved:target;if(definition>=N){ncc_ptx_atomic_or_u32(status+b,8u);return;}I defrow=base+definition,nt=sig[10*defrow+8],ty=expr[8*o+1],fty=-1;
 int extra=a>=nt&&sig[10*defrow+5];if(extra)fty=ty==10?11:ncc_dev_e17c_ppromote(ty);else{I pp=parameter_ptr[b*(N+1)+definition]+a;if(a>=nt||pp<0||pp>=N){ncc_ptx_atomic_or_u32(status+b,8u);return;}I formal=parameter_order[base+pp];if(formal<0||formal>=N){ncc_ptx_atomic_or_u32(status+b,8u);return;}I fr=base+formal;if(!sig[10*fr+6]||(readonly[o]&&!(types[9*fr+3]&2))){ncc_ptx_atomic_or_u32(status+b,8u);return;}fty=types[9*fr+1];}
 I op=ncc_dev_e17e_conv(ty,fty,expr[8*o+7]);if(!ncc_dev_e17ae_direct_value(ty,N,mt,ms,mc,b)||!ncc_dev_e17ae_direct_value(fty,N,mt,ms,mc,b)||op<0){ncc_ptx_atomic_or_u32(status+b,8u);return;}ordinal[o]=a;cast[2*o]=op;cast[2*o+1]=fty;
}
/* Difference-array span marks; parallel prefix scan in launcher. No token walk. */
void ncc_e17ao_variadic_marks(I N,I M,I T,const I*sig,const I*decl,const I*nodes,const I*types,const I*fvar,const I*fcount,const I*cst,I*marks){
 I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,ty=types[9*o+1],fp=ty-2097152;int direct=sig[10*o]&&!sig[10*o+1]&&sig[10*o+2]&&sig[10*o+5];int indirect=(nodes[9*o]==50||sig[10*o+6])&&fp>=0&&fp<256&&fp<fcount[b]&&fvar[b*256+fp]>0;if(!direct&&!indirect)return;
 I d=decl[11*o+4];if(d<0||d>=M)return;const I*c=cst+6*(b*M+d);I lo=imin(imax(c[1],0),T),hi=imin(imax(c[2],0),T);if(hi>lo){ncc_dev_e17c_add(marks+b*(T+1)+lo,1);ncc_dev_e17c_add(marks+b*(T+1)+hi,-1);}
}

void ncc_e17ae_candidates(I N,const I*info,const I*expr,I*candidate,I*callee){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*d=info+14*o;candidate[o]=d[0]&&d[1]==6&&d[3]>=1&&ncc_dev_e17e_fp(expr[8*(b*N+d[4])+1]);callee[o]=d[4];}
void ncc_e17ae_merge_cast(I N,const I*owner,const I*call,const I*indcast,I*cast){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,p=owner[o];if(p>=0&&call[b*N+p]){cast[2*o]=indcast[2*o];cast[2*o+1]=indcast[2*o+1];}}
void ncc_e17ae_ref(I N,const I*ac,const I*decl,const I*reference,const I*expr,const I*meta,I*ref){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,r=reference[3*o+1];if(i<ac[b]&&r>=0&&r<N&&ncc_dev_e17e_fp(expr[8*o+1])&&(meta[b*N+r]&6)&&decl[11*(b*N+r)+9]==decl[11*o+9])ref[o]=1;}
