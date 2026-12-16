/* Literal E37 constants.py. Parallel stable sort, scans, pointer doubling and scatter. */
#include "legacy/e17_history/native_e2/device.h"
static I ncc_dev_e17z_cl(I v,I n){return imin(imax(v,0),n-1);}
static void ncc_dev_e17z_add(I*p,I v){ncc_ptx_atomic_add_u64((unsigned long long*)p,(unsigned long long)v);}
void ncc_e17z_seed(I N,const unsigned char*act,const I*nodes,const I*arity,const I*first,I*en,I*item,I*par,I*anc,I*key){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*a=nodes+9*b*N;I k=a[9*i],p=ncc_dev_e17z_cl(a[9*i+4],N);int e=act[o]&&k==44&&a[9*i+4]==0,m=act[o]&&k==43&&act[b*N+p]&&a[9*p]==44&&a[9*p+4]==0;en[o]=e;item[o]=m;par[o]=act[o]&&k==30&&arity[o]==1?imax(first[o],0):i;anc[o]=act[o]&&a[9*i+4]>=0&&k!=43?p:i;key[o]=a[9*i+5];}
void ncc_e17z_owner_key(I N,const I*nodes,const I*item,const I*perm,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I j=perm[b*N+i],o=b*N+j;out[b*N+i]=item[o]?ncc_dev_e17z_cl(nodes[9*o+4],N):N;}
void ncc_e17z_literal(I N,I T,const I*nodes,const I*terms,const I*arity,const I*first,const I*item,const I*par,const I*lit,I*explicit_,I*ok,I*bits){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*a=nodes+9*b*N,*r=arity+b*N,*f=first+b*N,*t=terms+b*(T+1);I init=par[b*N+imax(f[i],0)],op=t[ncc_dev_e17z_cl(a[9*init+1],T)],k=a[9*init];int sign=k==37&&r[init]==1&&(op==489||op==493);I leaf=sign?imax(f[init],0):init,tok=ncc_dev_e17z_cl(a[9*leaf+1],T);const I*l=lit+7*(b*T+tok);I raw=l[4];int neg=sign&&op==493,ex=item[o]&&r[i]==1;explicit_[o]=ex;ok[o]=ex&&a[9*leaf]==26&&l[2]&&raw>=0&&raw<=2147483647LL+neg;bits[o]=neg?(I)(0ULL-(unsigned long long)raw):raw;}
void ncc_e17z_anchor(I N,const I*nodes,const I*item,const I*perm,const I*explicit_,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;const I*a=nodes+9*b*N,*p=perm+b*N;I j=p[i],o=b*N+j,owner=ncc_dev_e17z_cl(a[9*j+4],N);int head=!i||owner!=ncc_dev_e17z_cl(a[9*p[imax(i-1,0)]+4],N);out[b*N+i]=item[o]&&(head||explicit_[o])?i:-1;}
void ncc_e17z_values(I N,const I*perm,const I*anchor,const I*explicit_,const I*bits,I*val){I b=batch_id(),i=lane_id();if(i>=N)return;const I*p=perm+b*N;I an=imax(anchor[b*N+i],0),j=b*N+p[an],v=explicit_[j]?bits[j]:0;val[b*N+p[i]]=(I)((unsigned long long)v+(unsigned long long)(i-an));}
void ncc_e17z_count(I N,const unsigned char*act,const I*nodes,const I*arity,const I*ordinary,const I*tags,const I*en,const I*item,const I*ok,const I*val,I*pre,I*bad,I*count,I*nr){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,p=b*N+ncc_dev_e17z_cl(nodes[9*o+4],N),ident=b*N+ncc_dev_e17z_cl(tags[10*o],N),v=val[o];int g=item[o]&&(arity[o]==0||ok[o])&&v>=-2147483648LL&&v<=2147483647LL&&ordinary[6*o];pre[o]=g;if(act[o]&&en[p]&&!g)ncc_dev_e17z_add(bad+p,1);if(item[o])ncc_dev_e17z_add(count+p,1);if(en[o])ncc_dev_e17z_add(nr+ident,1);}
void ncc_e17z_valid(I N,const I*tags,const I*en,const I*bad,const I*count,const I*nr,I*valid){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,id=tags[10*o];valid[o]=en[o]&&!bad[o]&&count[o]>0&&id>=0&&nr[b*N+ncc_dev_e17z_cl(id,N)]==1;}
void ncc_e17z_good(I N,const I*nodes,const I*pre,const I*valid,I*good){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;good[o]=pre[o]&&valid[b*N+ncc_dev_e17z_cl(nodes[9*o+4],N)];}
void ncc_e17z_output(I N,const unsigned char*act,const I*nodes,const I*ref,const I*anc,const I*valid,const I*good,const I*val,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,j=anc[o],k=b*N+j,rb=ref[3*o+1],bs=b*N+ncc_dev_e17z_cl(rb,N);int member_anc=act[o]&&act[k]&&nodes[9*k]==43;I*z=out+6*o;z[0]=valid[o];z[1]=good[o];z[2]=val[o];z[3]=act[o]&&nodes[9*o]==14&&rb>=0&&good[bs];z[4]=val[bs];z[5]=member_anc&&j!=i&&good[k];}
/* S15 typed_constant on the existing parallel AST wave. Constant rows
 * shared by assertions and static integer initialization. */
#include "integer_fold.h"
void ncc_e17z_assert_seed(I N,I T,const unsigned char*act,const I*nodes,const I*arity,const I*first,const I*next,const I*terms,const I*decl,const I*lit,const I*opcode,const I*imm,I*as,I*anc,I*info,const I*ty,const I*en){
 I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*a=nodes+9*b*N;I k=a[9*i],p=ncc_dev_e17z_cl(a[9*i+4],N),c=imax(first[o],0),r=imax(next[b*N+c],0),tok=ncc_dev_e17z_cl(a[9*i+1],T),op=terms[b*(T+1)+tok];const I*l=lit+7*(b*T+tok);as[o]=act[o]&&k==49&&(a[9*i+4]==0||a[9*p]==15);anc[o]=act[o]&&a[9*i+4]>=0&&k!=49?p:i;I*z=info+7*o;I t=0,v=0;
 if(act[o]){if(k==26&&l[2]){t=l[3];v=l[4];}else if(k==8&&l[5]){t=6;v=l[6];}else if(k==14&&en[6*o+3]){t=6;v=en[6*o+4];}/* Both sizeof(type) and sizeof(expr) are already certified by
 * expression lowering. The latter has no type-declarator flag. */
 else if(k==36&&opcode[o]==3&&ty[o]==9&&imm[o]>0){t=9;v=imm[o];}}
 z[0]=ncc_dev_const_int(t)?t:0;z[1]=act[o]&&k==30&&arity[o]==1;z[2]=!act[o]?0:k==2&&arity[o]==2&&ncc_dev_const_binop(op)?1:k==37&&arity[o]==1&&ncc_dev_const_unop(op)?2:k==4&&arity[o]==1&&ncc_dev_const_int(ty[o])?3:0;z[3]=z[2]==3?ty[o]:op;z[4]=c;z[5]=r;z[6]=z[0]?ncc_dev_const_norm(t,(NCCIntBits)v):0;
}
void ncc_e17z_assert_within(I N,const unsigned char*act,const I*nodes,const I*as,const I*anc,const I*info,I*within,I*seed){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,j=anc[o],k=b*N+j;within[o]=act[o]&&act[k]&&nodes[9*k]==49&&j!=i&&as[k];seed[3*o]=info[7*o];seed[3*o+1]=info[7*o+6];seed[3*o+2]=0;}
void ncc_e17z_assert_step(I N,const I*within,const I*info,const I*in,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*z=info+7*o,*c=in+3*(b*N+z[4]),*r=in+3*(b*N+z[5]);I t=z[0],v=z[6],d=0;if(z[1]&&c[0]){t=c[0];v=c[1];d=c[2]+1;}else if(z[2]==1&&c[0]&&r[0]){t=ncc_dev_const_binary(z[3],c[0],c[1],r[0],r[1],&v);d=imax(c[2],r[2])+1;}else if(z[2]==2&&c[0]){t=ncc_dev_const_un(z[3],c[0],c[1],&v);d=c[2]+1;}else if(z[2]==3&&c[0]){t=z[3];v=ncc_dev_const_norm(t,(NCCIntBits)c[1]);d=c[2]+1;}out[3*o]=d<=32?t:0;out[3*o+1]=v;out[3*o+2]=d;}
void ncc_e17z_assert_good(I N,const I*nodes,const I*arity,const I*as,const I*info,const I*val,I*good){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;const I*z=info+7*o,*c=val+3*(b*N+z[4]);good[o]=as[o]&&arity[o]==2&&nodes[9*(b*N+z[5])]==34&&c[0]&&c[1]!=0&&c[2]<=32;}
void ncc_e17z_assert_output(I N,const I*within,const I*anc,const I*good,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i;out[2*o]=good[o];out[2*o+1]=within[o]&&good[b*N+anc[o]];}

/* Array bounds may name a previously declared integral enumeration constant.
 * Reuse the scope-resolved token binding and the certified enum value; do not
 * change the literal table (identifiers remain identifiers in expressions).
 * Only the existing rank<=4 single-token extent domain is extended here. */
void ncc_e17z_enum_array_bounds(I N,I M,I T,const I*ac,const I*nodes,const I*cst,const I*decl,const I*terms,const I*first,const I*arity,const I*lit,const I*binding,const I*en,I*out,I*element,const I*types){
 I b=batch_id(),i=lane_id();if(i>=N||i>=ac[b])return;I o=b*N+i;I*z=out+8*o;
 if(nodes[9*o]==31&&!element[o]){
  const I*d=decl+11*o,*c=cst+6*b*M,*t=terms+b*(T+1);I dec=d[4],nm=d[5];if(dec<0||dec>=M)return;I lo=c[6*dec+1],hi=c[6*dec+2],p=nm+1;
  if(nm<lo||p<0||p+3!=hi||hi>T||t[p]!=520||t[p+1]!=516||t[p+2]!=521)return;
  I j=binding[b*T+p+1];if(j<0||j>=i||j>=ac[b]||nodes[9*(b*N+j)]!=31||nodes[9*(b*N+j)+4]!=nodes[9*o+4])return;
  const I *q=types+9*(b*N+j);if(q[0]==1&&q[1]>=2&&q[1]<=9&&q[3]==0)element[o]=1;
  return;
 }
 if(!z[0]||z[1])return; /* previously valid arrays remain unchanged */
 const I*d=decl+11*o,*a=nodes+9*b*N,*c=cst+6*b*M,*t=terms+b*(T+1),*l=lit+7*b*T;
 I k=a[9*i],dec=d[4],nm=d[5];if((k!=18&&k!=38)||dec<0||dec>=M)return;
 I lo=c[6*dec+1],hi=c[6*dec+2],pos=nm+1;if(nm<lo||pos>=hi||hi>T)return;
 I dims[4]={0,0,0,0},rank=0,total=1,f=first[o];int changed=0;
 while(pos<hi&&rank<4){
  if(t[pos]!=520||pos+1>=hi)return;
  I extent=-1,used=0,p=pos+1;
  if(t[p]==521&&rank==0&&k==38&&f>=0&&f<N&&a[9*f]==25){extent=arity[b*N+f];used=2;}
  else if(pos+2<hi&&t[pos+2]==521){
   if(l[7*p+1])extent=l[7*p];
   else if(t[p]==516){I j=binding[b*T+p];if(j<0||j>=ac[b]||j>=N||a[9*j]!=43||!en[6*(b*N+j)+1])return;extent=en[6*(b*N+j)+2];changed=1;}
   used=3;
  }
  /* sizeof of a scope-resolved complete scalar typedef, before layout.
   * The initial type pass resolves aliases using the target ABI. */
  else if(pos+5<hi&&t[p]==561&&t[p+1]==485&&t[p+2]==516&&t[p+3]==486&&t[p+4]==521){
   I j=binding[b*T+p+2];if(j<0||j>=ac[b]||j>=N||a[9*j]!=50)return;
   const I *q=types+9*(b*N+j);I base=q[4],depth=q[5];if(q[0]!=1||depth<0)return;
   extent=depth>0?8:(base==2||base==3)?1:(base==4||base==5)?2:(base==6||base==7||base==10)?4:(base==8||base==9||base==11)?8:0;
   used=6;changed=1;
  }
  else if(pos+4<hi&&t[pos+2]==487&&t[pos+4]==521&&l[7*p+2]&&l[7*(p+2)+2]&&l[7*p+3]==6&&l[7*(p+2)+3]==6){
   I a=l[7*p+4],v=l[7*(p+2)+4];if(a<=0||v<=0||a>2147483647LL/v)return;
   extent=a*v;used=5;changed=1;
  }
  if(!used||extent<=0||extent>2147483647LL||total>9223372036854775807LL/extent)return;
  dims[rank++]=extent;total*=extent;pos+=used;
 }
 if(!changed||pos!=hi||!rank)return;
 z[1]=1;for(I j=0;j<4;j++)z[2+j]=dims[j];z[6]=rank;z[7]=total;element[o]=1;
}
