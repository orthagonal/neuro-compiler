/* Literal bounded E37 array_types.py interning: stable tuple merge,
 * canonical first use, encounter-order scan and descriptor publication. */
#include "legacy/e17_history/native_e2/device.h"
#define CAP 1024
static I ncc_dev_e17t_cl(I x,I n){return imin(imax(x,0),n-1);}
/* Array typedef declarations are not scalar aliases. For the certified direct
 * rank-one/two primitive subset, intern the actual array shape in the existing
 * B3 table. All other typedef array declarators retain the old rejection gate. */
static I ncc_dev_e17t_leaf(const I*t,I lo,I hi){
 I sg=0,us=0,ch=0,sh=0,lg=0,in=0,fl=0,db=0,td=0;
 for(I j=lo;j<hi;j++){I v=t[j];switch(v){case 560:sg++;break;case 567:us++;break;case 540:ch++;break;case 559:sh++;break;case 555:lg++;break;case 554:in++;break;case 549:fl++;break;case 545:db++;break;case 565:td++;break;default:return -1;}}
 if(td!=1||sg+us>1||ch>1||sh>1||lg>2||in>1||ch+sh+(lg>0)>1||(ch&&in)||fl+db>1||!(sg+us+ch+sh+lg+in+fl+db)||((fl||db)&&(sg||us||ch||sh||lg||in)))return -1;
 return fl?10:db?11:(ch?2:sh?4:lg?8:6)+us;
}
static I ncc_dev_e17t_bytes(I t){return t==2||t==3?1:t==4||t==5?2:t==6||t==7||t==10?4:t==8||t==9||t==11?8:0;}
/* key = valid, leaf, inner extent, outer extent, encounter, size */
void ncc_e17t_seed(I N,I M,I T,const I*ac,const I*nodes,const I*decl,const I*cst,const I*terms,const I*arity,const I*prefix,const I*types,const I*arrays,const I*layout,const I*fields,const I*lit,I*keys,I*rank2,I*has,I*tdrows,U*bad){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,k=nodes[9*o],file=nodes[9*o+4]==0,ty=types[9*o+1],d=ncc_dev_e17t_cl(decl[11*o+3],M),lo=imin(imax(cst[6*(b*M+d)+1],0),T),hi=imin(imax(cst[6*(b*M+d)+2],0),T);const I*pr=prefix+3*b*(T+1),*a=arrays+8*o;int st=pr[3*hi+1]>pr[3*lo+1],ex=pr[3*hi+2]>pr[3*lo+2],init=arity[o]==1,active=i<ac[b],r2=active&&(k==38||k==18)&&a[1]&&a[6]==2&&ty>=2&&ty<=11,def=st||(file&&init);I es=layout[11*o+9]/imax(a[7],1);I*z=keys+12*o;z[0]=r2;z[1]=ty;z[2]=0;z[3]=a[3];z[4]=2*(file?i:N+i);z[5]=es*a[3];z[6]=active&&k==38&&a[1]&&((a[6]==1&&def)||(r2&&(def||init)));z[7]=ty;z[8]=r2?a[3]:0;z[9]=a[2];z[10]=z[4]+1;z[11]=es*a[2]*(r2?a[3]:1);rank2[o]=r2;if(r2)ncc_ptx_atomic_or_u32(bad+b,2u);I nm=decl[11*o+5],dc=ncc_dev_e17t_cl(decl[11*o+4],M),dl=cst[6*(b*M+dc)+1],dh=cst[6*(b*M+dc)+2];int td=active&&k==50&&nm>=dl&&nm+1<dh&&terms[b*(T+1)+ncc_dev_e17t_cl(nm+1,T)]==520,recinit=active&&k==38&&ty<-1&&init;I*tr=tdrows+5*o;for(int j=0;j<5;j++)tr[j]=0;
 int tdok=0;if(td&&nm==dl&&decl[11*o+3]>=0&&hi<=T&&dh<=T&&arity[o]==0){
  I leaf=ncc_dev_e17t_leaf(terms+b*(T+1),lo,hi),sz=ncc_dev_e17t_bytes(leaf),rank=(dh-nm-1)/3,dims[2]={0,0};
  tdok=sz>0&&(rank==1||rank==2)&&dh==nm+1+3*rank;
  for(I j=0;j<2;j++)if(j<rank){I p=nm+1+3*j;if(p+2>=dh||p+2>=T){tdok=0;break;}const I*l=lit+7*(b*T+p+1);dims[j]=l[0];if(terms[b*(T+1)+p]!=520||terms[b*(T+1)+p+2]!=521||!l[1]||dims[j]<=0||dims[j]>2147483647LL)tdok=0;}
  if(tdok&&dims[0]>1099511627776LL/sz/imax(dims[1],1))tdok=0;
  if(tdok){I outer=dims[0],inner=rank==2?dims[1]:outer;tr[0]=rank;tr[1]=leaf;tr[4]=sz*outer*(rank==2?inner:1);z[0]=1;z[1]=leaf;z[2]=0;z[3]=inner;z[5]=sz*inner;z[6]=rank==2;z[7]=leaf;z[8]=rank==2?inner:0;z[9]=outer;z[11]=tr[4];}
 }
 if((a[0]&&a[6]>2)||(td&&!tdok)||(recinit&&a[1]&&!def)||(r2&&ex))ncc_ptx_atomic_or_u32(bad+b,1u);I owner=fields[11*o+1];if(fields[11*o]&&owner>=0&&a[0])ncc_ptx_atomic_or_u64((unsigned long long*)(has+b*N+owner),1);}
void ncc_e17t_record_step(I N,const I*types,const I*fields,const I*in,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,ty=types[9*o+1],owner=fields[11*o+1];if(fields[11*o]&&owner>=0&&ty<-1&&ty>=-N&&in[b*N-ty-1])ncc_ptx_atomic_or_u64((unsigned long long*)(out+b*N+owner),1);}
void ncc_e17t_record_gate(I N,const I*ac,const I*nodes,const I*arity,const I*types,const I*has,U*bad){I b=batch_id(),i=lane_id();if(i>=N||i>=ac[b])return;I o=b*N+i,ty=types[9*o+1];if(nodes[9*o]==38&&ty<-1&&arity[o]==1&&has[b*N+ncc_dev_e17t_cl(-ty-1,N)])ncc_ptx_atomic_or_u32(bad+b,1);}
static int ncc_dev_e17t_less(const I*a,const I*b,int mode){if(mode)return a[4]<b[4];if(a[0]!=b[0])return a[0]>b[0];if(a[1]!=b[1])return a[1]<b[1];if(a[2]!=b[2])return a[2]<b[2];if(a[3]!=b[3])return a[3]<b[3];return a[4]<b[4];}
void ncc_e17t_merge(I K,I w,int mode,const I*keys,const I*perm,I*out){I b=batch_id(),j=lane_id();if(j>=K)return;I base=b*K,p=perm[base+j],start=j/(2*w)*(2*w),mid=imin(start+w,K),end=imin(start+2*w,K),left=j<mid,lo=left?mid:start,hi=left?end:mid;const I*x=keys+6*(base+p);while(lo<hi){I m=lo+(hi-lo)/2;const I*y=keys+6*(base+perm[base+m]);if(ncc_dev_e17t_less(y,x,mode))lo=m+1;else hi=m;}I dest=left?j+lo-mid:j-mid+lo;out[base+dest]=p;}
void ncc_e17t_heads(I K,const I*keys,const I*perm,I*head){I b=batch_id(),j=lane_id();if(j>=K)return;I o=b*K+j;const I*x=keys+6*(b*K+perm[o]),*y=keys+6*(b*K+perm[b*K+imax(j-1,0)]);int same=j>0&&x[0]&&y[0]&&x[1]==y[1]&&x[2]==y[2]&&x[3]==y[3];head[o]=same?0:j;}
void ncc_e17t_canon(I K,const I*keys,const I*perm,const I*head,I*canon,I*use){I b=batch_id(),j=lane_id();if(j>=K)return;I base=b*K,i=perm[base+j],p=perm[base+head[base+j]];canon[base+i]=p;use[base+i]=keys[6*(base+i)]&&i==p;}
void ncc_e17t_encounter(I K,const I*perm,const I*use,I*out){I b=batch_id(),j=lane_id();if(j<K)out[b*K+j]=use[b*K+perm[b*K+j]];}
void ncc_e17t_ranks(I K,const I*perm,const I*scan,I*rank,I*count,U*bad){I b=batch_id(),j=lane_id();if(j>=K)return;I o=b*K+j;rank[b*K+perm[o]]=scan[o]-1;if(j==K-1){count[b]=scan[o];if(scan[o]>CAP)ncc_ptx_atomic_or_u32(bad+b,1);}}
void ncc_e17t_publish(I N,const I*keys,const I*canon,const I*use,const I*rank,const I*r2,const U*bad,I*count,I*rows,I*table,I*size,I*complete){I b=batch_id(),i=lane_id(),K=2*N;if(i>=K)return;I o=b*K+i;int gate=(bad[b]&1u)==0;I id=rank[b*K+canon[o]];if(i%2==0){I p=b*N+i/2;rows[3*p]=r2[p]&&gate;rows[3*p+1]=rows[3*p]?1548576+imin(imax(id,0),CAP-1):-1;rows[3*p+2]=keys[6*o+1];}if(use[o]&&gate){I j=b*CAP+id,inner=rank[b*K+canon[b*K+(i/2)*2]];table[2*j]=keys[6*o+2]>0?-500000-inner:keys[6*o+1];table[2*j+1]=keys[6*o+3];size[j]=keys[6*o+5];}if(i==0){if(!gate)count[b]=0;complete[b]=gate||!(bad[b]&2u);}}
void ncc_e17t_slice(I N,const I*types,const I*table,const I*size,const I*count,I*out){I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,t=types[o],j=imin(imax(t-1548576,0),CAP-1),el=table[2*(b*CAP+j)],sz=size[b*CAP+j];out[3*o]=t>=1548576&&t<1548576+CAP&&j<count[b]&&el>=2&&el<=11&&sz>0;I low=el%16777216;int fp=el>=2097152&&el<2097408,ptr=el>=0&&el<134217728&&(low==16||(low>=18&&low<=27)||(low>1048576&&low<2097152)||(el>=16777216&&low>=2097152&&low<2097408));out[3*o+1]=ptr||fp?el+16777216:el<-1?1048576-el:((el>=2&&el<=11)||el==0)?el+16:-1;out[3*o+2]=sz;}

/* The original canonical first-use scan gives the same ID to identical shapes,
 * including direct rank-two arrays and typedef-defined rows. */
void ncc_e17t_typedef_publish(I N,const I*canon,const I*rank,const U*bad,I*td){
 I b=batch_id(),i=lane_id();if(i>=N)return;I o=b*N+i,*z=td+5*o,r=z[0];if(!r)return;
 if(bad[b]&1u){z[0]=0;return;}I j=2*o,inner=rank[2*b*N+canon[j]],full=r==2?rank[2*b*N+canon[j+1]]:inner;
 if(inner<0||inner>=CAP||full<0||full>=CAP){z[0]=0;return;}
 z[2]=r==1?z[1]+16:1548576+inner;z[3]=1548576+full;
}
/* Patch only declarations proven by the original namespace join and exact
 * declarator shape. A parameter of array type adjusts to pointer-to-element;
 * an explicit pointer-to-row does not decay a second time. Other alias uses
 * remain rejected until their layout/initializer/ABI paths are implemented. */
void ncc_e17t_typedef_types(I N,I M,I T,const I*ac,const I*nodes,const I*cst,const I*decl,const I*terms,const I*binding,const I*td,I*types,I*layout){
 I b=batch_id(),i=lane_id();if(i>=N||i>=ac[b])return;I o=b*N+i,k=nodes[9*o],*z=types+9*o;const I*d=decl+11*o,*q=td+5*o,*c=cst+6*b*M,*t=terms+b*(T+1);
 I code=-1,root=-1,depth=0,sz=0,al=0,alias=-1;
 if(k==50&&q[0]){code=1048576-q[3];root=code;sz=q[4];al=ncc_dev_e17t_bytes(q[1]);}
 else if((k==31||k==36)&&d[3]>=0&&d[3]<M){I lo=c[6*d[3]+1],hi=c[6*d[3]+2];if(lo<0||hi!=lo+1||hi>T||t[lo]!=516)return;alias=binding[b*T+lo];if(alias<0||alias>=ac[b]||alias>=N||nodes[9*(b*N+alias)]!=50)return;q=td+5*(b*N+alias);if(!q[0])return;
  if(k==31){I p=nodes[9*o+4],dec=d[4],nm=d[5];if(p<0||p>=ac[b]||nodes[9*(b*N+p)]!=21)return;if(dec<0||dec>=M)return;I dl=c[6*dec+1],dh=c[6*dec+2];if(dl<0||dh> T||nm<dl||nm>=dh||t[nm]!=516||dh!=nm+1)return;I stars=nm-dl;if(stars==0)code=q[2];else if(stars==1&&t[dl]==487&&q[0]==1)code=q[3];else return;root=code>=1548576?1048576-code:code-16;depth=1;sz=al=8;}
  else if(d[2]&&(d[4]<0||(d[4]<M&&c[6*d[4]+1]==c[6*d[4]+2]))){code=1048576-q[3];root=code;sz=q[4];al=ncc_dev_e17t_bytes(q[1]);}
 }
 if(code==-1||sz<=0||al<=0)return;
 z[0]=1;z[1]=code;z[2]=1;z[3]=0;z[4]=root;z[5]=depth;z[6]=alias;z[7]=0;z[8]=1;
 if(layout&&(k==31||k==50)){I*l=layout+11*o;l[8]=1;l[9]=sz;l[10]=al;}
}
void ncc_e17t_typedef_refs(I N,const I*ac,const I*nodes,const I*ref,const I*types,const I*td,I*refs){
 I b=batch_id(),i=lane_id();if(i>=N||i>=ac[b])return;I o=b*N+i,j=ref[3*o+1];if(j<0||j>=ac[b]||nodes[9*(b*N+j)]!=31)return;const I*t=types+9*(b*N+j);I a=t[6];if(t[0]==1&&a>=0&&a<ac[b]&&td[5*(b*N+a)]&&ref[3*o]){refs[2*o]=t[1];refs[2*o+1]=1;}
}
