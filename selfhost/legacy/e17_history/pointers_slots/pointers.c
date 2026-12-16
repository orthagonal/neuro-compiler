/* E37 expressions.py object-pointer propagation. Deliberately excludes
 * function-designator/indirect-call, sizeof, rank-two arrays and literals
 * not yet ported. This is a type-analysis stage, not a Plan certificate. */
#include "compiler/middleend/members_plan_emit_plan_masks/pointer_ops.h"
void ncc_e17u_pointer_seed(I N,const I*nodes,const I*types,const I*refs,const I*reference,const I*arrays,const I*matrix,I*info,I*ty,U*status){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,base=b*N;I*d=info+14*o;if(!d[0])return;I k=d[1],rb=reference[3*o+1],j=base+imax(rb,0),callee=base+d[4],cb=reference[3*callee+1],ct=base+imax(cb,0);const I*t=types+9*o,*r=types+9*j,*ar=arrays+8*j;
 if(k==14){int fn=rb>=0&&nodes[9*j]==21,ref=rb>=0&&refs[2*o+1];if(ref){d[9]=refs[2*o];d[13]=0;if(ar[0]){if(matrix[3*j])d[9]=matrix[3*j+1];else if(ar[1]&&ar[6]==1&&r[2]&&r[5]<7)d[9]=ncc_dev_e17e_pointer_to(r[1]);else d[13]=1;}}if(fn){/* direct call callee only; reference return type matches oracle */I p=nodes[9*o+4],po=base+imax(p,0);d[13]=!(p>=0&&nodes[9*po]==6&&info[14*po+4]==i);}if(!ref&&!fn)d[13]=1;}
 if(k==6){if(nodes[9*callee]==14&&cb>=0&&nodes[9*ct]==21&&types[9*ct+2]){d[9]=types[9*ct+1];d[13]=0;}}
 if(k==1||k==28)d[13]=0;
 if(k==4&&(ncc_dev_e17e_ptr(t[1])||ncc_dev_e17e_fp(t[1])))d[13]=0;
 if(k==37&&(d[2]==482||d[2]==487))d[13]=0;
 ty[o]=d[9];if(d[13])ncc_ptx_atomic_or_u32(status+b,1);}

void ncc_e17u_matrix_step(I N,const I*info,const I*ty,const I*table,const I*size,const I*count,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*d=info+14*o;I l=ty[b*N+d[4]],r=ty[b*N+d[5]],id=l-1548576;if(d[0]&&d[1]==1&&d[3]==2&&ncc_dev_e17e_int(r)&&id>=0&&id<1024&&id<count[b]){I el=table[2*(b*1024+id)];if(el>=2&&el<=11&&size[b*1024+id]>0)out[o]=el+16;}}
void ncc_e17u_member_matrix(I N,const I*matrix,const I*layout,const I*fields,const I*types,I*index){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;if(matrix[3*o]){index[5*o+2]=matrix[3*o+1];index[5*o+4]=fields[11*o]&&layout[11*o+4]&&types[9*o]==1;}}
