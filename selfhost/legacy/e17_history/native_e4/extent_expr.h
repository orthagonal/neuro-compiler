#ifndef NCC_EXTENT_EXPR_H
#define NCC_EXTENT_EXPR_H
#include "compiler/middleend/constants_integer_fold/integer_fold.h"
/* Infix integer constant expression; the S15 typed_constant operations
 * are shared with the AST wave. Precedence is the C17 operator order.
 * Each declarator is independent, with bounded lane-private scratch. */
static I ncc_dev_extent_prec(I o){return o>=1000?11:o==487||o==499||o==480?10:o==489||o==493?9:o==504||o==511?8:o==503||o==506||o==509||o==510?7:o==508||o==479?6:o==482?5:o==522?4:o==572?3:o==483?2:o==574?1:0;}
static int ncc_dev_extent_reduce(I *v,I *types,I *vn,I *ops,I *on){
 if(!*on||!*vn)return 0;I op=ops[--*on],ty=0,r=0;
 if(op>=1000){I a=*vn-1;ty=ncc_dev_const_un(op-1000,types[a],v[a],&r);}
 else {if(*vn<2)return 0;I b=--*vn,a=b-1;ty=ncc_dev_const_binary(op,types[a],v[a],types[b],v[b],&r);}
 if(!ty)return 0;v[*vn-1]=r;types[*vn-1]=ty;return 1;
}
static int ncc_dev_extent_expr(const I*t,const I*l,I p,I end,I *value){
 if(p>=end||end-p>64)return 0;
 I v[64],types[64],ops[64],vn=0,on=0;int want=1;
 for(I j=p;j<end;j++){I op=t[j];
  if(want){if(op==485){ops[on++]=op;continue;}if(ncc_dev_const_unop(op)){ops[on++]=op+1000;continue;}
   const I*q=l+7*j;I ty=op==518&&q[2]?q[3]:op==514&&q[5]?6:0;if(!ncc_dev_const_int(ty))return 0;types[vn]=ty;v[vn++]=ncc_dev_const_norm(ty,(NCCIntBits)(op==514?q[6]:q[4]));want=0;
  }else if(op==486){while(on&&ops[on-1]!=485)if(!ncc_dev_extent_reduce(v,types,&vn,ops,&on))return 0;if(!on)return 0;on--;}
  else {I prec=ncc_dev_extent_prec(op);if(!prec||prec==11)return 0;while(on&&ops[on-1]!=485&&ncc_dev_extent_prec(ops[on-1])>=prec)if(!ncc_dev_extent_reduce(v,types,&vn,ops,&on))return 0;ops[on++]=op;want=1;}
 }
 if(want)return 0;while(on){if(ops[on-1]==485||!ncc_dev_extent_reduce(v,types,&vn,ops,&on))return 0;}if(vn!=1)return 0;
 /* Extents and indices are stored in a signed device lane; don't truncate. */
 if((types[0]&1)&&v[0]<0)return 0;*value=v[0];return 1;
}
/* Return a validated positive fixed bound (or zero for []), with exact end.
 * static is allowed only for the outer parameter bound. */
static int ncc_dev_extent_bracket(const I*t,const I*l,I pos,I hi,int param,I *next,I *value){
 if(pos<0||pos>=hi||t[pos]!=520)return 0;I p=pos+1;int st=0,co=0,re=0;while(param&&p<hi&&(t[p]==562||t[p]==541||t[p]==557)){if(t[p]==562){if(st)return 0;st=1;}else if(t[p]==541)co=1;else re=1;p++;}I end=p;while(end<hi&&t[end]!=521)end++;if(end>=hi)return 0;
 if(end==p){if(!param||st)return 0;*value=0;}else if(!ncc_dev_extent_expr(t,l,p,end,value)||*value<=0||*value>2147483647LL)return 0;
 *next=end+1;return 1;
}
#endif
