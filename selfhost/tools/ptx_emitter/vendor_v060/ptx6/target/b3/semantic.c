/* B3 initial AST planner. Consumes neural AST/CST arrays, not a second parser.
 * Explicitly bounded to scalar integer and one-level integer pointer functions,
 * simple typedef aliases, automatic scalar locals, structured branches/loops,
 * and direct calls to definitions in the same translation unit. */
#include "ast.h"
#include "../schema_native.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <limits.h>
#include <math.h>
#include "literal_bytes.h"
#define CAP 65536
#define SYMS 4096
#define FUNS 256
#define DEPTH 128
#define RECORD_BASE 1048576
#define NESTED_PTR_BASE 16777216
#define NESTED_PTR_MAX (NESTED_PTR_BASE*8)
#define RECS 128
#define FN_PTR_BASE (2*RECORD_BASE)
#define FN_PTR_MAX (FN_PTR_BASE+256)
#define FIELDS 128
#define ARRAY_BASE 500000
#define ARRAY_CAP 1024
#define DATA_CAP 2097152
#define GLOBAL_CAP 8192
#define K(n) a->nodes[9*(n)]
#define X(n,j) a->nodes[9*(n)+(j)]
#define D(n,j) a->desc[4*(n)+(j)]
#define C(n,j) a->cst[6*(n)+(j)]
#define FIRST(n) a->first[n]
#define NEXT(n) a->next[n]
#define TOK(i) ((i)>=0&&(i)<a->t?a->word[i]:"")
#define IS(i,s) (!strcmp(TOK(i),s))
typedef struct {const char *name;I type,var;int depth,alias,co;I array; int stored,external; I origin;} Sym;
typedef struct {const char *name;I node,body,ret,argc,pt[AW],pn[AW],pq[AW],args[AW],entry,end;int variadic;I visible;} Fn;
typedef struct {I ret,argc,pt[AW],pq[AW];int variadic;} FnSig;
typedef struct {I elem,count;} Arr;
typedef struct {const char *name;I type,offset,count;int co;} Field;
typedef struct {const char *name;I node,n,size,align;int un;Field field[FIELDS];} Rec;
typedef struct {const Ast *a;Plan *p;Rec rec[RECS];I nr;Sym sy[SYMS];Fn fn[FUNS],decl[FUNS];I nd,ns,global,visible,f,b,depth,breakto,continueto;FnSig sig[256];I nsig;Arr arrays[ARRAY_CAP];I narr;I label_n,label_block[256],label_node[256];int error;} State;
static I reject(State *s,I n,const char *why){if(!s->error)fprintf(stderr,"B3 rejected AST node %lld: %s\n",(long long)n,why);s->error=1;return -1;}
static int intty(I t){return t>=2&&t<=9;}
static int fpty(I t){return t==10||t==11;}
static int scalar(I t){return intty(t)||fpty(t);}
static int funptr(I t){return t>=FN_PTR_BASE&&t<FN_PTR_MAX;}
static int ptrty(I t){return funptr(t)||t==16||(t>=18&&t<=27)||(t>RECORD_BASE&&t<2*RECORD_BASE)||(t>=NESTED_PTR_BASE&&t<NESTED_PTR_MAX);}
static I pointer_to(I t){if(ptrty(t))return t+NESTED_PTR_BASE;if(t< -1)return RECORD_BASE-t;if(scalar(t)||t==0)return t+16;return -1;}
static I pointee(I t){if(t>=NESTED_PTR_BASE&&t<NESTED_PTR_MAX)return t-NESTED_PTR_BASE;if(t>RECORD_BASE&&t<2*RECORD_BASE)return RECORD_BASE-t;if(t>=16&&t<=27)return t-16;return -1;}
static int signedty(I t){return intty(t)&&!(t&1);}
static I promote(I t){return intty(t)&&t<6?6:t;}
static I common(I t,I u){t=promote(t);u=promote(u);return t>u?t:u;}
static int ident(const char *w){if(!(*w=='_'||isalpha((unsigned char)*w)))return 0;for(w++;*w;w++)if(!(*w=='_'||isalnum((unsigned char)*w)))return 0;return 1;}
static Sym *lookup(State *s,const char *name){for(I i=s->ns;i>0;i--)if((!s->depth||i>s->global||i<=s->visible)&&!strcmp(name,s->sy[i-1].name))return s->sy+i-1;return NULL;}
static int bind(State *s,const char *name,I type,I var,int alias,int co){if(!ident(name)||s->ns>=SYMS)return 0;for(I i=s->ns;i>0&&s->sy[i-1].depth==s->depth;i--)if(!strcmp(name,s->sy[i-1].name))return 0;Sym *v=s->sy+s->ns++;v->name=name;v->type=type;v->var=var;v->depth=(int)s->depth;v->alias=alias;v->co=co;v->array=0;v->stored=0;v->external=0;v->origin=-1;return 1;}
static I cchild(const Ast *a,I n,I k){if(n<0||n>=a->n)return -1;for(I i=a->cf[n];i>=0;i=a->cn[i])if(C(i,0)==k)return i;return -1;}
static I arity(const Ast *a,I n){I z=0;for(I i=FIRST(n);i>=0;i=NEXT(i))z++;return z;}
static Rec *record(State *s,const char *name,int un){for(I i=0;i<s->nr;i++)if(s->rec[i].un==un&&!strcmp(s->rec[i].name,name))return s->rec+i;return NULL;}
static int array_dims(const Ast *a,I n,I *dims){I o=D(n,0),dec=cchild(a,o,K_Declarator);if(dec<0)return 0;I r=C(dec,2),nm=D(n,2),j=nm+1;int k=0;if(j==r)return 0;while(j<r){if(k==4||!IS(j,"["))return -1;j++;if(IS(j,"]")){if(k)return -1;I init=FIRST(n);if(init<0||K(init)!=A_InitListExpr)return -1;dims[k++]=arity(a,init);j++;continue;}const char *w=TOK(j);I v=0;if(!*w)return -1;for(;*w;w++){if(*w<'0'||*w>'9')return -1;v=v*10+*w-'0';if(v>65536)return -1;}if(!v||!IS(j+1,"]"))return -1;dims[k++]=v;j+=2;}return k;}
static I array_bound(const Ast *a,I n){I dims[4];int k=array_dims(a,n,dims);return k<0?-1:k?dims[0]:0;}
static I array_type(State *s,I t,I count){if(count<=0)return -1;for(I i=0;i<s->narr;i++)if(s->arrays[i].elem==t&&s->arrays[i].count==count)return -ARRAY_BASE-i;if(s->narr>=ARRAY_CAP)return -1;s->arrays[s->narr].elem=t;s->arrays[s->narr].count=count;return -ARRAY_BASE-s->narr++;}
static Arr *arr_type(State *s,I t){return t<=-ARRAY_BASE&&t> -ARRAY_BASE-s->narr?s->arrays+(-t-ARRAY_BASE):NULL;}
static I base_spec(State *s,I n,I k,I spec,int *co){const Ast *a=s->a;if(spec<0)return reject(s,n,"missing type specifier");I base=-1,sg=0,us=0,ch=0,sh=0,lg=0,in=0,vo=0,alias=0,fp=0;*co=0;
 for(I i=C(spec,1);i<C(spec,2);i++){if(IS(i,"struct")||IS(i,"union")){if(i+1>=C(spec,2)||alias++)return reject(s,n,"record specifier");int un=IS(i,"union");I agg=cchild(a,spec,un?K_UnionSpecifier:K_StructSpecifier);if(agg<0||C(agg,1)!=i)return reject(s,n,"record syntax");Rec *r=NULL;for(I j=0;j<s->nr;j++)if(D(s->rec[j].node,0)==agg)r=s->rec+j;if(!r){I tag=cchild(a,agg,K_TagName);if(tag>=0)r=record(s,TOK(C(tag,1)),un);}if(!r)return reject(s,n,"unknown record tag");base=-r->node-1;i=C(agg,2)-1;}else if(IS(i,"signed"))sg++;else if(IS(i,"unsigned"))us++;else if(IS(i,"char"))ch++;else if(IS(i,"short"))sh++;else if(IS(i,"long"))lg++;else if(IS(i,"int"))in++;else if(IS(i,"void"))vo++;else if(IS(i,"float")||IS(i,"double")){if(fp)return reject(s,n,"duplicate float specifier");fp=IS(i,"float")?10:11;}else if(IS(i,"const"))*co=1;else if(IS(i,"typedef")&&k==A_TypedefDecl){}else if((IS(i,"extern")||IS(i,"static"))&&(k==A_FunctionDecl||k==A_VarDecl)){}else{Sym *v=lookup(s,TOK(i));if(!v||!v->alias||alias++)return reject(s,n,"unsupported type or qualifier");base=v->type;if(v->co)*co=v->co;}}
 if(fp&&(sg+us+ch+sh+lg+in+vo+alias))return reject(s,n,"unsupported floating specifier");if(sg+us>1||ch>1||sh>1||lg>2||in>1||vo>1||ch+sh+(lg>0)>1||(ch&&in)||(vo&&(sg+us+ch+sh+lg+in))||(alias&&(sg+us+ch+sh+lg+in+vo)))return reject(s,n,"invalid primitive type");if(!alias){if(!sg&&!us&&!ch&&!sh&&!lg&&!in&&!vo&&!fp)return reject(s,n,"implicit int unsupported");base=fp?fp:vo?0:(ch?2:sh?4:lg?8:6)+us;}return base;}
static I intern_sig(State *s,const FnSig *x){for(I i=0;i<s->nsig;i++){FnSig *v=s->sig+i;if(v->ret!=x->ret||v->argc!=x->argc||v->variadic!=x->variadic)continue;int same=1;for(I j=0;j<x->argc;j++)if(v->pt[j]!=x->pt[j]||v->pq[j]!=x->pq[j])same=0;if(same)return FN_PTR_BASE+i;}if(s->nsig>=256)return -1;memcpy(s->sig+s->nsig,x,sizeof(FnSig));return FN_PTR_BASE+s->nsig++;}
/* Only an ordinary single-level function pointer with fixed scalar/pointer
 * parameters. Inspect frozen CST declarator/suffix children, not raw C parsing. */
static I function_ptr_decl(State *s,I n,I base,I dec,I nm,int co){const Ast *a=s->a;I d=cchild(a,dec,K_DirectDeclarator);if(d<0)d=dec;I par=cchild(a,d,K_ParenthesizedDeclarator),suf=cchild(a,d,K_FunctionSuffix);if(par<0||suf<0||co||!scalar(base)&&!ptrty(base)&&base!=0)return -1;I lo=C(par,1),hi=C(par,2);if(hi-lo!=4||nm!=lo+2||!IS(lo,"(")||!IS(lo+1,"*")||!IS(hi-1,")")||C(suf,1)!=hi||C(suf,2)!=C(dec,2))return -1;FnSig sig={0};sig.ret=base;
 for(I j=a->cf[suf];j>=0;j=a->cn[j]){if(C(j,0)==K_Omitted)continue;if(C(j,0)==K_VariadicMarker)return -1;if(C(j,0)!=K_ParameterDeclaration||sig.argc>=AW)return -1;I spec=cchild(a,j,K_DeclarationSpecifiers),decl=cchild(a,j,K_Declarator);if(decl<0)decl=cchild(a,j,K_AbstractDeclarator);int q=0;I t=base_spec(s,n,A_ParmVarDecl,spec,&q);if(t==-1)return -1;if(decl>=0){I l=C(decl,1),r=C(decl,2);int levels=0;while(l<r&&IS(l,"*")){t=pointer_to(t);l++;levels++;}if(l<r&&l+1==r&&ident(TOK(l)))l++;if(l!=r||t<0||q&&levels>1)return -1;if(levels&&q)q=2;}if(t==0&&sig.argc==0&&a->cn[j]<0)continue;if(!scalar(t)&&!ptrty(t))return -1;sig.pt[sig.argc]=t;sig.pq[sig.argc++]=q&2;}
 return intern_sig(s,&sig);}
static I fn_type(State *s,const Fn *f){FnSig sig={0};sig.ret=f->ret;sig.argc=f->argc;sig.variadic=f->variadic;for(I j=0;j<f->argc;j++){sig.pt[j]=f->pt[j];sig.pq[j]=f->pq[j]&2;}return intern_sig(s,&sig);}
static I dtype(State *s,I n,int *co){const Ast *a=s->a;I o=D(n,0),k=K(n),owner=(C(o,0)==K_InitDeclarator||C(o,0)==K_MemberDeclarator)?C(o,3):o;I spec=cchild(a,owner,K_DeclarationSpecifiers),dec=cchild(a,o,K_Declarator);if(spec<0)spec=cchild(a,owner,K_SpecifierQualifierList);if((k==A_ParmVarDecl||k==A_FunctionDecl)&&dec<0)dec=cchild(a,o,K_AbstractDeclarator);int typeexpr=k==A_CStyleCastExpr||(k==A_UnaryExprOrTypeTraitExpr&&C(o,0)==K_SizeofType);if(typeexpr){o=cchild(a,o,K_TypeName);spec=cchild(a,o,K_SpecifierQualifierList);dec=cchild(a,o,K_AbstractDeclarator);}I base=base_spec(s,n,k,spec,co);if(base==-1)return -1;
 if(dec>=0){I l=C(dec,1),r=C(dec,2),nm=D(n,2);int abstract=typeexpr||(k==A_ParmVarDecl&&D(n,1)==0);I stop=abstract?r:nm;
  if(!abstract&&(nm<l||nm>=r||!ident(TOK(nm))))return reject(s,n,"declarator name");
  if(!abstract&&stop>l&&IS(l,"(")){I ft=function_ptr_decl(s,n,base,dec,nm,*co);if(ft<0)return reject(s,n,"unsupported function pointer declarator");return ft;}
  if(stop>l){int levels=0;for(I j=l;j<stop;j++){if(!IS(j,"*"))return reject(s,n,"unsupported pointer declarator");levels++;}
   /* Nested qualifiers need a separate per-level type table. Fail closed. */
   if((levels>1||ptrty(base))&&*co)return reject(s,n,"nested pointer qualifier");if(k==A_CStyleCastExpr&&*co)return reject(s,n,"cast qualifier");
   for(int j=0;j<levels;j++){base=pointer_to(base);if(base<0||base>=NESTED_PTR_MAX)return reject(s,n,"pointer depth/type");}if(*co)*co=2;
  }
  if(!abstract){if(k==A_FunctionDecl){if(nm+3>=r||!IS(nm+1,"(")||!IS(r-1,")"))return reject(s,n,"function declarator");I old=cchild(a,o,K_OldStyleDeclarationList);if(old>=0&&C(old,1)!=C(old,2))return reject(s,n,"old-style declaration");}else if(nm+1!=r){I dims[4];int nd=array_dims(a,n,dims);if((k!=A_VarDecl&&k!=A_FieldDecl)||nd<=0||dims[0]<=0||(!scalar(base)&&!ptrty(base)&&base>=-1))return reject(s,n,"non-scalar declarator");for(int j=nd-1;j>0;j--){base=array_type(s,base,dims[j]);if(base==-1)return reject(s,n,"array type capacity");}}}
 }
 else if(!typeexpr)return reject(s,n,"missing declarator");if(!scalar(base)&&!ptrty(base)&&base!=0&&!(base<-1&&(k==A_TypedefDecl||k==A_VarDecl||k==A_FieldDecl||typeexpr)))return reject(s,n,"type outside subset");return base;}
static I typesize(I t){if(t==2||t==3)return 1;if(t==4||t==5)return 2;if(t==6||t==7||t==10)return 4;if(t==8||t==9||t==11||ptrty(t))return 8;return 0;}
static Rec *record_type(State *s,I t){for(I i=0;i<s->nr;i++)if(-s->rec[i].node-1==t)return s->rec+i;return NULL;}
static I size_of(State *s,I t){Arr *a=arr_type(s,t);if(a){I z=size_of(s,a->elem);return z>0&&z<=DATA_CAP/a->count?z*a->count:0;}Rec *r=record_type(s,t);return r?r->size:typesize(t);}
static I align_of(State *s,I t){Arr *a=arr_type(s,t);if(a)return align_of(s,a->elem);Rec *r=record_type(s,t);return r?r->align:typesize(t);}
static int add_record(State *s,I n){
 const Ast *a=s->a;I o=D(n,0),tag=cchild(a,o,K_TagName);int un=C(o,0)==K_UnionSpecifier;
 if(s->nr>=RECS)return 0;const char *name="";
 if(tag>=0){if(C(tag,2)-C(tag,1)!=1||!ident(TOK(C(tag,1))))return 0;name=TOK(C(tag,1));if(record(s,name,un))return 0;}
 else if(FIRST(n)<0)return 0;
 Rec *r=s->rec+s->nr++;r->name=name;r->node=n;r->un=un;r->align=1;
 for(I i=FIRST(n);i>=0;i=NEXT(i)){
  if(K(i)!=A_FieldDecl||r->n>=FIELDS)return 0;I d=D(i,0),dec=cchild(a,d,K_Declarator);if(dec<0||C(dec,2)!=C(d,2))return 0;
  int co;I t=dtype(s,i,&co),sz=size_of(s,t),al=align_of(s,t),count=array_bound(a,i);if(!sz||!al||count<0)return 0;if(count)sz*=count;
  const char *nm=TOK(D(i,2));for(I j=0;j<r->n;j++)if(!strcmp(nm,r->field[j].name))return 0;
  I off=un?0:(r->size+al-1)/al*al;Field *f=r->field+r->n++;f->name=nm;f->type=t;f->offset=off;f->count=count;f->co=co;if(off+sz>r->size)r->size=off+sz;if(al>r->align)r->align=al;
 }
 if(r->n)r->size=(r->size+r->align-1)/r->align*r->align;return 1;
}
static I newvar(State *s,I t){Plan *p=s->p;if(p->nv>=CAP)return reject(s,-1,"variable capacity");I v=p->nv-p->vp[s->f];p->vt[p->nv++]=t;return v;}
static I block(State *s){Plan *p=s->p;if(p->nb>=CAP)return reject(s,-1,"block capacity");I b=p->nb++;p->blocks[4*b]=s->f;p->blocks[4*b+1]=0;return b;}
static I emit(State *s,I op,I ty,I n,I a0,I a1,I imm,I var,I mem,I t0,I t1){Plan *p=s->p;if(s->error||s->b<0||p->ne>=CAP)return reject(s,n,"event capacity or terminated block");I i=p->ne++;I r[]={op,ty,s->b,s->f,n,imm,var};memcpy(p->ev+7*i,r,sizeof r);p->args[AW*i]=a0;p->args[AW*i+1]=a1;for(int j=2;j<AW;j++)p->args[AW*i+j]=-1;p->targets[2*i]=t0;p->targets[2*i+1]=t1;p->mem[i]=mem;p->order[i]=i;if(op==OP_ret||op==OP_br||op==OP_cbr){p->blocks[4*s->b+3]=1;for(int j=0;j<2;j++){I t=p->targets[2*i+j];if(t>=0){p->edges[2*p->nedge]=s->b;p->edges[2*p->nedge+1]=t;p->nedge++;}}s->b=-1;}return i;}
static I val(State *s,I op,I ty,I n,I x,I y,I imm){return emit(s,op,ty,n,x,y,imm,-1,-1,-1,-1);}
static I rd(State *s,I v,I n){if(v<0)return reject(s,n,"variable id");return emit(s,OP_read,s->p->vt[s->p->vp[s->f]+v],n,-1,-1,0,v,-1,-1,-1);}
static I wr(State *s,I v,I x,I n){return emit(s,OP_write,s->p->vt[s->p->vp[s->f]+v],n,x,-1,0,v,-1,-1,-1);}
static I ty(State *s,I x){return x>=0&&x<s->p->ne?s->p->ev[7*x+1]:-1;}
static I cast(State *s,I x,I t,I n){I f=ty(s,x);if(x<0)return -1;if(t==f)return x;if(scalar(t)&&scalar(f))return val(s,OP_cast,t,n,x,-1,0);if(ptrty(t)&&ptrty(f)&&!funptr(t)&&!funptr(f)&&(t==16||f==16))return val(s,OP_ptrcast,t,n,x,-1,0);if(ptrty(t)&&intty(f)&&s->p->ev[7*x]==OP_const&&s->p->ev[7*x+5]==0)return val(s,OP_const,t,n,-1,-1,0);return reject(s,n,"unsupported conversion");}
static I jump(State *s,I b,I n){if(s->b<0)return 0;return emit(s,OP_br,0,n,-1,-1,0,-1,-1,b,-1);}
static I truth(State *s,I x,I n){if(!scalar(ty(s,x))&&!ptrty(ty(s,x)))return reject(s,n,"condition type");if(fpty(ty(s,x))){I z=val(s,OP_const,ty(s,x),n,-1,-1,0);return val(s,OP_fne,6,n,x,z,0);}return val(s,OP_bool,6,n,x,-1,0);}
static I branch(State *s,I x,I t,I f,I n){x=truth(s,x,n);return emit(s,OP_cbr,0,n,x,-1,0,-1,-1,t,f);}
static I effect(State *s,I op,I t,I n,I x,I y,I imm){I m=rd(s,0,n),v=emit(s,op,t,n,x,y,imm,-1,m,-1,-1);wr(s,0,v,n);return v;}
static I literal(State *s,I n){const Ast *a=s->a;const char *w=TOK(X(n,1));if(!isdigit((unsigned char)*w))return reject(s,n,"integer literal");char *end;errno=0;unsigned long long v=strtoull(w,&end,0);if(errno||end==w)return reject(s,n,"integer literal range");char suf[4];int k=0;while(*end&&k<3)suf[k++]=(char)tolower((unsigned char)*end++);suf[k]=0;if(*end||!( !strcmp(suf,"")||!strcmp(suf,"u")||!strcmp(suf,"l")||!strcmp(suf,"ul")||!strcmp(suf,"lu")||!strcmp(suf,"ll")||!strcmp(suf,"ull")||!strcmp(suf,"llu")))return reject(s,n,"integer suffix");int u=strchr(suf,'u')!=NULL,l=strchr(suf,'l')!=NULL,decimal=w[0]!='0';I t;if(u)t=l||v>UINT32_MAX?9:7;else if(l)t=v<=INT64_MAX?8:(!decimal?9:-1);else t=v<=INT32_MAX?6:!decimal&&v<=UINT32_MAX?7:v<=INT64_MAX?8:!decimal?9:-1;if(t<0)return reject(s,n,"integer literal range");I bits;uint64_t vv=(uint64_t)v;memcpy(&bits,&vv,8);return val(s,OP_const,t,n,-1,-1,bits);}
static int finite64(double d){uint64_t bits;double copy=d;memcpy(&bits,&copy,8);return ((bits>>52)&2047)!=2047;}
static I fp_literal(State *s,I n){const Ast *a=s->a;const char *w=TOK(X(n,1));size_t len=strlen(w);if(!len)return reject(s,n,"floating literal");char *end;I t=11,bits=0;errno=0;if(w[len-1]=='f'||w[len-1]=='F'){t=10;float v=strtof(w,&end);int32_t raw;if(end!=w+len-1||!finite64(v))return reject(s,n,"float literal range or suffix");memcpy(&raw,&v,4);bits=raw;}else{double v=strtod(w,&end);if(end!=w+len||!finite64(v))return reject(s,n,"double literal range or suffix");memcpy(&bits,&v,8);}return val(s,OP_const,t,n,-1,-1,bits);}
static I expr(State *s,I n,int depth);
static Fn *visible_fn(State *s,const char *name,I *f){*f=-1;for(I i=0;i<s->p->nf;i++)if(!strcmp(s->fn[i].name,name))*f=i;Fn *fn=NULL;I origin=s->fn[s->f].node;for(I i=0;i<s->nd;i++)if(s->decl[i].node<origin&&!strcmp(s->decl[i].name,name))fn=s->decl+i;if(*f>=0&&(s->fn[*f].node<=origin||fn))fn=s->fn+*f;else *f=-1;return fn;}
static int call_args(const Ast *a,I n,I *out,I *num){if(n<0)return 0;if(K(n)==A_BinaryOperator&&C(D(n,0),0)==K_CommaExpression){I x=FIRST(n);if(x<0||NEXT(x)<0||NEXT(NEXT(x))>=0)return 0;return call_args(a,x,out,num)&&call_args(a,NEXT(x),out,num);}if(*num>=AW)return 0;out[(*num)++]=n;return 1;}

static Sym *ref(State *s,I n);
static Field *member(State *s,I t,const char *name){Rec *r=record_type(s,pointee(t));if(!r)return NULL;for(I k=0;k<r->n;k++)if(!strcmp(r->field[k].name,name))return r->field+k;return NULL;}
static I symaddr(State *s,Sym *v,I n){if(v->external)return val(s,v->external==1?OP_extaddr:OP_globaladdr,v->array?v->type:pointer_to(v->type),n,-1,-1,v->origin);if(v->stored)return rd(s,v->var,n);return reject(s,n,"object not addressable");}
static I symread(State *s,Sym *v,I n){if(v->external||v->stored){I p=symaddr(s,v,n);if(v->array)return p;if(v->type<-1)return reject(s,n,"record value outside subset");return effect(s,OP_load,v->type,n,p,-1,0);}return rd(s,v->var,n);}
static I address(State *s,I n,int depth,I *value_type){
 const Ast *a=s->a;if(n<0||depth>DEPTH)return reject(s,n,"lvalue depth");I x=FIRST(n);
 if(K(n)==A_ParenExpr&&x>=0)return address(s,x,depth+1,value_type);
 if(K(n)==A_DeclRefExpr){Sym *v=ref(s,n);if(v&&(v->external||v->stored)){*value_type=v->type;return symaddr(s,v,n);}}
 if(K(n)==A_UnaryOperator&&IS(X(n,1),"*")&&x>=0){I v=expr(s,x,depth+1);if(ptrty(ty(s,v))&&size_of(s,pointee(ty(s,v)))){*value_type=pointee(ty(s,v));return v;}}
 if(K(n)==A_ArraySubscriptExpr&&arity(a,n)==2){I v=expr(s,x,depth+1),i=expr(s,NEXT(x),depth+1),t=pointee(ty(s,v));if(ptrty(ty(s,v))&&size_of(s,t)&&intty(ty(s,i))){*value_type=t;I j=cast(s,i,8,n);if(t<-1){I bytes=size_of(s,t),z=val(s,OP_const,8,n,-1,-1,bytes),off=val(s,OP_mul,8,n,j,z,0),b=val(s,OP_ptrcast,19,n,v,-1,0),q=val(s,OP_gep,19,n,b,off,0);return val(s,OP_ptrcast,ty(s,v),n,q,-1,0);}return val(s,OP_gep,ty(s,v),n,v,j,0);}}
 if(K(n)==A_MemberExpr&&arity(a,n)==1){
  I base=-1,v=IS(X(n,1),"->")?expr(s,x,depth+1):address(s,x,depth+1,&base),t=ty(s,v);for(I j=0;j<s->nr;j++){Rec *r=s->rec+j;if(t!=RECORD_BASE+r->node+1)continue;
   for(I k=0;k<r->n;k++)if(!strcmp(r->field[k].name,TOK(D(n,2)))){I ft=r->field[k].type;*value_type=ft;return val(s,OP_fieldptr,pointer_to(ft),n,v,-1,r->field[k].offset);}}
 }
 return reject(s,n,"unsupported lvalue address");
}
static Sym *ref(State *s,I n){const Ast *a=s->a;if(n<0||K(n)!=A_DeclRefExpr)return NULL;Sym *v=lookup(s,TOK(X(n,1)));return v&&!v->alias?v:NULL;}
/* Qualifier metadata stays in the semantic planner; the wire pointer type
 * remains the unqualified machine representation. Only direct references
 * and parenthesized references can carry qualified pointers in this subset. */
static I static_type(State *s,I n){const Ast *a=s->a;if(n<0)return -1;I x=FIRST(n);if(K(n)==A_DeclRefExpr){Sym *v=ref(s,n);return v?v->type:-1;}if(K(n)==A_ParenExpr)return static_type(s,x);if(K(n)==A_UnaryOperator&&IS(X(n,1),"*"))return pointee(static_type(s,x));if(K(n)==A_ArraySubscriptExpr){I t=static_type(s,x);Arr *ar=arr_type(s,t);return ar?ar->elem:pointee(t);}if(K(n)==A_MemberExpr){I t=static_type(s,x);if(!IS(X(n,1),"->"))t=pointer_to(t);Field *f=member(s,t,TOK(D(n,2)));return f?(f->count?pointer_to(f->type):f->type):-1;}return -1;}
static Field *lvalue_field(State *s,I n){const Ast *a=s->a;if(n<0||K(n)!=A_MemberExpr)return NULL;I t=static_type(s,FIRST(n));if(!IS(X(n,1),"->"))t=pointer_to(t);return member(s,t,TOK(D(n,2)));}
static int readonly_ptr(State *s,I n){const Ast *a=s->a;if(n<0)return 0;while(K(n)==A_ParenExpr&&FIRST(n)>=0)n=FIRST(n);Sym *v=ref(s,n);if(v)return ptrty(v->type)&&(v->co&2);if(K(n)==A_MemberExpr){Field *f=lvalue_field(s,n);return f&&(f->co&2);}if(K(n)==A_BinaryOperator&&(IS(X(n,1),"+")||IS(X(n,1),"-"))){I l=FIRST(n);return l>=0&&(readonly_ptr(s,l)||readonly_ptr(s,NEXT(l)));}if(K(n)==A_ConditionalOperator){I l=FIRST(n);if(l>=0&&NEXT(l)>=0)return readonly_ptr(s,NEXT(l))||readonly_ptr(s,NEXT(NEXT(l)));}return 0;}
static int readonly_lvalue(State *s,I n){const Ast *a=s->a;if(n<0)return 0;while(K(n)==A_ParenExpr&&FIRST(n)>=0)n=FIRST(n);if(K(n)==A_MemberExpr){I t=static_type(s,FIRST(n));if(!IS(X(n,1),"->"))t=pointer_to(t);Field *f=member(s,t,TOK(D(n,2)));if(!f)return 1;if(f->count||(f->co&1))return 1;}return (K(n)==A_MemberExpr||K(n)==A_ArraySubscriptExpr||(K(n)==A_UnaryOperator&&IS(X(n,1),"*")))&&readonly_ptr(s,FIRST(n));}
static int readonly_value(State *s,I v){Plan *p=s->p;if(v<0||v>=p->ne)return 0;I n=p->ev[7*v+4];return ptrty(ty(s,v))&&readonly_ptr(s,n);}
static I assign(State *s,I n,I lhs,I rhs,int depth){Sym *v=ref(s,lhs);if(v){if((v->co&1)||v->array||(!(v->co&2)&&readonly_value(s,rhs)))return reject(s,n,"const or array assignment");I x=cast(s,rhs,v->type,n);if(v->external||v->stored)effect(s,OP_store,0,n,symaddr(s,v,n),x,0);else wr(s,v->var,x,n);return x;}if(readonly_lvalue(s,lhs))return reject(s,n,"store through const pointer");I t,p=address(s,lhs,depth+1,&t);if(p<0)return -1;if(readonly_value(s,rhs)){Field *field=lvalue_field(s,lhs);if(!field||!(field->co&2))return reject(s,n,"discarded stored qualifier");}I x=cast(s,rhs,t,n);effect(s,OP_store,0,n,p,x,0);return x;}
/* Scale arithmetic on aggregate pointers by their target layout, preserving
 * the original pointer type across the byte-offset operation. */
static I pointer_add(State *s,I n,I p,I i,int sub){I pt=ty(s,p),t=pointee(pt),sz=size_of(s,t);if(!sz)return reject(s,n,"pointer arithmetic requires complete object");I idx=cast(s,i,8,n);if(sub)idx=val(s,OP_neg,8,n,idx,-1,0);if(t>=0)return val(s,OP_gep,pt,n,p,idx,0);I scale=val(s,OP_const,8,n,-1,-1,sz);I off=val(s,OP_mul,8,n,idx,scale,0);I b=val(s,OP_ptrcast,19,n,p,-1,0);I q=val(s,OP_gep,19,n,b,off,0);return val(s,OP_ptrcast,pt,n,q,-1,0);}
static I binop(State *s,I n,const char *op,I x,I y){I xt=ty(s,x),yt=ty(s,y);
 if(!strcmp(op,"-")&&ptrty(xt)&&xt==yt&&size_of(s,pointee(xt))){I sz=size_of(s,pointee(xt)),a0=val(s,OP_ptrcast,8,n,x,-1,0),a1=val(s,OP_ptrcast,8,n,y,-1,0),diff=val(s,OP_sub,8,n,a0,a1,0);if(sz==1)return diff;I scale=val(s,OP_const,8,n,-1,-1,sz);return val(s,OP_sdiv,8,n,diff,scale,0);}

 if((!strcmp(op,"+")||!strcmp(op,"-"))&&ptrty(xt)&&size_of(s,pointee(xt))&&intty(yt))return pointer_add(s,n,x,y,!strcmp(op,"-"));
 if(!strcmp(op,"+")&&intty(xt)&&ptrty(yt)&&size_of(s,pointee(yt)))return pointer_add(s,n,y,x,0);
 if((!strcmp(op,"==")||!strcmp(op,"!="))&&(ptrty(xt)||ptrty(yt))){I t=ptrty(xt)?xt:yt;if(xt==16||yt==16)t=16;x=cast(s,x,t,n);y=cast(s,y,t,n);if(x<0||y<0)return -1;return val(s,!strcmp(op,"==")?OP_eq:OP_ne,6,n,x,y,0);}
 if((fpty(xt)||fpty(yt))&&scalar(xt)&&scalar(yt)){I t=xt==11||yt==11?11:10,r=t,code=-1;if(!strcmp(op,"+"))code=OP_fadd;else if(!strcmp(op,"-"))code=OP_fsub;else if(!strcmp(op,"*"))code=OP_fmul;else if(!strcmp(op,"/"))code=OP_fdiv;else if(!strcmp(op,"=="))code=OP_feq;else if(!strcmp(op,"!="))code=OP_fne;else if(!strcmp(op,"<"))code=OP_flt;else if(!strcmp(op,"<="))code=OP_fle;else if(!strcmp(op,">"))code=OP_fgt;else if(!strcmp(op,">="))code=OP_fge;else return reject(s,n,"invalid floating binary operator");if(code>=OP_feq)r=6;x=cast(s,x,t,n);y=cast(s,y,t,n);return val(s,code,r,n,x,y,0);}if(!intty(xt)||!intty(yt))return reject(s,n,"noninteger binary operands");I t=common(xt,yt),r=t,code=-1;int sign=signedty(t);
 if(!strcmp(op,"+"))code=OP_add;else if(!strcmp(op,"-"))code=OP_sub;else if(!strcmp(op,"*"))code=OP_mul;else if(!strcmp(op,"/"))code=sign?OP_sdiv:OP_udiv;else if(!strcmp(op,"%"))code=sign?OP_srem:OP_urem;else if(!strcmp(op,"&"))code=OP_and;else if(!strcmp(op,"|"))code=OP_or;else if(!strcmp(op,"^"))code=OP_xor;else if(!strcmp(op,"==")){code=OP_eq;r=6;}else if(!strcmp(op,"!=")){code=OP_ne;r=6;}else if(!strcmp(op,"<")){code=sign?OP_slt:OP_ult;r=6;}else if(!strcmp(op,"<=")){code=sign?OP_sle:OP_ule;r=6;}else if(!strcmp(op,">")){code=sign?OP_sgt:OP_ugt;r=6;}else if(!strcmp(op,">=")){code=sign?OP_sge:OP_uge;r=6;}else if(!strcmp(op,"<<")||!strcmp(op,">>")){t=promote(xt);r=t;code=!strcmp(op,"<<")?OP_shl:signedty(t)?OP_ashr:OP_lshr;}else return reject(s,n,"binary operator");x=cast(s,x,t,n);y=cast(s,y,t,n);return val(s,code,r,n,x,y,0);}
static I expr(State *s,I n,int depth){const Ast *a=s->a;if(n<0||n>=a->na||depth>DEPTH||s->error)return reject(s,n,"expression depth or shape");I k=K(n),x=FIRST(n),y=x<0?-1:NEXT(x);const char *op=TOK(X(n,1));
 if(k==A_CharacterLiteral){unsigned char b[8];const char *w=TOK(X(n,1));int len=ncc_literal_bytes(w,'\'',b,sizeof b);if(len!=1)return reject(s,n,"character literal subset");return val(s,OP_const,6,n,-1,-1,b[0]);}if(k==A_StringLiteral){I o=D(n,0);unsigned char b[4096];int total=0;for(I i=C(o,1);i<C(o,2);i++){int z=ncc_literal_bytes(TOK(i),'"',b+total,sizeof b-total);if(z<0)return reject(s,n,"string literal subset");total+=z;}if(total>=4096)return reject(s,n,"string size");return val(s,OP_globaladdr,18,n,-1,-1,n);}if(k==A_IntegerLiteral)return literal(s,n);if(k==A_FloatingLiteral)return fp_literal(s,n);if(k==A_DeclRefExpr){Sym *v=ref(s,n);if(v)return symread(s,v,n);I fi;Fn *fn=visible_fn(s,op,&fi);if(!fn){fprintf(stderr,"B3 unknown identifier: %s\n",op);return reject(s,n,"unknown identifier");}I t=fn_type(s,fn);if(t<0)return reject(s,n,"function type capacity");return val(s,fi>=0?OP_funcaddr:OP_extaddr,t,n,-1,-1,fn->node);}
 if(k==A_ParenExpr&&arity(a,n)==1)return expr(s,x,depth+1);
 if(k==A_ConditionalOperator&&arity(a,n)==3){I c=expr(s,x,depth+1),bt=block(s),bf=block(s),join=block(s);branch(s,c,bt,bf,n);
  s->b=bt;I l=expr(s,y,depth+1),lb=s->b,lt=ty(s,l);s->b=bf;I r=expr(s,NEXT(y),depth+1),rb=s->b,rt=ty(s,r),t=-1;
  if(s->error||lb<0||rb<0)return reject(s,n,"conditional branches");if(scalar(lt)&&scalar(rt))t=common(lt,rt);else if(ptrty(lt)&&lt==rt)t=lt;else if(ptrty(lt)&&intty(rt)&&s->p->ev[7*r]==OP_const&&s->p->ev[7*r+5]==0)t=lt;else if(ptrty(rt)&&intty(lt)&&s->p->ev[7*l]==OP_const&&s->p->ev[7*l+5]==0)t=rt;else return reject(s,n,"conditional result types");
  I v=newvar(s,t);s->b=lb;wr(s,v,cast(s,l,t,n),n);jump(s,join,n);s->b=rb;wr(s,v,cast(s,r,t,n),n);jump(s,join,n);s->b=join;return rd(s,v,n);
 }
 if(k==A_UnaryExprOrTypeTraitExpr&&C(D(n,0),0)==K_SizeofType){int co;I t=dtype(s,n,&co),sz=size_of(s,t);if(!sz)return reject(s,n,"unsupported sizeof type");return val(s,OP_const,9,n,-1,-1,sz);}
 if(k==A_UnaryExprOrTypeTraitExpr&&C(D(n,0),0)==K_SizeofExpression&&x>=0){I z=x;while(K(z)==A_ParenExpr&&FIRST(z)>=0)z=FIRST(z);Sym *v=ref(s,z);I sz=0;if(v)sz=v->array?size_of(s,pointee(v->type))*v->array:size_of(s,v->type);else if(K(z)==A_UnaryOperator&&IS(X(z,1),"*")){I a0=FIRST(z);while(a0>=0&&K(a0)==A_ParenExpr)a0=FIRST(a0);v=ref(s,a0);if(v&&ptrty(v->type))sz=size_of(s,pointee(v->type));}if(!sz&&K(z)==A_MemberExpr){I t=static_type(s,FIRST(z));if(!IS(X(z,1),"->"))t=pointer_to(t);Field *f=member(s,t,TOK(D(z,2)));if(f)sz=size_of(s,f->type)*(f->count?f->count:1);}if(!sz)sz=size_of(s,static_type(s,z));if(!sz)return reject(s,n,"unsupported sizeof expression");return val(s,OP_const,9,n,-1,-1,sz);}
 if(k==A_CStyleCastExpr&&arity(a,n)==1){int co;I t=dtype(s,n,&co),v=expr(s,x,depth+1);if(t==0)return val(s,OP_const,0,n,-1,-1,0);if(ptrty(t)&&ptrty(ty(s,v)))return val(s,OP_ptrcast,t,n,v,-1,0);return cast(s,v,t,n);}
 if(k==A_MemberExpr){I base=-1,v=IS(X(n,1),"->")?expr(s,x,depth+1):address(s,x,depth+1,&base);Field *f=member(s,ty(s,v),TOK(D(n,2)));if(!f)return reject(s,n,"member lookup");I p=val(s,OP_fieldptr,pointer_to(f->type),n,v,-1,f->offset);if(f->count)return p;if(f->type<-1)return reject(s,n,"record value outside subset");return effect(s,OP_load,f->type,n,p,-1,0);}
 if(k==A_ArraySubscriptExpr||(k==A_UnaryOperator&&!strcmp(op,"*"))){I t,p=address(s,n,depth+1,&t);if(p<0)return -1;Arr *arr=arr_type(s,t);if(arr)return val(s,OP_ptrcast,pointer_to(arr->elem),n,p,-1,0);return t<-1?reject(s,n,"unsupported scalar load"):effect(s,OP_load,t,n,p,-1,0);}
 if(k==A_UnaryOperator&&arity(a,n)==1){if(!strcmp(op,"&")){if(K(x)==A_DeclRefExpr&&!ref(s,x)){I fi;Fn *fn=visible_fn(s,TOK(X(x,1)),&fi);if(fn)return expr(s,x,depth+1);}if(readonly_lvalue(s,x))return reject(s,n,"qualified address");I t,p=address(s,x,depth+1,&t);return p;}if(!strcmp(op,"++")||!strcmp(op,"--")){Sym *v=ref(s,x);if(!v){if(readonly_lvalue(s,x))return reject(s,n,"increment const");I t,p=address(s,x,depth+1,&t);if(p<0)return -1;I old=effect(s,OP_load,t,n,p,-1,0),one=val(s,OP_const,6,n,-1,-1,1),z=cast(s,binop(s,n,!strcmp(op,"++")?"+":"-",old,one),t,n);effect(s,OP_store,0,n,p,z,0);return C(D(n,0),0)==K_PostfixExpression?old:z;}I old=symread(s,v,n),one=val(s,OP_const,6,n,-1,-1,1),z=binop(s,n,!strcmp(op,"++")?"+":"-",old,one);z=assign(s,n,x,z,depth);return C(D(n,0),0)==K_PostfixExpression?old:z;}I z=expr(s,x,depth+1),t=promote(ty(s,z));if(fpty(t)){if(!strcmp(op,"+"))return z;if(!strcmp(op,"-"))return val(s,OP_fneg,t,n,z,-1,0);if(!strcmp(op,"!")){I zero=val(s,OP_const,t,n,-1,-1,0);return val(s,OP_feq,6,n,z,zero,0);}return reject(s,n,"floating unary operator");}if(!strcmp(op,"!"))return val(s,OP_lnot,6,n,z,-1,0);if(!intty(t))return reject(s,n,"unary type");z=cast(s,z,t,n);if(!strcmp(op,"+"))return z;if(!strcmp(op,"-")||!strcmp(op,"~"))return val(s,!strcmp(op,"-")?OP_neg:OP_not,t,n,z,-1,0);return reject(s,n,"unary operator");}
 if((k==A_BinaryOperator||k==A_CompoundAssignOperator)&&arity(a,n)==2){if(!strcmp(op,",")){expr(s,x,depth+1);return expr(s,y,depth+1);}if(!strcmp(op,"=")){I z=expr(s,y,depth+1);return assign(s,n,x,z,depth);}if(k==A_CompoundAssignOperator){char tmp[4];size_t len=strlen(op);if(len<2||len>3)return reject(s,n,"compound assignment shape");memcpy(tmp,op,len-1);tmp[len-1]=0;if(ref(s,x)){I l=expr(s,x,depth+1),r=expr(s,y,depth+1);return assign(s,n,x,binop(s,n,tmp,l,r),depth);}if(readonly_lvalue(s,x))return reject(s,n,"store through const pointer");I t,p=address(s,x,depth+1,&t);if(p<0)return -1;I l=effect(s,OP_load,t,n,p,-1,0),r=expr(s,y,depth+1),z=cast(s,binop(s,n,tmp,l,r),t,n);effect(s,OP_store,0,n,p,z,0);return z;}if(!strcmp(op,"&&")||!strcmp(op,"||")){I l=expr(s,x,depth+1),b=block(s),c=block(s),j=block(s),v=newvar(s,6);int isand=!strcmp(op,"&&");branch(s,l,isand?b:c,isand?c:b,n);s->b=b;I r=truth(s,expr(s,y,depth+1),n);wr(s,v,r,n);jump(s,j,n);s->b=c;wr(s,v,val(s,OP_const,6,n,-1,-1,!isand),n);jump(s,j,n);s->b=j;return rd(s,v,n);}I l=expr(s,x,depth+1),r=expr(s,y,depth+1);return binop(s,n,op,l,r);}
 if(k==A_CallExpr&&x>=0){if(K(x)==A_DeclRefExpr&&IS(X(x,1),"__builtin_inff")&&!lookup(s,TOK(X(x,1)))&&arity(a,n)==1)return val(s,OP_const,10,n,-1,-1,2139095040);I f=-1,target=-1,ret=-1,argc=0,pt[AW],pq[AW],variadic=0,origin=-1;Fn *fn=NULL;if(K(x)==A_DeclRefExpr&&!lookup(s,TOK(X(x,1))))fn=visible_fn(s,TOK(X(x,1)),&f);if(fn){ret=fn->ret;argc=fn->argc;variadic=fn->variadic;origin=fn->node;for(I j=0;j<argc;j++){pt[j]=fn->pt[j];pq[j]=fn->pq[j];}}
  else{target=expr(s,x,depth+1);I t=ty(s,target);if(!funptr(t)||t-FN_PTR_BASE>=s->nsig)return reject(s,n,"indirect call type");FnSig *sig=s->sig+t-FN_PTR_BASE;ret=sig->ret;argc=sig->argc;variadic=sig->variadic;for(I j=0;j<argc;j++){pt[j]=sig->pt[j];pq[j]=sig->pq[j];}}
  I an[AW],av[AW],ac=0;for(I z=y;z>=0;z=NEXT(z))if(!call_args(a,z,an,&ac))return reject(s,n,"call argument shape");if(ac<argc||(!variadic&&ac!=argc)||ac+(target>=0)>AW)return reject(s,n,"argument count");
  for(I j=0;j<ac;j++){I arg=expr(s,an[j],depth+1);if(j<argc){if(!(pq[j]&2)&&readonly_value(s,arg))return reject(s,n,"discarded argument qualifier");av[j]=cast(s,arg,pt[j],n);}else{I t=ty(s,arg);if(!scalar(t)&&!ptrty(t))return reject(s,n,"variadic argument type");av[j]=cast(s,arg,t==10?11:promote(t),n);}}
  I m=rd(s,0,n),v=emit(s,target>=0?OP_icall:f>=0?OP_call:OP_extcall,ret,n,-1,-1,origin,-1,m,-1,-1);if(v<0)return -1;I off=target>=0;if(off)s->p->args[AW*v]=target;for(I i=0;i<ac;i++)s->p->args[AW*v+i+off]=av[i];wr(s,0,v,n);return v;}
 return reject(s,n,"expression not in native subset");}
static int automatic_init(State *s,I t,I n,I base,I off,int co,int depth,int zero);
static int array_init(State *s,I n,I t,I count,int co,int depth){const Ast *a=s->a;I init=FIRST(n);if((init>=0&&(K(init)!=A_InitListExpr||arity(a,n)!=1))||count*size_of(s,t)>65536)return (int)reject(s,n,"array requires entry block and brace initializer");I init_origin=init<0?-1:D(init,0);for(I i=init_origin<0?-1:a->cf[init_origin];i>=0;i=a->cn[i]){if(C(i,0)==K_InitializerElement){if(cchild(a,i,K_Designation)>=0)return (int)reject(s,n,"array designator unsupported");}}if(init>=0&&arity(a,init)>count)return (int)reject(s,n,"too many array initializers");I ptr=pointer_to(t),v=newvar(s,ptr);if(!bind(s,TOK(D(n,2)),ptr,v,0,co?2:0))return (int)reject(s,n,"duplicate array declaration");s->sy[s->ns-1].array=count;I base=val(s,OP_alloca,ptr,n,-1,-1,t<-1?count*size_of(s,t):count);wr(s,v,base,n);if(init<0)return s->error?-1:0;if(t<-1){I full=array_type(s,t,count);return full!=-1&&automatic_init(s,full,init,base,0,co,depth+1,0)?0:(int)reject(s,n,"automatic aggregate array initializer");}I child=FIRST(init);for(I i=0;i<count&&!s->error;i++){I x=child>=0?cast(s,expr(s,child,depth+1),t,n):val(s,OP_const,t,n,-1,-1,0);if(child>=0)child=NEXT(child);I idx=val(s,OP_const,8,n,-1,-1,i);I addr=val(s,OP_gep,ptr,n,base,idx,0);effect(s,OP_store,0,n,addr,x,0);}return s->error?-1:0;}
static int address_taken(State *s,const char *name){const Ast *a=s->a;I body=s->fn[s->f].body,origin=D(body,0),lo=C(origin,1),hi=C(origin,2);for(I i=body+1;i<a->na;i++){I o=D(i,0);if(C(o,1)<lo||C(o,2)>hi)continue;if(K(i)==A_UnaryOperator&&IS(X(i,1),"&")){I x=FIRST(i);while(x>=0&&K(x)==A_ParenExpr)x=FIRST(x);if(x>=0&&K(x)==A_DeclRefExpr&&!strcmp(name,TOK(X(x,1))))return 1;}}return 0;}
/* Aggregate initialization uses typed member offsets and scalar stores;
 * explicit brace nesting only. Reject designators, brace elision and by-value copies. */
static int automatic_init(State *s,I t,I n,I base,I off,int co,int depth,int zero){const Ast *a=s->a;if(depth>DEPTH)return 0;Arr *ar=arr_type(s,t);Rec *rec=record_type(s,t);if(ar||rec){if(n>=0&&K(n)!=A_InitListExpr)return 0;I q=n<0?-1:FIRST(n),limit=ar?ar->count:rec->un?1:rec->n;
 if(n>=0){I root=D(n,0);for(I j=root+1;j<a->n&&C(j,1)<C(root,2);j++)if(C(j,0)==K_Designation&&C(j,2)>C(j,1))return 0;}
 for(I j=0;j<limit;j++){I elem=ar?ar->elem:rec->field[j].type,at=off+(ar?j*size_of(s,elem):rec->field[j].offset);if(!ar&&rec->field[j].count){elem=array_type(s,elem,rec->field[j].count);if(elem==-1)return 0;}I k=q;if(k>=0&&j==0&&!ar&&elem<-1&&arity(a,n)==1&&K(k)==A_IntegerLiteral&&IS(X(k,1),"0"))k=-1;if(!automatic_init(s,elem,k,base,at,ar?co:rec->field[j].co,depth+1,zero))return 0;if(q>=0)q=NEXT(q);}return q<0;}
 if(!scalar(t)&&!ptrty(t))return 0;I x=n<0?val(s,OP_const,t,0,-1,-1,0):expr(s,n,depth+1);if(n>=0&&!(co&2)&&readonly_value(s,x))return 0;x=cast(s,x,t,n<0?0:n);I p=val(s,OP_fieldptr,pointer_to(t),n<0?0:n,base,-1,off);effect(s,OP_store,0,n<0?0:n,p,x,0);return !s->error;}
static int local_storage(State *s,I n,I t,int co,int depth){const Ast *a=s->a;I pt=pointer_to(t),sz=size_of(s,t);if(pt<0||sz<1||sz>65536||co)return 0;I var=newvar(s,pt);if(!bind(s,TOK(D(n,2)),t,var,0,co))return 0;s->sy[s->ns-1].stored=1;I p=val(s,OP_alloca,pt,n,-1,-1,t<-1?sz:1);wr(s,var,p,n);I init=FIRST(n);if(init>=0){if(t<-1){if(!automatic_init(s,t,init,p,0,0,depth+1,0))return 0;}else{if(arity(a,n)!=1)return 0;I v=cast(s,expr(s,init,depth+1),t,n);effect(s,OP_store,0,n,p,v,0);}}return !s->error;}
static I find_label(State *s,const char *name){const Ast *a=s->a;for(I j=0;j<s->label_n;j++)if(!strcmp(name,TOK(X(s->label_node[j],1))))return s->label_block[j];return -1;}
static int collect_labels(State *s,I body){const Ast *a=s->a;s->label_n=0;for(I i=body+1;i<a->na;i++){I j=X(i,4);while(j>body)j=X(j,4);if(j!=body)break;if(K(i)==A_LabelStmt){if(s->label_n>=256||find_label(s,TOK(X(i,1)))>=0)return 0;s->label_node[s->label_n]=i;s->label_block[s->label_n++]=block(s);}}return 1;}
static I storage_class(const Ast *a,I n,const char *word){I o=D(n,0),spec=cchild(a,C(o,3),K_DeclarationSpecifiers);for(I i=spec<0?0:C(spec,1);spec>=0&&i<C(spec,2);i++)if(IS(i,word))return 1;return 0;}
static I data_entry(State *s,I origin,I size,I align,int local){Plan *p=s->p;if(size<=0||size>DATA_CAP||align<1||align>8||p->ng>=GLOBAL_CAP)return -1;I off=(p->nd+align-1)/align*align;if(off>DATA_CAP-size)return -1;I i=p->ng++;p->globals[5*i]=origin;p->globals[5*i+1]=off;p->globals[5*i+2]=size;p->globals[5*i+3]=align;p->globals[5*i+4]=local;p->nd=off+size;return off;}
static I data_string(State *s,I n){const Ast *a=s->a;Plan *p=s->p;for(I i=0;i<p->ng;i++)if(p->globals[5*i]==n)return p->globals[5*i+1];unsigned char b[4096];I total=0,o=D(n,0);for(I i=C(o,1);i<C(o,2);i++){int z=ncc_literal_bytes(TOK(i),'"',b+total,sizeof b-total);if(z<0)return -1;total+=z;}if(total>=4096)return -1;b[total++]=0;I off=data_entry(s,n,total,1,1);if(off<0)return -1;memcpy(p->data+off,b,(size_t)total);return off;}
static int scalar_const(State *s,I n,I t,uint64_t *out){const Ast *a=s->a;int neg=0;while(K(n)==A_ParenExpr&&FIRST(n)>=0)n=FIRST(n);if(K(n)==A_UnaryOperator&&(IS(X(n,1),"-")||IS(X(n,1),"+"))){neg=IS(X(n,1),"-");n=FIRST(n);if(n<0)return 0;}const char *w=TOK(X(n,1));char *end=NULL;errno=0;if(K(n)==A_IntegerLiteral){uint64_t v=strtoull(w,&end,0);if(errno||end==w)return 0;while(*end&&strchr("uUlL",*end))end++;if(*end)return 0;if(ptrty(t)&&v)return 0;if(fpty(t)){double d=neg?-(double)v:(double)v;if(t==10){float f=(float)d;uint32_t x;memcpy(&x,&f,4);*out=x;}else memcpy(out,&d,8);}else *out=neg?(uint64_t)0-v:v;return 1;}
 if(K(n)==A_CharacterLiteral&&intty(t)){unsigned char b[8];if(ncc_literal_bytes(w,'\'',b,sizeof b)!=1)return 0;*out=neg?(uint64_t)0-b[0]:b[0];return 1;}if(K(n)==A_FloatingLiteral&&fpty(t)){double d=strtod(w,&end);if(end==w||(*end&&!(end[1]==0&&(*end=='f'||*end=='F')))||!finite64(d))return 0;if(*end){float f=(float)d;d=f;}if(neg)d=-d;if(t==10){float f=(float)d;uint32_t x;memcpy(&x,&f,4);*out=x;}else memcpy(out,&d,8);return 1;}return 0;}
static int static_init(State *s,I t,I n,I off,int depth){const Ast *a=s->a;Plan *p=s->p;if(n<0)return 1;if(depth>32||off<0||off>p->nd-size_of(s,t))return 0;Arr *ar=arr_type(s,t);Rec *rec=record_type(s,t);if(ar||rec){if(K(n)!=A_InitListExpr)return 0;I q=FIRST(n),limit=ar?ar->count:rec->un?1:rec->n;for(I j=0;j<limit&&q>=0;j++,q=NEXT(q)){I elem=ar?ar->elem:rec->field[j].type,at=off+(ar?j*size_of(s,elem):rec->field[j].offset);if(!ar&&rec->field[j].count){elem=array_type(s,elem,rec->field[j].count);if(elem==-1)return 0;}if(!static_init(s,elem,q,at,depth+1))return 0;}return q<0;}
 if(K(n)==A_InitListExpr){I q=FIRST(n);if(q<0||NEXT(q)>=0)return 0;return static_init(s,t,q,off,depth+1);}if(ptrty(t)&&K(n)==A_StringLiteral){if(pointee(t)!=2&&pointee(t)!=3&&pointee(t)!=0)return 0;if(p->nr>=GLOBAL_CAP||data_string(s,n)<0)return 0;p->relocs[2*p->nr]=off;p->relocs[2*p->nr+1]=n;p->nr++;return 1;}uint64_t v=0;I sz=size_of(s,t);if(!scalar_const(s,n,t,&v)||sz<1||sz>8)return 0;for(I j=0;j<sz;j++)p->data[off+j]=(unsigned char)(v>>(8*j));return 1;}
static int static_object(State *s,I n,I t,int co,int local){const Ast *a=s->a;I count=array_bound(a,n);if(count<0)return 0;I full=count?array_type(s,t,count):t;if(full==-1)return 0;I size=size_of(s,full),al=align_of(s,full),init=FIRST(n);if(init>=0){I root=D(init,0);for(I j=root+1;j<a->n&&C(j,1)<C(root,2);j++)if(C(j,0)==K_Designation&&C(j,2)>C(j,1))return 0;}I off=data_entry(s,n,size,al,local);if(off<0||!static_init(s,full,init,off,0))return 0;I bt=count?pointer_to(t):t;if(!bind(s,TOK(D(n,2)),bt,-1,0,count&&co?2:co))return 0;Sym *v=s->sy+s->ns-1;v->external=2;v->origin=n;v->array=count;return 1;}
static void stmt(State *s,I n,int depth){const Ast *a=s->a;if(s->error||n<0||depth>DEPTH){reject(s,n,"statement depth");return;}I k=K(n),x=FIRST(n),y=x<0?-1:NEXT(x);if(k==A_LabelStmt){I b=find_label(s,TOK(X(n,1)));if(b<0||x<0||NEXT(x)>=0){reject(s,n,"unsupported label");return;}jump(s,b,n);s->b=b;stmt(s,x,depth+1);return;}if(s->b<0){reject(s,n,"unreachable statement outside subset");return;}if(k==A_GotoStmt){I b=find_label(s,TOK(D(n,2)));if(b<0){reject(s,n,"unknown or nested goto label");return;}jump(s,b,n);return;}
 if(k==A_CompoundStmt){I save=s->ns;s->depth++;for(I i=x;i>=0&&!s->error;i=NEXT(i))stmt(s,i,depth+1);s->ns=save;s->depth--;return;}
 if(k==A_DeclStmt){for(I i=x;i>=0&&!s->error;i=NEXT(i)){I ik=K(i);if(ik!=A_VarDecl&&ik!=A_TypedefDecl){reject(s,i,"declaration kind");return;}int co;I t=dtype(s,i,&co);if(t==-1||t==0||(ik==A_TypedefDecl&&(co&2))){reject(s,i,"declaration type");return;}if(ik==A_VarDecl&&storage_class(a,i,"static")){if(!static_object(s,i,t,co,1))reject(s,i,"unsupported static local initializer");continue;}if(ik==A_VarDecl&&storage_class(a,i,"extern")){reject(s,i,"block extern outside subset");return;}I count=ik==A_VarDecl?array_bound(a,i):0;if(count>0){if(co&&((!scalar(t)&&!arr_type(s,t))||FIRST(i)<0)){reject(s,i,"qualified local array");return;}if(array_init(s,i,t,count,co,depth)<0)return;continue;}if(ik==A_VarDecl&&(t<-1||address_taken(s,TOK(D(i,2))))){if(!local_storage(s,i,t,co,depth))reject(s,i,"unsupported addressable local");continue;}I v=ik==A_TypedefDecl?-1:newvar(s,t);if(!bind(s,TOK(D(i,2)),t,v,ik==A_TypedefDecl,co)){reject(s,i,"duplicate declaration");return;}if(ik==A_VarDecl&&FIRST(i)>=0){if(arity(a,i)!=1){reject(s,i,"initializer shape");return;}I z=expr(s,FIRST(i),depth+1);if(!(co&2)&&readonly_value(s,z)){reject(s,i,"discarded pointer qualifier");return;}z=cast(s,z,t,i);wr(s,v,z,i);}else if(ik==A_VarDecl&&co){reject(s,i,"uninitialized const");return;}}return;}
 if(k==A_ReturnStmt){I t=s->fn[s->f].ret,z=-1;if(t==0){if(x>=0){reject(s,n,"void return expression");return;}}else{if(arity(a,n)!=1){reject(s,n,"return value");return;}z=expr(s,x,depth+1);if(readonly_value(s,z)){reject(s,n,"discarded return qualifier");return;}z=cast(s,z,t,n);}emit(s,OP_ret,0,n,z,-1,0,-1,-1,-1,-1);return;}
 if(k==A_SwitchStmt&&arity(a,n)==2&&K(y)==A_CompoundStmt){I control=expr(s,x,depth+1),t=promote(ty(s,control));if(!intty(t)){reject(s,n,"switch integral control");return;}control=cast(s,control,t,n);I labels[256],blocks[256],count=0,def=-1,done=block(s),old=s->breakto;uint64_t bits[256];for(I outer=FIRST(y);outer>=0;outer=NEXT(outer)){I q=outer;while(q>=0&&(K(q)==A_CaseStmt||K(q)==A_DefaultStmt)){if(count>=256){reject(s,n,"switch capacity");return;}labels[count]=q;blocks[count]=block(s);if(K(q)==A_DefaultStmt){if(def>=0||arity(a,q)!=1){reject(s,q,"switch default");return;}def=count;}else{if(arity(a,q)!=2||!scalar_const(s,FIRST(q),t,bits+count)){reject(s,q,"switch case literal");return;}I w=typesize(t);if(w<8)bits[count]&=(UINT64_C(1)<<(w*8))-1;for(I j=0;j<count;j++)if(j!=def&&bits[j]==bits[count]){reject(s,q,"duplicate switch case");return;}}count++;I child=FIRST(q);q=K(q)==A_CaseStmt?NEXT(child):child;}}for(I j=0;j<count;j++)if(j!=def){I next=block(s),c=val(s,OP_const,t,n,-1,-1,(I)bits[j]),cmp=val(s,OP_eq,6,n,control,c,0);branch(s,cmp,blocks[j],next,n);s->b=next;}jump(s,def<0?done:blocks[def],n);I save=s->ns;s->depth++;s->breakto=done;I j=0;for(I q=FIRST(y);q>=0&&!s->error;q=NEXT(q)){if(j<count&&q==labels[j]){I child=q;while(child>=0&&(K(child)==A_CaseStmt||K(child)==A_DefaultStmt)){if(j>=count||child!=labels[j]){reject(s,child,"unregistered case label");return;}jump(s,blocks[j],child);s->b=blocks[j++];I sub=FIRST(child);child=K(child)==A_CaseStmt?NEXT(sub):sub;}stmt(s,child,depth+1);}else if(s->b>=0){if(K(q)==A_DeclStmt){reject(s,q,"switch declaration outside subset");return;}stmt(s,q,depth+1);}else{reject(s,q,"switch unreachable statement");return;}}jump(s,done,n);int incoming=0;for(I j=0;j<s->p->nedge;j++)if(s->p->edges[2*j+1]==done)incoming=1;s->b=incoming?done:-1;s->breakto=old;s->ns=save;s->depth--;return;}
 if(k==A_IfStmt&&(arity(a,n)==2||arity(a,n)==3)){I v=expr(s,x,depth+1),bt=block(s),bf=block(s),join=block(s);branch(s,v,bt,bf,n);s->b=bt;stmt(s,y,depth+1);int t=s->b>=0;jump(s,join,n);s->b=bf;if(NEXT(y)>=0)stmt(s,NEXT(y),depth+1);int f=s->b>=0;jump(s,join,n);s->b=t||f?join:-1;return;}
 if(k==A_DoStmt&&arity(a,n)==2){I test=block(s),body=block(s),done=block(s),oldb=s->breakto,oldc=s->continueto;jump(s,body,n);s->b=body;s->breakto=done;s->continueto=test;stmt(s,x,depth+1);jump(s,test,n);s->b=test;branch(s,expr(s,y,depth+1),body,done,n);s->b=done;s->breakto=oldb;s->continueto=oldc;return;}
 if(k==A_WhileStmt&&arity(a,n)==2){I test=block(s),body=block(s),done=block(s),oldb=s->breakto,oldc=s->continueto;jump(s,test,n);s->b=test;branch(s,expr(s,x,depth+1),body,done,n);s->breakto=done;s->continueto=test;s->b=body;stmt(s,y,depth+1);jump(s,test,n);s->b=done;s->breakto=oldb;s->continueto=oldc;return;}
 if(k==A_ForStmt&&arity(a,n)==5&&K(y)==A_OmittedChild){y=NEXT(y);I save=s->ns;s->depth++;if(K(x)!=A_OmittedChild)stmt(s,x,depth+1);I cond=y,inc=NEXT(cond),bod=NEXT(inc),test=block(s),body=block(s),step=block(s),done=block(s),oldb=s->breakto,oldc=s->continueto;jump(s,test,n);s->b=test;if(K(cond)==A_OmittedChild)jump(s,body,n);else branch(s,expr(s,cond,depth+1),body,done,n);s->breakto=done;s->continueto=step;s->b=body;stmt(s,bod,depth+1);jump(s,step,n);s->b=step;if(K(inc)!=A_OmittedChild)expr(s,inc,depth+1);jump(s,test,n);s->b=done;s->breakto=oldb;s->continueto=oldc;s->ns=save;s->depth--;return;}
 if(k==A_BreakStmt||k==A_ContinueStmt){I b=k==A_BreakStmt?s->breakto:s->continueto;if(b<0)reject(s,n,"loop control outside loop");else jump(s,b,n);return;}if(k==A_NullStmt)return;expr(s,n,depth+1);}
static int allocplan(Plan *p){memset(p,0,sizeof *p);p->nu=1;
#define AL(f,n) p->f=calloc((size_t)(n),sizeof(I));if(!p->f)return 0
 AL(blocks,4*CAP);AL(vp,FUNS+1);AL(vt,CAP);AL(ev,7*CAP);AL(args,AW*CAP);AL(targets,2*CAP);AL(mem,CAP);AL(edges,4*CAP);AL(order,CAP);AL(origins,FUNS);AL(globals,5*GLOBAL_CAP);AL(relocs,2*GLOBAL_CAP);p->data=calloc(DATA_CAP,1);return p->data!=NULL;
#undef AL
}
/* File-scope fixed prototypes. Variadic, old-style and incompatible
 * declarations fail closed. Declarations never become function bodies. */
static int fn_static(const Ast *a,I i){I o=D(i,0);if(C(o,0)==K_InitDeclarator)o=C(o,3);I spec=cchild(a,o,K_DeclarationSpecifiers);if(spec<0)return 0;for(I j=C(spec,1);j<C(spec,2);j++)if(IS(j,"static"))return 1;return 0;}
static int signature(State *s,I i,Fn *f){const Ast *a=s->a;int co;f->node=i;f->name=TOK(D(i,2));f->ret=dtype(s,i,&co);if(s->error||f->ret<0||co||!ident(f->name)||lookup(s,f->name))return 0;f->body=-1;I dec=cchild(a,D(i,0),K_Declarator);if(dec>=0)for(I k=D(i,2)+2;k<C(dec,2);k++)if(IS(k,"..."))f->variadic=1;
 for(I j=FIRST(i);j>=0;j=NEXT(j)){
  if(K(j)==A_CompoundStmt&&f->body<0)f->body=j;
  else if(K(j)==A_ParmVarDecl&&f->argc<AW&&f->body<0){I t=dtype(s,j,&co);if(s->error||t<=0)return 0;f->pt[f->argc]=t;f->pq[f->argc]=co;f->pn[f->argc++]=j;}
  else return 0;
 }
 if(f->body>=0&&f->variadic){reject(s,i,"variadic function definition");return 0;}if(f->body>=0)for(I j=0;j<f->argc;j++)if(D(f->pn[j],1)!=1||!ident(TOK(D(f->pn[j],2))))return 0;
 return 1;
}
static int compatible(const Fn *f,const Fn *g){if(f->ret!=g->ret||f->argc!=g->argc||f->variadic!=g->variadic)return 0;for(I j=0;j<f->argc;j++)if(f->pt[j]!=g->pt[j]||((f->pq[j]^g->pq[j])&2))return 0;return 1;}
static int plan_declarations(State *s,const Ast *a,Plan *p){
 for(I i=FIRST(0);i>=0;i=NEXT(i)){if(K(i)==A_RecordDecl){if(!add_record(s,i)){reject(s,i,"unsupported record layout");return 0;}continue;}if(K(i)==A_TypedefDecl){int co;I t=dtype(s,i,&co);if(s->error||t==-1||(co&2)||!bind(s,TOK(D(i,2)),t,-1,1,co))return 0;continue;}if(K(i)==A_VarDecl&&storage_class(a,i,"static")){int co;I t=dtype(s,i,&co);if(t!=-1&&static_object(s,i,t,co,1))continue;reject(s,i,"unsupported static file object");return 0;}if(K(i)==A_VarDecl){I spec=cchild(a,C(D(i,0),3),K_DeclarationSpecifiers);int ext=0;for(I j=spec<0?0:C(spec,1);spec>=0&&j<C(spec,2);j++)if(IS(j,"extern"))ext=1;if(ext&&FIRST(i)<0&&array_bound(a,i)==0){int co;I t=dtype(s,i,&co);if(t>0&&bind(s,TOK(D(i,2)),t,-1,0,co)){s->sy[s->ns-1].external=1;s->sy[s->ns-1].origin=i;continue;}}}if(K(i)!=A_FunctionDecl||p->nf>=FUNS||s->nd>=FUNS){reject(s,i,"only functions and simple typedefs at file scope");return 0;}
 Fn z;memset(&z,0,sizeof z);if(!signature(s,i,&z)){reject(s,i,"unsupported function signature");return 0;}
 for(I j=0;j<s->nd;j++)if(!strcmp(z.name,s->decl[j].name)&&(!compatible(&z,s->decl+j)||fn_static(a,z.node)!=fn_static(a,s->decl[j].node))){reject(s,i,"incompatible prototype");return 0;}
 for(I j=0;j<p->nf;j++)if(!strcmp(z.name,s->fn[j].name)&&(!compatible(&z,s->fn+j)||fn_static(a,z.node)!=fn_static(a,s->fn[j].node)||z.body>=0)){reject(s,i,"conflicting function definition");return 0;}
 if(z.body<0){memcpy(s->decl+s->nd,&z,sizeof z);s->nd++;continue;}
 z.visible=s->ns;memcpy(s->fn+p->nf,&z,sizeof z);p->origins[p->nf++]=i;}

 if(!p->nf)return 0;
 for(I j=0;j<s->nd;j++)if(fn_static(a,s->decl[j].node)){int found=0;for(I k=0;k<p->nf;k++)if(!strcmp(s->decl[j].name,s->fn[k].name)&&fn_static(a,s->fn[k].node))found=1;if(!found){reject(s,s->decl[j].node,"static prototype without static definition");return 0;}}
 return 1;
}
static int plan_bodies(State *s,const Ast *a,Plan *p){
 s->global=s->ns;
 for(I i=0;i<p->nf;i++){Fn *f=s->fn+i;s->f=i;s->depth=1;s->ns=s->global;s->visible=f->visible;p->vp[i]=p->nv;if(newvar(s,1)!=0)return 0;s->b=block(s);f->entry=s->b;p->blocks[4*s->b+2]=1;I m=val(s,OP_mem_start,1,f->node,-1,-1,0);wr(s,0,m,f->node);if(!collect_labels(s,f->body))return 0;for(I j=0;j<f->argc;j++){I n=f->pn[j];int co;dtype(s,n,&co);I v=newvar(s,f->pt[j]);if(!bind(s,TOK(D(n,2)),f->pt[j],v,0,co))return 0;I arg=val(s,OP_arg,f->pt[j],n,-1,-1,j);f->args[j]=arg;wr(s,v,arg,n);}/* parameters and outer function body share scope */for(I j=FIRST(f->body);j>=0&&!s->error;j=NEXT(j))stmt(s,j,0);if(s->error)return 0;if(s->b>=0&&f->ret==0)emit(s,OP_ret,0,f->node,-1,-1,0,-1,-1,-1,-1);p->vp[i+1]=p->nv;f->end=p->nb;}
 return 1;
}
static int plan_metadata(State *s,const Ast *a,Plan *p,const char *meta){
 {FILE *f=fopen(meta,"wb");if(!f)return 0;fprintf(f,"[");for(I i=0;i<p->nf;i++){Fn *v=s->fn+i;fprintf(f,"%s{\"name\":\"%s\",\"origin\":%lld,\"return_type\":%lld,\"unit\":0,\"linkage\":\"%s\",\"entry\":%lld,\"block_start\":%lld,\"block_end\":%lld,\"param_types\":[",i?",":"",v->name,(long long)v->node,(long long)v->ret,fn_static(a,v->node)?"internal":"external",(long long)v->entry,(long long)v->entry,(long long)v->end);for(I j=0;j<v->argc;j++)fprintf(f,"%s%lld",j?",":"",(long long)v->pt[j]);fprintf(f,"],\"args\":[");for(I j=0;j<v->argc;j++)fprintf(f,"%s%lld",j?",":"",(long long)v->args[j]);fprintf(f,"]}");}fprintf(f,"]\n");if(fclose(f))return 0;}
 return 1;
}
int b3_native_plan(const Ast *a,Plan *p,const char *meta){State *s=calloc(1,sizeof(State));if(!s)return 0;s->a=a;s->p=p;s->breakto=s->continueto=-1;if(!allocplan(p))goto fail;if(K(0)!=A_TranslationUnitDecl)goto fail;
 if(!plan_declarations(s,a,p))goto fail;
 if(!plan_bodies(s,a,p))goto fail;
 if(!plan_metadata(s,a,p,meta))goto fail;
 free(s);return 1;
 fail:free(s);b3_plan_free(p);remove(meta);return 0;
}
