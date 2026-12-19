#define NCC_BOOT_NEEDS_QSORT 1
#include <stdlib.h>
#include <string.h>
#include "lower_native.h"
#include "schema_native.h"
#include "front_limits.h"
#define K(i) ((int)x[(i)*6])
#define B(i) ((int)x[(i)*6+1])
#define E(i) ((int)x[(i)*6+2])
#define P(i) ((int)x[(i)*6+3])
#define R(i) ((int)x[(i)*6+5])
#define F(i,c) flags[(i)*13+(c)]
#define ROW(i,c) rows[(i)*9+(c)]
static int coreparent(int k){return k==K_Declarator||k==K_DirectDeclarator||k==K_ParenthesizedDeclarator||k==K_AbstractDeclarator;}
static int core(int k){return coreparent(k)||k==K_DeclaratorIdentifier||k==K_Omitted;}
static int opkind(int k){return k==K_Pointer||k==K_ArraySuffix||k==K_FunctionSuffix;}
static int item(int k){return k==K_InitDeclarator||k==K_MemberDeclarator;}
static int agg(int k){return k==K_StructSpecifier||k==K_UnionSpecifier||k==K_EnumSpecifier;}
static int named(int k){return k==K_FunctionDefinition||k==K_InitDeclarator||k==K_ParameterDeclaration||k==K_MemberDeclarator;}
static int binary(int k){return k==K_BinaryExpression||k==K_AssignmentExpression||k==K_CommaExpression;}
static int control(int k){return k==K_IfStatement||k==K_WhileStatement||k==K_SwitchStatement||k==K_CaseStatement||k==K_DefaultStatement||k==K_LabeledStatement||k==K_ForStatement;}
static int suppressed(int k){switch(k){case K_Designation:case K_TypeName:case K_DefaultAssociation:case K_TagName:case K_MemberName:case K_LabelName:case K_StringToken:case K_TrailingComma:case K_VariadicMarker:case K_DeclaratorIdentifier:case K_ArrayStatic:case K_VLASpecifiedStar:return 1;default:return 0;}}
static int suppress_children(int k){switch(k){case K_Pointer:case K_ArraySuffix:case K_TypeName:case K_AtomicTypeSpecifier:case K_Designation:case K_IndexDesignator:case K_FieldDesignator:case K_OldStyleDeclarationList:return 1;default:return 0;}}
static int astkind(int k){switch(k){
case K_IdentifierExpression:return A_DeclRefExpr;case K_IntegerConstant:return A_IntegerLiteral;case K_FloatingConstant:return A_FloatingLiteral;case K_CharacterConstant:return A_CharacterLiteral;case K_StringLiteralSequence:return A_StringLiteral;
case K_BinaryExpression:case K_AssignmentExpression:case K_CommaExpression:return A_BinaryOperator;
case K_PrefixExpression:case K_PostfixExpression:case K_ExtensionExpression:return A_UnaryOperator;case K_ParenthesizedExpression:return A_ParenExpr;case K_CallExpression:return A_CallExpr;case K_SubscriptExpression:return A_ArraySubscriptExpr;case K_ConditionalExpression:return A_ConditionalOperator;case K_MemberExpression:return A_MemberExpr;
case K_SizeofExpression:case K_SizeofType:case K_AlignofType:return A_UnaryExprOrTypeTraitExpr;case K_ReturnStatement:return A_ReturnStmt;case K_CompoundStatement:return A_CompoundStmt;case K_BreakStatement:return A_BreakStmt;case K_ContinueStatement:return A_ContinueStmt;case K_NullStatement:return A_NullStmt;
case K_TranslationUnit:return A_TranslationUnitDecl;case K_FunctionDefinition:return A_FunctionDecl;case K_Declaration:return A_DeclStmt;case K_InitDeclarator:return A_VarDecl;case K_ParameterDeclaration:return A_ParmVarDecl;case K_StructSpecifier:case K_UnionSpecifier:return A_RecordDecl;case K_EnumSpecifier:return A_EnumDecl;case K_Enumerator:return A_EnumConstantDecl;case K_MemberDeclarator:return A_FieldDecl;case K_InitializerList:return A_InitListExpr;case K_CastExpression:return A_CStyleCastExpr;case K_CompoundLiteral:return A_CompoundLiteralExpr;
case K_IfStatement:return A_IfStmt;case K_WhileStatement:return A_WhileStmt;case K_SwitchStatement:return A_SwitchStmt;case K_DoStatement:return A_DoStmt;case K_GotoStatement:return A_GotoStmt;case K_CaseStatement:return A_CaseStmt;case K_DefaultStatement:return A_DefaultStmt;case K_LabeledStatement:return A_LabelStmt;case K_GenericSelection:return A_GenericSelectionExpr;case K_GenericAssociation:return A_GenericAssociation;case K_ForStatement:return A_ForStmt;case K_StaticAssertDeclaration:return A_StaticAssertDecl;case K_BuiltinVAArg:return A_VAArgExpr;case K_BuiltinOffsetof:return A_OffsetOfExpr;case K_ImaginaryConstant:return A_ImaginaryLiteral;default:return 0;}}
static int isop(int k){return binary(k)||k==K_PrefixExpression||k==K_PostfixExpression||k==K_MemberExpression;}
static int clamp0(int x){return x<0?0:x;}
static int safe(int x,int n){return x>=n?n-1:x;}
typedef struct {int end,first,last,root,dist,name,omit,decl,op,has_suffix,items,nitems,tag,direct,bracket,call,question,selected,td,fun,agg_emit,active,attr,attr_owner,attr_dest,olditem,match,wrap,child;int64_t rank;} Lane;
typedef struct {int64_t key;int lane;} Order;
static int ordercmp(const void *a,const void *b){const Order *x=a,*y=b;if(x->key!=y->key)return x->key<y->key?-1:1;return (x->lane>y->lane)-(x->lane<y->lane);}
static void defer(int i,int slot,int r,int dst,int src,int64_t *reason,int64_t *target,int64_t *source){int j=2*i+slot;reason[j]=r;target[j]=dst;source[j]=src;}
static int lane_init(const int64_t *x,int n,int t,Lane *l){
 for(int i=0;i<n;i++){
  if(x[6*i+1]<0||x[6*i+2]<x[6*i+1]||x[6*i+2]>t||x[6*i+3]>=i||x[6*i+3]<-1||(!i&&P(i)!=-1)||(i&&P(i)<0)||(i&&B(i)<B(i-1)))return 0;
  int p=P(i),k=K(i);if(p>=0&&(B(i)<B(p)||E(i)>E(p)))return 0;
  Lane *v=l+i;v->end=i+1;v->first=v->decl=v->op=v->tag=n;v->last=v->items=v->child=-1;v->name=v->omit=v->direct=v->bracket=v->call=v->question=t;v->rank=(int64_t)8*n*n;
  v->root=p>=0&&core(k)&&coreparent(K(p))?l[p].root:i;v->dist=v->root==i?0:l[p].dist+1;
 }
 for(int i=n-1;i>=0;i--){int p=P(i);if(p>=0){if(l[i].end>l[p].end)l[p].end=l[i].end;l[p].first=i;if(l[p].last<0)l[p].last=i;}}
 return 1;
}
static void lane_decl(const int64_t *x,int n,Lane *l){
 for(int i=0;i<n;i++){
  int p=P(i),k=K(i),pa=clamp0(p),cp=p>=0&&coreparent(K(p));Lane *v=l+i;int root=v->root;
  if(k==K_DeclaratorIdentifier&&B(i)<l[root].name)l[root].name=B(i);
  if(k==K_Omitted&&cp&&B(i)<l[root].omit)l[root].omit=B(i);
  if(p>=0&&core(k)&&!cp&&k!=K_Omitted&&l[p].decl==n)l[p].decl=i;
  if(opkind(k)&&cp){int r=l[pa].root;int64_t rank=(int64_t)(n-l[pa].dist)*4*n+(k==K_Pointer?2*n-i:i);if(rank<l[r].rank){l[r].rank=rank;l[r].op=i;}if(k!=K_Pointer)l[r].has_suffix=1;}
  if(item(k)){l[pa].items=i;l[pa].nitems++;}if(k==K_TagName&&l[pa].tag==n)l[pa].tag=i;
 }
}
static void lane_attr(const int64_t *x,int n,int t,const unsigned char *flags,Lane *l,int *prefix){
 for(int i=0;i<n;i++){
  int k=K(i),pa=clamp0(P(i)),ds=safe(l[i].decl,n),of=l[ds].op,sp=safe(l[pa].first,n);Lane *v=l+i;
  v->td=prefix[E(sp)]>prefix[B(sp)];v->fun=k==K_InitDeclarator&&of<n&&K(of)==K_FunctionSuffix&&!v->td;
  if((k==K_FunctionDefinition||v->fun)&&of<n)l[of].selected=1;
  int gp=clamp0(P(pa));v->agg_emit=agg(k)&&((prefix[t+1+E(i)]>prefix[t+1+B(i)])||((K(gp)==K_Declaration||K(gp)==K_MemberDeclaration)&&l[gp].items<0));
  v->attr=k==K_AlignmentSpecifier||(k==K_FunctionSpecifier&&F(B(i),11));v->attr_owner=gp;v->attr_dest=K(gp)==K_FunctionDefinition?gp:l[gp].items;
  v->olditem=k==K_InitDeclarator&&K(gp)==K_OldStyleDeclarationList;
 }
}
static void lane_activate(const int64_t *x,int n,int t,const unsigned char *flags,const int64_t *spell,Lane *l,unsigned char *bad){
 for(int i=0;i<n;i++){
  int k=K(i),p=P(i),pa=clamp0(p),pk=p>=0?K(p):-1;Lane *v=l+i;int gp=clamp0(P(pa));int edge=1;
  if((coreparent(pk)&&!core(k)&&!opkind(k))||suppress_children(pk)||(pk==K_FunctionSuffix&&!l[pa].selected)||(k==K_FunctionSuffix&&!v->selected)||suppressed(k))edge=0;
  if((pk==K_DeclarationSpecifiers||pk==K_SpecifierQualifierList)&&!agg(k)&&k!=K_AlignmentSpecifier&&k!=K_FunctionSpecifier)edge=0;
  if((agg(k)&&!v->agg_emit)||(k==K_FunctionSpecifier&&!F(B(i),11))||(pk==K_CallExpression&&F(B(pa),1)&&R(i)==R_callee)||(pk==K_BuiltinOffsetof&&k==K_IdentifierExpression))edge=0;
  v->active=edge&&(p<0||l[p].active);v->match=n-1;
  if(v->attr&&!(K(gp)==K_FunctionDefinition||(K(gp)==K_Declaration&&l[gp].nitems==1)))bad[i]=1;
  int ds=safe(v->decl,n),dn=l[ds].name;
  if(k==K_ParameterIdentifier){int lf=clamp0(P(l[gp].root)),found=0;int64_t key=B(i)<t?spell[B(i)]:-1;for(int j=0;j<n;j++)if(l[j].olditem&&clamp0(P(clamp0(P(clamp0(P(j))))))==lf){int d=l[safe(l[j].decl,n)].name;if((d<t?spell[d]:-1)==key){v->match=j;found=1;break;}}if(!found||!l[pa].selected)bad[i]=1;}
  if(v->olditem&&(dn==t||K(clamp0(v->last))!=K_Omitted))bad[i]=1;
  if(v->agg_emit&&(K(gp)==K_FunctionDefinition||K(gp)==K_ParameterDeclaration))bad[i]=1;
 }
}
static void lane_tokens(const int64_t *x,int n,int t,const unsigned char *flags,Lane *l){
 /* Direct token ownership: same preorder span rule as tensor_projection. */
 int c=-1;for(int j=0;j<t;j++){while(c+1<n&&B(c+1)<=j)c++;int u=c;while(u>=0&&E(u)<=j)u=P(u);if(u<0||B(u)>j)continue;Lane *v=l+u;if(v->direct==t)v->direct=j;if(F(j,3)&&v->bracket==t)v->bracket=j;if(F(j,4)&&v->call==t)v->call=j;if(F(j,5)&&v->question==t)v->question=j;}
}
static void lane_project(const int64_t *x,int n,int t,const unsigned char *flags,Lane *l,int64_t *rows,unsigned char *emit,unsigned char *bad){
 for(int i=0;i<n;i++){
  int k=K(i),p=P(i),pa=clamp0(p),pk=p>=0?K(p):-1,b=B(i),e=E(i),ds=safe(l[i].decl,n),dn=l[ds].name,of=l[ds].op,sp=safe(l[pa].first,n),fc=safe(l[i].first,n);Lane *v=l+i;
  int kind=astkind(k),anchor=isop(k)?v->direct:b,left=b,right=e-1,origin=i,meta=0,arg=b,arg2=e-1;
  if(k==K_SubscriptExpression&&v->bracket<t)anchor=v->bracket;if(k==K_CallExpression&&v->call<t)anchor=v->call;if(k==K_ConditionalExpression&&v->question<t)anchor=v->question;
  if(k==K_AssignmentExpression&&!F(anchor,2))kind=A_CompoundAssignOperator;
  if(k==K_BreakStatement||k==K_ContinueStatement||k==K_NullStatement)right=b;if(k==K_ReturnStatement&&e>b&&F(e-1,6))right=e-2;
  if(k==K_Declaration&&pk==K_TranslationUnit)kind=0;if(k==K_InitDeclarator&&v->td)kind=A_TypedefDecl;if(v->fun)kind=A_FunctionDecl;
  if(k==K_TranslationUnit||k==K_GenericAssociation)anchor=left=right=-1;
  if(item(k)){left=k==K_InitDeclarator?B(pa):B(sp);anchor=dn;}if(v->fun)anchor=B(pa);if(k==K_MemberDeclarator&&dn==t)anchor=B(sp);
  if(k==K_ParameterDeclaration){if(dn==t&&of==n&&E(fc)-B(fc)==1&&F(B(fc),8))kind=0;int a=b;if(l[ds].has_suffix)a=of<n&&K(of)==K_ArraySuffix?B(of):l[ds].omit<t?l[ds].omit:b;anchor=dn<t?dn:a;}
  if(v->active&&(k==K_FunctionDefinition||k==K_InitDeclarator)&&dn==t)bad[i]=1;if(v->active&&k==K_FunctionDefinition&&(of==n||K(of)!=K_FunctionSuffix))bad[i]=1;
  if(v->attr){kind=k==K_AlignmentSpecifier?A_AlignedAttr:A_C11NoReturnAttr;right=b;origin=v->attr_owner;}
  if(k==K_ParameterIdentifier){int m=v->match;kind=A_ParmVarDecl;anchor=l[safe(l[m].decl,n)].name;left=B(clamp0(P(m)));right=E(m)-1;}
  if(k==K_CallExpression&&F(b,1)){kind=A_AtomicExpr;anchor=b;meta=1;arg=b;}if(k==K_IdentifierExpression&&F(b,0))kind=A_PredefinedExpr;
  if(named(k)&&dn<t){meta=1;arg=dn;}if(agg(k)&&v->tag<n){meta=1;arg=B(v->tag);}
  if(k==K_Enumerator||k==K_IdentifierExpression||k==K_ParameterIdentifier)meta=1;if(k==K_ParameterIdentifier)arg=anchor;
  if(k==K_IntegerConstant||k==K_FloatingConstant||k==K_CharacterConstant||k==K_StringLiteralSequence)meta=2;if(binary(k)){meta=3;arg=anchor;}if(k==K_PrefixExpression||k==K_PostfixExpression){meta=k==K_PrefixExpression?4:5;arg=anchor;}if(k==K_MemberExpression){meta=6;arg=right;arg2=anchor;}if(k==K_GotoStatement){meta=7;arg=b+1;right=e-2;}if(k==K_ExtensionExpression)meta=8;if(k==K_GenericAssociation)meta=K(fc)==K_DefaultAssociation?10:9;
  if(k==K_Omitted&&(pk==K_CaseStatement||pk==K_DefaultStatement||pk==K_LabeledStatement||pk==K_ForStatement)){kind=A_OmittedChild;anchor=left=right=-1;origin=p;}
  emit[i]=v->active&&kind>0;ROW(i,0)=kind;ROW(i,1)=anchor;ROW(i,2)=left;ROW(i,3)=right;ROW(i,5)=origin;ROW(i,6)=meta;ROW(i,7)=arg;ROW(i,8)=arg2;
 }
}
static void lane_parent(const int64_t *x,int n,int t,const unsigned char *flags,Lane *l,int64_t *rows,unsigned char *emit,unsigned char *bad){
 for(int i=0;i<n;i++){int p=P(i);while(p>=0&&!emit[p])p=P(p);if(l[i].attr)p=l[i].attr_dest;ROW(i,4)=p;if(emit[i]&&p>=0)l[p].child=i;}
 for(int i=n-1;i>=0;i--){int k=K(i);if(control(k)&&emit[i]&&l[i].child>=0)ROW(i,3)=ROW(l[i].child,3);if(k==K_DoStatement&&E(i)>B(i)&&F(E(i)-1,6))ROW(i,3)=E(i)-2;}
 /* Static assert wrapper is applied after control-end propagation. */
 for(int i=0;i<n;i++){int k=K(i),p=P(i),pk=p>=0?K(p):-1;Lane *v=l+i;v->wrap=k==K_StaticAssertDeclaration&&pk!=K_TranslationUnit&&pk!=K_StructSpecifier&&pk!=K_UnionSpecifier&&pk!=K_EnumSpecifier;if(k==K_StaticAssertDeclaration&&!v->wrap)ROW(i,3)=E(i)-2;if(v->wrap)ROW(i,0)=A_DeclStmt;if(emit[i]&&ROW(i,1)>=0&&(ROW(i,1)<ROW(i,2)||ROW(i,1)>ROW(i,3)||ROW(i,3)>=t))bad[i]=1;if(emit[i]&&ROW(i,4)>=i&&!v->attr)bad[i]=1;}
}
static int lane_defer(const int64_t *x,int n,const unsigned char *flags,Lane *l,int64_t *rows,unsigned char *emit,unsigned char *bad,int64_t *reason,int64_t *target,int64_t *source,Order *ord){
 int rc=1;
 for(int i=0;i<n;i++){
  int k=K(i),p=P(i),pa=clamp0(p),pk=p>=0?K(p):-1;Lane *v=l+i;int ds=safe(v->decl,n),fc=safe(v->first,n);for(int j=0;j<2;j++)defer(i,j,-1,i,i,reason,target,source);
  if(emit[i]){switch(k){case K_FunctionDefinition:defer(i,0,0,i,ds,reason,target,source);break;case K_ParameterDeclaration:defer(i,0,1,i,i,reason,target,source);break;case K_InitDeclarator:defer(i,0,2,i,i,reason,target,source);if(v->td)defer(i,1,3,i,i,reason,target,source);break;case K_MemberDeclarator:defer(i,0,4,i,p,reason,target,source);break;case K_InitializerList:defer(i,0,5,i,i,reason,target,source);break;case K_GenericSelection:defer(i,0,8,i,i,reason,target,source);break;case K_GenericAssociation:defer(i,0,9,i,fc,reason,target,source);break;default:break;}}
  if(k==K_Designation&&pk==K_InitializerElement&&l[pa].active)defer(i,0,6,P(pa),i,reason,target,source);if(k==K_Omitted&&pk==K_MemberDeclaration&&l[pa].active)defer(i,0,7,P(pa),p,reason,target,source);
  int for_extra=pk==K_ForStatement&&R(i)==R_init&&v->active,imag=k==K_ImaginaryConstant&&v->active,pre=k==K_IdentifierExpression&&F(B(i),0)&&v->active,wr=v->wrap&&v->active;int j=n+i;emit[j]=for_extra||imag||pre||wr;memcpy(rows+9*j,rows+9*i,9*sizeof(int64_t));
  ROW(j,0)=for_extra?A_OmittedChild:imag?(F(B(i),12)?A_FloatingLiteral:A_IntegerLiteral):pre?A_StringLiteral:A_StaticAssertDecl;
  ROW(j,1)=ROW(j,2)=for_extra?-1:B(i);ROW(j,3)=for_extra?-1:wr?E(i)-2:E(i)-1;ROW(j,4)=ROW(j,5)=for_extra?p:i;ROW(j,6)=0;
  if(ROW(i,4)>=0&&l[ROW(i,4)].wrap&&l[ROW(i,4)].active)ROW(i,4)+=n;
  int ab=i;while(ab>=0&&!l[ab].attr)ab=P(ab);int64_t scale=(int64_t)4*n+8,key1=scale*i,key2=for_extra?scale*v->end-1:scale*i+1;if(ab>=0){key1=scale*l[clamp0(l[ab].attr_dest)].end-2*n+2*i;key2=key1+1;}
  ord[i].key=key1;ord[i].lane=i;ord[j].key=key2;ord[j].lane=j;if(bad[i])rc=0;
 }
 return rc;
}
int ncc_lower(const int64_t *x,int n,int t,const unsigned char *flags,const int64_t *spell,int64_t *rows,int64_t *order,unsigned char *emit,int64_t *reason,int64_t *target,int64_t *source,unsigned char *bad){
 if(n<1||n>NCC_FILE_NODES||t<1||t>NCC_FILE_TOKENS)return -1;
 Lane *l=calloc((size_t)n,sizeof(Lane));Order *ord=malloc((size_t)2*n*sizeof(Order));int *prefix=calloc((size_t)(t+1)*2,sizeof(int));if(!l||!ord||!prefix){free(l);free(ord);free(prefix);return -1;}
 int rc=-1;memset(emit,0,(size_t)2*n);memset(bad,0,(size_t)n);
 for(int j=0;j<t;j++){prefix[j+1]=prefix[j]+(F(j,7)!=0);prefix[t+1+j+1]=prefix[t+1+j]+(F(j,9)!=0);}
 if(!lane_init(x,n,t,l))goto done;
 lane_decl(x,n,l);lane_attr(x,n,t,flags,l,prefix);
 lane_activate(x,n,t,flags,spell,l,bad);lane_tokens(x,n,t,flags,l);
 lane_project(x,n,t,flags,l,rows,emit,bad);lane_parent(x,n,t,flags,l,rows,emit,bad);
 rc=lane_defer(x,n,flags,l,rows,emit,bad,reason,target,source,ord);
 qsort(ord,(size_t)2*n,sizeof(Order),ordercmp);for(int i=0;i<2*n;i++)order[i]=ord[i].lane;
 done:free(l);free(ord);free(prefix);return rc;
}
