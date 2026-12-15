/* Adapted verbatim from archived D5 projection recipes, I fields for device atomic reductions. */
#define K(i) ((int)x[(I)(i)*6])
#define B(i) ((int)x[(I)(i)*6+1])
#define E(i) ((int)x[(I)(i)*6+2])
#define P(i) ((int)x[(I)(i)*6+3])
#define R(i) ((int)x[(I)(i)*6+5])
#define F(i,c) flags[(I)(i)*13+(c)]
#define ROW(i,c) rows[(I)(i)*9+(c)]
static int ncc_dev_e3_ast_coreparent(int k){return k==K_Declarator||k==K_DirectDeclarator||k==K_ParenthesizedDeclarator||k==K_AbstractDeclarator;}
static int ncc_dev_e3_ast_core(int k){return ncc_dev_e3_ast_coreparent(k)||k==K_DeclaratorIdentifier||k==K_Omitted;}
static int ncc_dev_e3_ast_opkind(int k){return k==K_Pointer||k==K_ArraySuffix||k==K_FunctionSuffix;}
static int ncc_dev_e3_ast_item(int k){return k==K_InitDeclarator||k==K_MemberDeclarator;}
static int ncc_dev_e3_ast_agg(int k){return k==K_StructSpecifier||k==K_UnionSpecifier||k==K_EnumSpecifier;}
static int ncc_dev_e3_ast_named(int k){return k==K_FunctionDefinition||k==K_InitDeclarator||k==K_ParameterDeclaration||k==K_MemberDeclarator;}
static int ncc_dev_e3_ast_binary(int k){return k==K_BinaryExpression||k==K_AssignmentExpression||k==K_CommaExpression;}
static int ncc_dev_e3_ast_control(int k){return k==K_IfStatement||k==K_WhileStatement||k==K_SwitchStatement||k==K_CaseStatement||k==K_DefaultStatement||k==K_LabeledStatement||k==K_ForStatement;}
static int ncc_dev_e3_ast_suppressed(int k){switch(k){case K_Designation:case K_TypeName:case K_DefaultAssociation:case K_TagName:case K_MemberName:case K_LabelName:case K_StringToken:case K_TrailingComma:case K_VariadicMarker:case K_DeclaratorIdentifier:case K_ArrayStatic:case K_VLASpecifiedStar:return 1;default:return 0;}}
static int ncc_dev_e3_ast_suppress_children(int k){switch(k){case K_Pointer:case K_ArraySuffix:case K_TypeName:case K_AtomicTypeSpecifier:case K_Designation:case K_IndexDesignator:case K_FieldDesignator:case K_OldStyleDeclarationList:return 1;default:return 0;}}
static int ncc_dev_e3_ast_astkind(int k){switch(k){
case K_IdentifierExpression:return A_DeclRefExpr;case K_IntegerConstant:return A_IntegerLiteral;case K_FloatingConstant:return A_FloatingLiteral;case K_CharacterConstant:return A_CharacterLiteral;case K_StringLiteralSequence:return A_StringLiteral;
case K_BinaryExpression:case K_AssignmentExpression:case K_CommaExpression:return A_BinaryOperator;
case K_PrefixExpression:case K_PostfixExpression:case K_ExtensionExpression:return A_UnaryOperator;case K_ParenthesizedExpression:return A_ParenExpr;case K_CallExpression:return A_CallExpr;case K_SubscriptExpression:return A_ArraySubscriptExpr;case K_ConditionalExpression:return A_ConditionalOperator;case K_MemberExpression:return A_MemberExpr;
case K_SizeofExpression:case K_SizeofType:case K_AlignofType:return A_UnaryExprOrTypeTraitExpr;case K_ReturnStatement:return A_ReturnStmt;case K_CompoundStatement:return A_CompoundStmt;case K_BreakStatement:return A_BreakStmt;case K_ContinueStatement:return A_ContinueStmt;case K_NullStatement:return A_NullStmt;
case K_TranslationUnit:return A_TranslationUnitDecl;case K_FunctionDefinition:return A_FunctionDecl;case K_Declaration:return A_DeclStmt;case K_InitDeclarator:return A_VarDecl;case K_ParameterDeclaration:return A_ParmVarDecl;case K_StructSpecifier:case K_UnionSpecifier:return A_RecordDecl;case K_EnumSpecifier:return A_EnumDecl;case K_Enumerator:return A_EnumConstantDecl;case K_MemberDeclarator:return A_FieldDecl;case K_InitializerList:return A_InitListExpr;case K_CastExpression:return A_CStyleCastExpr;case K_CompoundLiteral:return A_CompoundLiteralExpr;
case K_IfStatement:return A_IfStmt;case K_WhileStatement:return A_WhileStmt;case K_SwitchStatement:return A_SwitchStmt;case K_DoStatement:return A_DoStmt;case K_GotoStatement:return A_GotoStmt;case K_CaseStatement:return A_CaseStmt;case K_DefaultStatement:return A_DefaultStmt;case K_LabeledStatement:return A_LabelStmt;case K_GenericSelection:return A_GenericSelectionExpr;case K_GenericAssociation:return A_GenericAssociation;case K_ForStatement:return A_ForStmt;case K_StaticAssertDeclaration:return A_StaticAssertDecl;case K_BuiltinVAArg:return A_VAArgExpr;case K_BuiltinOffsetof:return A_OffsetOfExpr;case K_ImaginaryConstant:return A_ImaginaryLiteral;default:return 0;}}
static int ncc_dev_e3_ast_isop(int k){return ncc_dev_e3_ast_binary(k)||k==K_PrefixExpression||k==K_PostfixExpression||k==K_MemberExpression;}
static int ncc_dev_e3_ast_clamp0(int x){return x<0?0:x;}
static int ncc_dev_e3_ast_safe(int x,int n){return x>=n?n-1:x;}
typedef struct {I end,first,last,root,dist,name,omit,decl,op,has_suffix,items,nitems,tag,direct,bracket,call,question,selected,td,fun,agg_emit,active,attr,attr_owner,attr_dest,olditem,match,wrap,child;I rank;} Lane;
typedef struct {I key;I lane;} Order;
static void ncc_dev_e3_ast_defer(int i,int slot,int r,int dst,int src,I *reason,I *target,I *source){int j=2*i+slot;reason[j]=r;target[j]=dst;source[j]=src;}
static void ncc_dev_e3_ast_lane_activate(const I *x,int n,int t,const unsigned char *flags,const I *spell,Lane *l,unsigned char *bad,int i){
  int k=K(i),p=P(i),pa=ncc_dev_e3_ast_clamp0(p),pk=p>=0?K(p):-1;Lane *v=l+i;int gp=ncc_dev_e3_ast_clamp0(P(pa));int edge=1;
  if((ncc_dev_e3_ast_coreparent(pk)&&!ncc_dev_e3_ast_core(k)&&!ncc_dev_e3_ast_opkind(k))||ncc_dev_e3_ast_suppress_children(pk)||(pk==K_FunctionSuffix&&!l[pa].selected)||(k==K_FunctionSuffix&&!v->selected)||ncc_dev_e3_ast_suppressed(k))edge=0;
  if((pk==K_DeclarationSpecifiers||pk==K_SpecifierQualifierList)&&!ncc_dev_e3_ast_agg(k)&&k!=K_AlignmentSpecifier&&k!=K_FunctionSpecifier)edge=0;
  if((ncc_dev_e3_ast_agg(k)&&!v->agg_emit)||(k==K_FunctionSpecifier&&!F(B(i),11))||(pk==K_CallExpression&&F(B(pa),1)&&R(i)==R_callee)||(pk==K_BuiltinOffsetof&&k==K_IdentifierExpression))edge=0;
  v->active=edge;
  if(v->attr&&!(K(gp)==K_FunctionDefinition||(K(gp)==K_Declaration&&l[gp].nitems==1)))bad[i]=1;
  int ds=ncc_dev_e3_ast_safe(v->decl,n),dn=l[ds].name;
  if(k==K_ParameterIdentifier){if(v->match<0||!l[pa].selected)bad[i]=1;if(v->match<0)v->match=n-1;}
  if(v->olditem&&(dn==t||K(ncc_dev_e3_ast_clamp0(v->last))!=K_Omitted))bad[i]=1;
  if(v->agg_emit&&(K(gp)==K_FunctionDefinition||K(gp)==K_ParameterDeclaration))bad[i]=1;
 }

static void ncc_dev_e3_ast_lane_project(const I *x,int n,int t,const unsigned char *flags,Lane *l,I *rows,unsigned char *emit,unsigned char *bad,int i){
  int k=K(i),p=P(i),pa=ncc_dev_e3_ast_clamp0(p),pk=p>=0?K(p):-1,b=B(i),e=E(i),ds=ncc_dev_e3_ast_safe(l[i].decl,n),dn=l[ds].name,of=l[ds].op,sp=ncc_dev_e3_ast_safe(l[pa].first,n),fc=ncc_dev_e3_ast_safe(l[i].first,n);Lane *v=l+i;
  int kind=ncc_dev_e3_ast_astkind(k),anchor=ncc_dev_e3_ast_isop(k)?v->direct:b,left=b,right=e-1,origin=i,meta=0,arg=b,arg2=e-1;
  if(k==K_SubscriptExpression&&v->bracket<t)anchor=v->bracket;if(k==K_CallExpression&&v->call<t)anchor=v->call;if(k==K_ConditionalExpression&&v->question<t)anchor=v->question;
  if(k==K_AssignmentExpression&&!F(anchor,2))kind=A_CompoundAssignOperator;
  if(k==K_BreakStatement||k==K_ContinueStatement||k==K_NullStatement)right=b;if(k==K_ReturnStatement&&e>b&&F(e-1,6))right=e-2;
  if(k==K_Declaration&&pk==K_TranslationUnit)kind=0;if(k==K_InitDeclarator&&v->td)kind=A_TypedefDecl;if(v->fun)kind=A_FunctionDecl;
  if(k==K_TranslationUnit||k==K_GenericAssociation)anchor=left=right=-1;
  if(ncc_dev_e3_ast_item(k)){left=k==K_InitDeclarator?B(pa):B(sp);anchor=dn;}if(v->fun)anchor=B(pa);if(k==K_MemberDeclarator&&dn==t)anchor=B(sp);
  if(k==K_ParameterDeclaration){if(dn==t&&of==n&&E(fc)-B(fc)==1&&F(B(fc),8))kind=0;int a=b;if(l[ds].has_suffix)a=of<n&&K(of)==K_ArraySuffix?B(of):l[ds].omit<t?l[ds].omit:b;anchor=dn<t?dn:a;}
  if(v->active&&(k==K_FunctionDefinition||k==K_InitDeclarator)&&dn==t)bad[i]=1;if(v->active&&k==K_FunctionDefinition&&(of==n||K(of)!=K_FunctionSuffix))bad[i]=1;
  if(v->attr){kind=k==K_AlignmentSpecifier?A_AlignedAttr:A_C11NoReturnAttr;right=b;origin=v->attr_owner;}
  if(k==K_ParameterIdentifier){int m=v->match;kind=A_ParmVarDecl;anchor=l[ncc_dev_e3_ast_safe(l[m].decl,n)].name;left=B(ncc_dev_e3_ast_clamp0(P(m)));right=E(m)-1;}
  if(k==K_CallExpression&&F(b,1)){kind=A_AtomicExpr;anchor=b;meta=1;arg=b;}if(k==K_IdentifierExpression&&F(b,0))kind=A_PredefinedExpr;
  if(ncc_dev_e3_ast_named(k)&&dn<t){meta=1;arg=dn;}if(ncc_dev_e3_ast_agg(k)&&v->tag<n){meta=1;arg=B(v->tag);}
  if(k==K_Enumerator||k==K_IdentifierExpression||k==K_ParameterIdentifier)meta=1;if(k==K_ParameterIdentifier)arg=anchor;
  if(k==K_IntegerConstant||k==K_FloatingConstant||k==K_CharacterConstant||k==K_StringLiteralSequence)meta=2;if(ncc_dev_e3_ast_binary(k)){meta=3;arg=anchor;}if(k==K_PrefixExpression||k==K_PostfixExpression){meta=k==K_PrefixExpression?4:5;arg=anchor;}if(k==K_MemberExpression){meta=6;arg=right;arg2=anchor;}if(k==K_GotoStatement){meta=7;arg=b+1;right=e-2;}if(k==K_ExtensionExpression)meta=8;if(k==K_GenericAssociation)meta=K(fc)==K_DefaultAssociation?10:9;
  if(k==K_Omitted&&(pk==K_CaseStatement||pk==K_DefaultStatement||pk==K_LabeledStatement||pk==K_ForStatement)){kind=A_OmittedChild;anchor=left=right=-1;origin=p;}
  emit[i]=v->active&&kind>0;ROW(i,0)=kind;ROW(i,1)=anchor;ROW(i,2)=left;ROW(i,3)=right;ROW(i,5)=origin;ROW(i,6)=meta;ROW(i,7)=arg;ROW(i,8)=arg2;
 }

static void ncc_dev_e3_ast_lane_parent(const I *x,int n,int t,const unsigned char *flags,Lane *l,I *rows,unsigned char *emit,unsigned char *bad,int i){int k=K(i),p=P(i),pk=p>=0?K(p):-1;Lane *v=l+i;v->wrap=k==K_StaticAssertDeclaration&&pk!=K_TranslationUnit&&pk!=K_StructSpecifier&&pk!=K_UnionSpecifier&&pk!=K_EnumSpecifier;if(k==K_StaticAssertDeclaration&&!v->wrap)ROW(i,3)=E(i)-2;if(v->wrap)ROW(i,0)=A_DeclStmt;if(emit[i]&&ROW(i,1)>=0&&(ROW(i,1)<ROW(i,2)||ROW(i,1)>ROW(i,3)||ROW(i,3)>=t))bad[i]=1;if(emit[i]&&ROW(i,4)>=i&&!v->attr)bad[i]=1;}

static void ncc_dev_e3_ast_lane_defer(const I *x,int n,int capacity,const unsigned char *flags,Lane *l,I *rows,unsigned char *emit,unsigned char *bad,I *reason,I *target,I *source,Order *ord,int i){
  int k=K(i),p=P(i),pa=ncc_dev_e3_ast_clamp0(p),pk=p>=0?K(p):-1;Lane *v=l+i;int ds=ncc_dev_e3_ast_safe(v->decl,n),fc=ncc_dev_e3_ast_safe(v->first,n);for(int j=0;j<2;j++)ncc_dev_e3_ast_defer(i,j,-1,i,i,reason,target,source);
  if(emit[i]){switch(k){case K_FunctionDefinition:ncc_dev_e3_ast_defer(i,0,0,i,ds,reason,target,source);break;case K_ParameterDeclaration:ncc_dev_e3_ast_defer(i,0,1,i,i,reason,target,source);break;case K_InitDeclarator:ncc_dev_e3_ast_defer(i,0,2,i,i,reason,target,source);if(v->td)ncc_dev_e3_ast_defer(i,1,3,i,i,reason,target,source);break;case K_MemberDeclarator:ncc_dev_e3_ast_defer(i,0,4,i,p,reason,target,source);break;case K_InitializerList:ncc_dev_e3_ast_defer(i,0,5,i,i,reason,target,source);break;case K_GenericSelection:ncc_dev_e3_ast_defer(i,0,8,i,i,reason,target,source);break;case K_GenericAssociation:ncc_dev_e3_ast_defer(i,0,9,i,fc,reason,target,source);break;default:break;}}
  if(k==K_Designation&&pk==K_InitializerElement&&l[pa].active)ncc_dev_e3_ast_defer(i,0,6,P(pa),i,reason,target,source);if(k==K_Omitted&&pk==K_MemberDeclaration&&l[pa].active)ncc_dev_e3_ast_defer(i,0,7,P(pa),p,reason,target,source);
  int for_extra=pk==K_ForStatement&&R(i)==R_init&&v->active,imag=k==K_ImaginaryConstant&&v->active,pre=k==K_IdentifierExpression&&F(B(i),0)&&v->active,wr=v->wrap&&v->active;int j=capacity+i;emit[j]=for_extra||imag||pre||wr;for(int cc=0;cc<9;cc++)ROW(j,cc)=ROW(i,cc);
  ROW(j,0)=for_extra?A_OmittedChild:imag?(F(B(i),12)?A_FloatingLiteral:A_IntegerLiteral):pre?A_StringLiteral:A_StaticAssertDecl;
  ROW(j,1)=ROW(j,2)=for_extra?-1:B(i);ROW(j,3)=for_extra?-1:wr?E(i)-2:E(i)-1;ROW(j,4)=ROW(j,5)=for_extra?p:i;ROW(j,6)=0;
  if(ROW(i,4)>=0&&l[ROW(i,4)].wrap&&l[ROW(i,4)].active)ROW(i,4)+=capacity;
  int ab=v->direct;I scale=(I)4*n+8,key1=scale*i,key2=for_extra?scale*v->end-1:scale*i+1;if(ab>=0){key1=scale*l[ncc_dev_e3_ast_clamp0(l[ab].attr_dest)].end-2*n+2*i;key2=key1+1;}
  ord[i].key=key1;ord[i].lane=i;ord[j].key=key2;ord[j].lane=j;
 }


