#include "compiler/middleend/native_e17e/pointer_ops.h"
#include "compiler/middleend/native_e17c/plan_common.h"
void ncc_e17s_plan_decl(I N,const I*ac,const I*nodes,const I*decl,const I*dfs,const I*glob,I*meta,I*fk,I*vk,I*counts){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,k=nodes[9*o],p=imax(nodes[9*o+4],0),f=decl[11*o+9],enter=dfs[2*o];int active=i<ac[b],fn=active&&k==21&&decl[11*o+7]>=0&&nodes[9*o+4]==0,param=active&&k==31&&nodes[9*(b*N+p)]==21&&decl[11*(b*N+p)+7]>=0&&nodes[9*(b*N+p)+4]==0,var=active&&!glob[7*o]&&k==38&&f>=0&&nodes[9*(b*N+p)]==15;meta[o]=(fn?BIT(0):0)|(param?BIT(1):0)|(var?BIT(2):0);fk[o]=enter+(fn?0:4*N);vk[o]=enter+(fn||param||var?0:4*N);if(fn)ncc_dev_e17c_add(counts+6*b+1,1);if(fn||param||var)ncc_dev_e17c_add(counts+6*b+2,1);}
void ncc_e17s_addr_refs(I N,const I*target,const I*reference,const I*decl,const I*types,const I*layout,const I*arrays,const I*stored,const I*glob,I*addr,I*addr_ref){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,base=b*N,j=target[o];addr[o]=0;if(j<0)return;I rb=reference[3*(base+j)+1];if(rb<0)return;I d=base+rb,t=types[9*d+1];if((!glob[7*d+1]&&decl[11*d+9]!=decl[11*o+9])||(types[9*d+3]&&!(glob[7*d+1]&&types[9*d+3]==1))||arrays[8*d]||!(glob[7*d+1]||stored[d]||(t<-1&&layout[11*d+8])))return;addr[o]=1;ncc_dev_e17c_add(addr_ref+base+j,1);}
/* E37 fn_spec: mark file-scope function specifier boundaries and prefix sum.
 * Variadic declarators remain unsupported in this bounded call producer. */
#include "compiler/middleend/native_e17c/plan_common.h"
void ncc_e17s_spec_marks(I N,I M,I T,const I*sig,const I*glob,const I*decl,const I*cst,I*marks){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;if((!sig[10*o]||!sig[10*o+2])&&!glob[7*o+1])return;I d=decl[11*o+3];if(d<0||d>=M)return;const I*c=cst+6*(b*M+d);I l=imin(imax(c[1],0),T),h=imin(imax(c[2],0),T);if(h>l){ncc_dev_e17c_add(marks+b*(T+1)+l,1);ncc_dev_e17c_add(marks+b*(T+1)+h,-1);}}
void ncc_e17s_gate(I N,I T,const I*tc,const I*terms,const I*counts,const I*returns,const I*last,const I*rend,const U*expr_status,const U*static_status,const I*cover,U*status){I b=batch_id(),i=lane_id();if(!i&&(!counts[6*b+1]||(expr_status[b]&~2u)||static_status[b]))ncc_ptx_atomic_or_u32(status+b,16u);if(i<N&&i<counts[6*b+1]&&(returns[b*N+i]!=1||last[b*N+i]!=rend[b*N+i]))ncc_ptx_atomic_or_u32(status+b,32u);if(i<T&&i<tc[b]){I op=terms[b*(T+1)+i];if(op==498||((op==548||op==562)&&cover[b*(T+1)+i]<=0))ncc_ptx_atomic_or_u32(status+b,64u);}}
/* Device-side source names for external function relocation origins. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
void ncc_e17s_origin_names(I N,I T,I S,I L,const I*sig,const I*glob,const I*local,const I*desc,const I*lex,const B*src,I*ids,B*names){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;B*out=names+o*L;ids[o]=-1;out[0]=0;if((!sig[10*o]||!sig[10*o+2])&&!glob[7*o+1])return;if(local[o])return;I t=desc[4*o+2];if(t<0||t>=T)return;I l=lex[4*(b*T+t)],r=lex[4*(b*T+t)+1];if(l<0||r<=l||r>S||r-l>=L)return;for(I j=l;j<r;j++)out[j-l]=src[b*S+j];out[r-l]=0;ids[o]=i;}

void ncc_e17s_data_counts(const I*sc,I*dc){I b=batch_id();if(lane_id()==0){dc[3*b]=sc[2*b];dc[3*b+1]=sc[2*b+1];dc[3*b+2]=0;}}

void ncc_e17s_static_names(I N,const I*globals,const I*sc,I*local){I b=batch_id(),j=lane_id();if(j<N&&j<sc[2*b]){I o=globals[5*(b*N+j)];if(o>=0&&o<N)local[b*N+o]=globals[5*(b*N+j)+4];}}
