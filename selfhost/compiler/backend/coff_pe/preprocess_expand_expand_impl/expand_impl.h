#ifdef __cplusplus
#define PP_LITERAL(T) T
#else
#define PP_LITERAL(T) (T)
#endif
/* Direct port of source_cpp.py token substitution, argument prescan, hide
 * sets, stringify and token paste. Workspaces are device memory, not host. */
typedef struct {unsigned long long word[PP_HIDE_WORDS];} Hide;
static Hide hide_or(Hide a,Hide b){for(int i=0;i<PP_HIDE_WORDS;i++)a.word[i]|=b.word[i];return a;}
static int hide_has(Hide a,I id){return (a.word[(id-1)/64]>>((id-1)%64))&1;}
static Hide hide_one(I id){Hide h={{0}};h.word[(id-1)/64]=1ULL<<((id-1)%64);return h;}
typedef struct {unsigned pos,len;unsigned space;Hide hide;} PT;
/* PT contains bounded multiword hide sets and 32-bit byte offsets. */
typedef struct {PT seq[PP_TOK],repl[PP_TOK],body[PP_TOK],names[PP_ARGS];
 int as[PP_ARGS],ae[PP_ARGS],n,i,end,argc,bn,rn,j,state;
 unsigned argspace;Hide mask;PT invoking;
} PF;
typedef struct {I v;int bad;} QValue;
typedef struct {B bytes[PP_BYTES];PF frame[PP_FRAMES];QValue vals[PP_TOK];int ops[PP_TOK];I used,steps;} PW;
_Static_assert(sizeof(PT)==PP_TOKEN_BYTES,"token ABI");
_Static_assert(sizeof(PW)<=PP_WORK_BYTES,"workspace ABI");
static int white(int c){return ws(c)||c=='\n';}
static int eq(PW*w,PT t,const char*s){return word(w->bytes,t.pos,t.len,s);}
static int teq(PW*w,PT a,PT b){return same(w->bytes,a.pos,a.len,b.pos,b.len);}
static I lexend(const B*s,I p,I e){I q=p;int c=s[p];if(p+2<e&&c=='u'&&s[p+1]=='8'&&s[p+2]=='"')q=p+2;else if(p+1<e&&(c=='u'||c=='U'||c=='L')&&(s[p+1]=='"'||s[p+1]=='\''))q=p+1;if(s[q]=='"'||s[q]=='\''){int z=s[q++];while(q<e){int v=s[q++];if(v==z)return q;if(v=='\\'&&q<e)q++;}return -1;}if(alpha(c))return ident(s,p,e);if(digit(c)||(c=='.'&&p+1<e&&digit(s[p+1]))){q=p+1;while(q<e){int v=s[q],last=s[q-1];if(idchar(v)||v=='.'||((v=='+'||v=='-')&&(last=='e'||last=='E'||last=='p'||last=='P')))q++;else break;}return q;}
 if(c=='\\')return -1;if(p+2<e&&((c=='.'&&s[p+1]=='.'&&s[p+2]=='.')||((c=='<'||c=='>')&&s[p+1]==c&&s[p+2]=='=')))return p+3;
 if(p+1<e){int d=s[p+1];if((c=='#'&&d=='#')||(c=='-'&&d=='>')||((c=='+'||c=='-'||c=='&'||c=='|'||c=='<'||c=='>')&&d==c)||((c=='+'||c=='-'||c=='*'||c=='/'||c=='%'||c=='&'||c=='|'||c=='^'||c=='!'||c=='='||c=='<'||c=='>')&&d=='='))return p+2;}
 return p+1;}
static int lex(PW*w,I p,I e,PT*out){int n=0,space=0;while(p<e){if(white(w->bytes[p])){space=1;p++;continue;}I q=lexend(w->bytes,p,e);if(q<=p||n==PP_TOK)return -1;out[n++]=PP_LITERAL(PT){(unsigned)p,(unsigned)(q-p),(unsigned)space,0};p=q;space=0;}return n;}
static int appendtok(PT*d,int*n,PT t){if(*n>=PP_TOK)return 0;d[(*n)++]=t;return 1;}
static int byte(PW*w,B c){if(w->used>=PP_BYTES)return 0;w->bytes[w->used++]=c;return 1;}
static int stringize(PW*w,const PT*t,int n,PT*out){I a=w->used;if(!byte(w,'"'))return 0;for(int i=0;i<n;i++){if(i&&t[i].space&&!byte(w,' '))return 0;for(int j=0;j<t[i].len;j++){B c=w->bytes[t[i].pos+j];if((c=='"'||c=='\\')&&!byte(w,'\\'))return 0;if(!byte(w,c))return 0;}}if(!byte(w,'"'))return 0;*out=PP_LITERAL(PT){(unsigned)a,(unsigned)(w->used-a),0,0};return 1;}
static int paste(PW*w,PT a,PT b,PT*out){I p=w->used;for(int j=0;j<a.len;j++)if(!byte(w,w->bytes[a.pos+j]))return 0;for(int j=0;j<b.len;j++)if(!byte(w,w->bytes[b.pos+j]))return 0;if(lexend(w->bytes,p,w->used)!=w->used)return 0;*out=PP_LITERAL(PT){(unsigned)p,(unsigned)(w->used-p),a.space,hide_or(a.hide,b.hide)};return 1;}
static int param(PW*w,PT t,const PT*names,int n){for(int i=0;i<n;i++)if(teq(w,t,names[i]))return i;return -1;}
static void init(PW*w,const B*s,I N){w->used=N;w->steps=0;for(I i=0;i<N;i++)w->bytes[i]=s[i];}
/* All expansion frames live in the device workspace; an explicit continuation
 * stack implements argument prescan without CUDA recursion or host scheduling. */
static int params(PW*w,I*p,I e,PT*names,int*variadic){if(*p>=e||w->bytes[*p]!='(')return -1;int n=0;*variadic=0;*p=skip(w->bytes,*p+1,e);if(*p<e&&w->bytes[*p]==')'){(*p)++;return 0;}
 for(;;){if(n==PP_ARGS)return -2;if(*p+2<e&&w->bytes[*p]=='.'&&w->bytes[*p+1]=='.'&&w->bytes[*p+2]=='.'){I pos=w->used;const char*va="__VA_ARGS__";for(int z=0;va[z];z++)if(!byte(w,(B)va[z]))return -2;PT v={(unsigned)pos,11,0,0};if(param(w,v,names,n)>=0)return -2;names[n++]=v;*variadic=1;*p=skip(w->bytes,*p+3,e);if(*p>=e||w->bytes[(*p)++]!=')')return -2;return n;}
 I q=ident(w->bytes,*p,e);if(q==*p)return -2;PT name={(unsigned)*p,(unsigned)(q-*p),0,0};if(param(w,name,names,n)>=0||eq(w,name,"__VA_ARGS__"))return -2;names[n++]=name;*p=skip(w->bytes,q,e);if(*p>=e)return -2;if(w->bytes[*p]==')'){(*p)++;return n;}if(w->bytes[(*p)++]!=',')return -2;*p=skip(w->bytes,*p,e);}}
static int args(PW*w,PF*f,int variadic){PT*t=f->seq;int ac=0,depth=0,closed=0,end=f->i+2,start=end;while(end<f->n){PT x=t[end];if(eq(w,x,")")&&!depth){if(ac>=PP_ARGS)return 0;f->as[ac]=start;f->ae[ac++]=end;end++;closed=1;break;}if(eq(w,x,",")&&!depth){if(ac>=PP_ARGS)return 0;f->as[ac]=start;f->ae[ac++]=end;start=end+1;}else if(eq(w,x,"("))depth++;else if(eq(w,x,")"))depth--;end++;}if(!closed)return 0;if(!f->argc&&ac==1&&f->as[0]==f->ae[0])ac=0;
 if(variadic){if(ac<f->argc-1)return 0;if(ac==f->argc-1){f->as[ac]=f->ae[ac]=end-1;ac++;}else{f->ae[f->argc-1]=f->ae[ac-1];ac=f->argc;}}if(ac!=f->argc)return 0;f->end=end;return 1;}
static int validate_macro(PW*w,I available,const I*r){I begin=r[1],end=r[2];if(begin<0||end<begin||end>available||end-begin>PP_BYTES)return -3;w->used=available;w->steps=0;I p=r[5],e=r[6];if(p<begin||e<p||e>end)return -3;int variadic=0;PF*f=&w->frame[0];int argc=params(w,&p,e,f->names,&variadic);if(argc==-2)return -2;int bn=lex(w,p,e,f->body);if(bn<0)return -3;for(int j=0;j<bn;j++){PT t=f->body[j];if(eq(w,t,"##")&&(!j||j+1==bn))return -4;if(eq(w,t,"#")&&(argc<0||j+1>=bn||param(w,f->body[j+1],f->names,argc)<0))return -4;}return 1;}
static void begin_frame(PF*f,int n){f->n=n;f->i=0;f->state=0;}
static int expand(PW*w,const I*rows,I before,int win,int initial,int n){if(initial!=0||n<0)return -1;int level=0;begin_frame(&w->frame[0],n);for(;;){PF*f=&w->frame[level];PT*t=f->seq,*r=f->repl,*body=f->body;
 if(f->state==0){if(f->i>=f->n){if(!level)return f->n;level--;continue;}PT v=t[f->i];if(!v.len||!alpha(w->bytes[v.pos])||ident(w->bytes,v.pos,v.pos+v.len)!=v.pos+v.len){f->i++;continue;}I m=lookup(w->bytes,rows,before,v.pos,v.len);if(m<0){int b=m==-1?builtin(w->bytes,v.pos,v.len,win):-1;if(b>=0){I p=w->used;if(!byte(w,(B)('0'+b)))return -1;t[f->i]=PP_LITERAL(PT){(unsigned)p,1,v.space,v.hide};}f->i++;continue;}
 const I*mr=rows+m*ROW;f->mask=hide_one(mr[7]);if(hide_has(v.hide,mr[7])){f->i++;continue;}I p=mr[5],e=mr[6];f->end=f->i+1;f->argc=-1;int variadic=0;if(p<e&&w->bytes[p]=='('){if(f->end>=f->n||!eq(w,t[f->end],"(")){f->i++;continue;}f->argc=params(w,&p,e,f->names,&variadic);if(f->argc<0||!args(w,f,variadic))return -1;}
 f->bn=lex(w,p,e,body);if(f->bn<0)return -1;f->rn=0;f->j=0;f->invoking=v;f->state=1;continue;}
 if(f->state==2){PF*child=&w->frame[level+1];for(int k=0;k<child->n;k++){PT z=child->seq[k];if(!k)z.space=f->argspace;if(!appendtok(r,&f->rn,z))return -1;}f->state=1;continue;}
 if(f->j<f->bn){int j=f->j++;PT x=body[j];int arg=param(w,x,f->names,f->argc);if(eq(w,x,"#")){if(f->j>=f->bn)return -1;int a=param(w,body[f->j++],f->names,f->argc);PT z;if(a<0||!stringize(w,t+f->as[a],f->ae[a]-f->as[a],&z))return -1;z.space=x.space;if(!appendtok(r,&f->rn,z))return -1;}
 else if(arg>=0){int raw=(j+1<f->bn&&eq(w,body[j+1],"##"))||(j&&eq(w,body[j-1],"##"));int an=f->ae[arg]-f->as[arg];if(raw){if(!an){PT z={0,0,x.space,0};if(!appendtok(r,&f->rn,z))return -1;}for(int k=0;k<an;k++){PT z=t[f->as[arg]+k];if(!k)z.space=x.space;if(!appendtok(r,&f->rn,z))return -1;}}
 else{if(level+1>=PP_FRAMES)return -1;PF*child=&w->frame[level+1];for(int k=0;k<an;k++)child->seq[k]=t[f->as[arg]+k];f->argspace=x.space;f->state=2;begin_frame(child,an);level++;}}else if(!appendtok(r,&f->rn,x))return -1;continue;}
 int rn=f->rn;for(int j=0;j<rn;j++)if(eq(w,r[j],"##")){if(!j||j+1>=rn)return -1;PT z;if(!r[j-1].len){z=r[j+1];z.space=r[j-1].space;z.hide=hide_or(z.hide,r[j-1].hide);}else if(!r[j+1].len){z=r[j-1];z.hide=hide_or(z.hide,r[j+1].hide);}else if(!paste(w,r[j-1],r[j+1],&z))return -1;r[j-1]=z;for(int k=j+2;k<rn;k++)r[k-2]=r[k];rn-=2;j-=1;}
 int dst=0;for(int j=0;j<rn;j++)if(r[j].len){PT z=r[j];z.hide=hide_or(hide_or(z.hide,f->invoking.hide),f->mask);r[dst++]=z;}rn=dst;if(rn)r[0].space=f->invoking.space;
 int i=f->i,end=f->end,delta=rn-(end-i);if(f->n+delta>PP_TOK||++w->steps>65536)return -1;if(delta>0){for(int j=f->n-1;j>=end;j--)t[j+delta]=t[j];}else if(delta<0){for(int j=end;j<f->n;j++)t[j+delta]=t[j];}for(int j=0;j<rn;j++)t[i+j]=r[j];f->n+=delta;f->state=0;
 }}
/* Original bounded arithmetic grammar, with checked signed 64-bit results.
 * Shunting-yard evaluation avoids recursive expression calls. */
/* Arithmetic errors propagate only through evaluated operands. Syntax errors always reject. */
enum { Q_OR=1,Q_AND,Q_EQ,Q_NE,Q_LT,Q_GT,Q_LE,Q_GE,Q_ADD,Q_SUB,Q_MUL,Q_NOT,Q_LP,Q_RP,Q_POS,Q_NEG,Q_DIV,Q_MOD,Q_ASK,Q_COLON,Q_COND,Q_BOR,Q_XOR,Q_BAND,Q_SHL,Q_SHR,Q_INV };
static int op(PW*w,PT t){const char*ops[]={"||","&&","==","!=","<",">","<=",">=","+","-","*","!","(",")",0,0,"/","%","?",":",0,"|","^","&","<<",">>","~"};for(int k=0;k<27;k++)if(ops[k]&&eq(w,t,ops[k]))return k+1;return 0;}
static int prec(int o){switch(o){case Q_COND:return 1;case Q_OR:return 2;case Q_AND:return 3;case Q_BOR:return 4;case Q_XOR:return 5;case Q_BAND:return 6;case Q_EQ:case Q_NE:return 7;case Q_LT:case Q_GT:case Q_LE:case Q_GE:return 8;case Q_SHL:case Q_SHR:return 9;case Q_ADD:case Q_SUB:return 10;case Q_MUL:case Q_DIV:case Q_MOD:return 11;case Q_POS:case Q_NEG:case Q_NOT:case Q_INV:return 12;default:return 0;}}
static int calc(QValue*v,int*n,int o){if(o==Q_NOT||o==Q_POS||o==Q_NEG||o==Q_INV){if(*n<1)return 0;QValue*a=v+*n-1;if(!a->bad){if(o==Q_NEG&&a->v==(-9223372036854775807LL-1))a->bad=1;else a->v=o==Q_NOT?!a->v:o==Q_NEG?-a->v:o==Q_INV?~a->v:a->v;}return 1;}
 if(o==Q_COND){if(*n<3)return 0;QValue f=v[--*n],t=v[--*n],c=v[*n-1];v[*n-1]=c.bad?c:c.v?t:f;return 1;}
 if(*n<2)return 0;QValue y=v[--*n],x=v[*n-1];I a=x.v,b=y.v,r=0;int err=x.bad||y.bad;
 if(o==Q_OR&&!x.bad&&a){v[*n-1]=PP_LITERAL(QValue){1,0};return 1;}if(o==Q_AND&&!x.bad&&!a){v[*n-1]=PP_LITERAL(QValue){0,0};return 1;}
 if(!err)switch(o){case Q_OR:r=a||b;break;case Q_AND:r=a&&b;break;case Q_EQ:r=a==b;break;case Q_NE:r=a!=b;break;case Q_LT:r=a<b;break;case Q_GT:r=a>b;break;case Q_LE:r=a<=b;break;case Q_GE:r=a>=b;break;case Q_ADD:err=__builtin_add_overflow(a,b,&r);break;case Q_SUB:err=__builtin_sub_overflow(a,b,&r);break;case Q_MUL:err=__builtin_mul_overflow(a,b,&r);break;case Q_DIV:case Q_MOD:if(!b||(a==(-9223372036854775807LL-1)&&b==-1))err=1;else r=o==Q_DIV?a/b:a%b;break;case Q_BOR:r=a|b;break;case Q_XOR:r=a^b;break;case Q_BAND:r=a&b;break;case Q_SHL:if(b<0||b>=64||a<0||a>(9223372036854775807LL>>b))err=1;else r=a<<b;break;case Q_SHR:if(b<0||b>=64)err=1;else r=a>>b;break;default:return 0;}
 v[*n-1]=PP_LITERAL(QValue){r,err};return 1;}
static int character(PW*w,PT t,I*out){
 const B*s=w->bytes+t.pos;I n=t.len,p=0,v=0;int digits=0;
 if(n>=2&&s[0]=='u'&&s[1]=='8')p=2;
 else if(n>=1&&(s[0]=='u'||s[0]=='U'||s[0]=='L'))p=1;
 if(p>=n||s[p++]!='\'')return 0;
 while(p<n&&s[p]!='\''){
  I c=s[p++];
  if(c=='\\'){
   if(p>=n)return 0;c=s[p++];
   if(c=='x'){
    I x=0;int k=0;while(p<n){int d=s[p]>='0'&&s[p]<='9'?s[p]-'0':s[p]>='a'&&s[p]<='f'?s[p]-'a'+10:s[p]>='A'&&s[p]<='F'?s[p]-'A'+10:-1;if(d<0)break;if(x>0x10ffff/16)return 0;x=x*16+d;p++;k++;}if(!k)return 0;c=x;
   }else if(c>='0'&&c<='7'){
    I x=c-'0';int k=1;while(p<n&&k<3&&s[p]>='0'&&s[p]<='7'){x=x*8+s[p++]-'0';k++;}c=x;
   }else switch(c){case 'a':c='\a';break;case 'b':c='\b';break;case 'f':c='\f';break;case 'n':c='\n';break;case 'r':c='\r';break;case 't':c='\t';break;case 'v':c='\v';break;case '\\':case '\'':case '"':case '?':break;default:return 0;}
  }
  if(digits){if(v>0x7fffffff/256)return 0;v=(v<<8)|c;}else v=c;digits++;
 }
 if(!digits||p>=n||s[p]!='\''||p+1!=n)return 0;*out=v;return 1;
}
static int number(PW*w,PT t,I*out){const B*s=w->bytes+t.pos;int e=t.len,p=0,base=10;if(character(w,t,out))return 1;while(e&& (s[e-1]=='u'||s[e-1]=='U'||s[e-1]=='l'||s[e-1]=='L'))e--;if(e>1&&s[0]=='0'){base=8;if(s[1]=='x'||s[1]=='X'){base=16;p=2;}}if(p>=e)return 0;I v=0;for(;p<e;p++){int c=s[p],d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(d<0||d>=base||v>(9223372036854775807LL-d)/base)return 0;v=v*base+d;}*out=v;return 1;}
static int condition(PW*w,const B*s,I available,const I*rows,I j,I p,I e,int win){w->used=available;w->steps=0;PT*t=w->frame[0].seq;int n=lex(w,p,e,t);if(n<0)return -1;for(int i=0;i<n;i++)if(eq(w,t[i],"defined")){int k=i+1,par=k<n&&eq(w,t[k],"(");if(par)k++;if(k>=n||!alpha(w->bytes[t[k].pos])||ident(w->bytes,t[k].pos,t[k].pos+t[k].len)!=t[k].pos+t[k].len)return -1;int b=defined(w->bytes,rows,j,t[k].pos,t[k].len,win);k++;if(par&&(k>=n||!eq(w,t[k++],")")))return -1;I a=w->used;if(!byte(w,(B)('0'+b)))return -1;t[i]=PP_LITERAL(PT){(unsigned)a,1,0,0};for(int l=k;l<n;l++)t[i+1+l-k]=t[l];n-=k-i-1;}
 n=expand(w,rows,j,win,0,n);if(n<0)return -1;
 /* C preprocessing treats every remaining identifier in a #if expression
  * as the integer constant zero. Macro expansion and defined() handling have
  * already run, so these are precisely the undefined identifiers. */
 for(int i=0;i<n;i++)if(alpha(w->bytes[t[i].pos])){int end=t[i].pos+t[i].len;if(ident(w->bytes,t[i].pos,end)!=end)return -1;I a=w->used;if(!byte(w,'0'))return -1;t[i]=PP_LITERAL(PT){(unsigned)a,1,0,0};}
 QValue*vals=w->vals;int*ops=w->ops;int vn=0,on=0,need=1;
 for(int i=0;i<n;i++){int o=op(w,t[i]);if(need){if(o==Q_LP){ops[on++]=o;continue;}if(o==Q_NOT||o==Q_ADD||o==Q_SUB||o==Q_INV){ops[on++]=o==Q_ADD?Q_POS:o==Q_SUB?Q_NEG:o;continue;}I v=0;if(o||(!alpha(w->bytes[t[i].pos])&&!number(w,t[i],&v)))return -1;vals[vn++]=PP_LITERAL(QValue){v,0};need=0;}
 else if(o==Q_RP){while(on&&ops[on-1]!=Q_LP){if(ops[on-1]==Q_ASK||!calc(vals,&vn,ops[--on]))return -1;}if(!on)return -1;on--;}
 else if(o==Q_ASK){while(on&&prec(ops[on-1])>prec(Q_COND))if(!calc(vals,&vn,ops[--on]))return -1;ops[on++]=Q_ASK;need=1;}
 else if(o==Q_COLON){while(on&&ops[on-1]!=Q_ASK){if(ops[on-1]==Q_LP||!calc(vals,&vn,ops[--on]))return -1;}if(!on)return -1;ops[on-1]=Q_COND;need=1;}
 else{if(!prec(o)||o==Q_NOT||o==Q_INV||o==Q_POS||o==Q_NEG)return -1;while(on&&prec(ops[on-1])>=prec(o))if(!calc(vals,&vn,ops[--on]))return -1;ops[on++]=o;need=1;}}
 if(need)return -1;while(on){if(!prec(ops[on-1])||!calc(vals,&vn,ops[--on]))return -1;}return vn==1&&!vals[0].bad?vals[0].v!=0:-1;}
typedef struct {int parent[DEPTH],seen[DEPTH],otherwise[DEPTH],depth,active,defs;I last_macro;} PPState;
/* Return 2 for an active include, 1 for an ordinary accepted event, 0 for rejection. */
static int activation(PPState*st,PW*w,const B*s,I available,I*rows,I j,int win,int floor){I*r=rows+j*ROW,k=r[0];if(!k)return 1;r[7]=0;int d=st->depth;
 /* A define still needs its source offset in slot 1 during validation.
  * Conditionals need their lookup link before evaluating the expression. */
 if(k!=2)r[1]=st->last_macro;
 if(k>=4&&k<=6){if(d>=DEPTH)return 0;int v=0;if(st->active){v=k==6?condition(w,s,available,rows,j,r[5],r[6],win):defined(s,rows,j,r[3],r[4],win)^(k==5);if(v<0)return 0;}st->parent[d]=st->active;st->seen[d]=v;st->otherwise[d]=0;st->depth++;st->active=st->active&&v;}
 else if(k==7){if(d<=floor||st->otherwise[d-1])return 0;int v=0;if(st->parent[d-1]&&!st->seen[d-1]){v=condition(w,s,available,rows,j,r[5],r[6],win);if(v<0)return 0;}st->active=st->parent[d-1]&&!st->seen[d-1]&&v;st->seen[d-1]|=v;}
 else if(k==8){if(d<=floor||st->otherwise[d-1])return 0;st->active=st->parent[d-1]&&!st->seen[d-1];st->otherwise[d-1]=1;st->seen[d-1]=1;}
 else if(k==9){if(d<=floor)return 0;st->active=st->parent[--st->depth];}
 else if(st->active){if(k==10)return 0;if(k==11)return 2;if(k==12||k==13)return 1;if(k==2){int vr;if(++st->defs>PP_HIDE_WORDS*64)return 0;vr=validate_macro(w,available,r);if(vr<0){r[0]=20-vr;return 0;}r[7]=st->defs;}else r[7]=1;}
 if(k==2)r[1]=st->last_macro;
 if((k==2||k==3)&&r[7])st->last_macro=j+1;
 return 1;
}
void ncc_bi_activate(I N,int win,const B*s,I*rows,U*status,B*scratch){if(lane_id()||*status)return;PW*w=(PW*)scratch;init(w,s,N);PPState st={.active=1};for(I j=0;j<N;j++)if(activation(&st,w,s,N,rows,j,win,0)!=1){bad(status);return;}if(st.depth)bad(status);}
/* Expand a contiguous run of ordinary source lines in a single independent
 * lane, so function-like invocation may cross physical newlines. */
void ncc_bi_expand(I N,I CAP,int win,const B*s,const I*rows,I*counts,B*lines,U*status,B*scratch){I j=lane_id();if(j>=N)return;counts[j]=0;if((j&&s[j-1]!='\n')||*status)return;const I*r=rows+j*ROW;if(r[0]!=1||!r[7])return;for(I k=j;k>0;){k--;if((!k||s[k-1]=='\n')&&rows[k*ROW]){if(rows[k*ROW]==1&&rows[k*ROW+7])return;break;}}
 I e=r[2];for(I k=j+1;k<N;k++){if((!k||s[k-1]=='\n')&&rows[k*ROW]){const I*q=rows+k*ROW;if(q[0]!=1||!q[7])break;e=q[2];}}
 PW*w=(PW*)(scratch+j*PP_WORK_BYTES);init(w,s,N);int n=lex(w,j,e,w->frame[0].seq);n=expand(w,rows,j,win,0,n);if(n<0){bad(status);return;}I len=0;B*d=lines+j*CAP;PT*t=w->frame[0].seq;for(int k=0;k<n;k++){if(k){if(len>=CAP){bad(status);return;}d[len++]=' ';}for(int l=0;l<t[k].len;l++){if(len>=CAP){bad(status);return;}d[len++]=w->bytes[t[k].pos+l];}}if(len>=CAP){bad(status);return;}d[len++]='\n';counts[j]=len;}

/* Same span expansion as ncc_bi_expand, but bounded reusable scratch.
 * Count and emit execute the exact same expansion. Exclusive scan assigns
 * disjoint output intervals; no host reads of span counts or lengths. */
void ncc_bi_expand_pass(I N,I CAP,I lanes,int win,int emit,const B*s,const I*rows,I*counts,const I*prefix,B*out,U*status,B*scratch){
 I lane=lane_id();if(lane>=lanes)return;
 PW*w=(PW*)(scratch+lane*PP_WORK_BYTES);
 for(I j=lane;j<N;j+=lanes){
  if(!emit)counts[j]=0;
  if(ncc_ptx_atomic_or_u32(status,0))continue;
  if(j&&s[j-1]!='\n')continue;const I*r=rows+j*ROW;if(r[0]!=1||!r[7])continue;
  int first=1;for(I k=j;k>0;){k--;if((!k||s[k-1]=='\n')&&rows[k*ROW]){if(rows[k*ROW]==1&&rows[k*ROW+7])first=0;break;}}
  if(!first)continue;
  I e=r[2];for(I k=j+1;k<N;k++){if((!k||s[k-1]=='\n')&&rows[k*ROW]){const I*q=rows+k*ROW;if(q[0]!=1||!q[7])break;e=q[2];}}
  init(w,s,N);int n=lex(w,j,e,w->frame[0].seq);if(n<0){bad(status);continue;}n=expand(w,rows,j,win,0,n);if(n<0){bad(status);continue;}
  PT*t=w->frame[0].seq;I len=1;for(int k=0;k<n;k++)len+=(I)t[k].len+(k!=0);
  if(len>CAP){bad(status);continue;}
  if(!emit){counts[j]=len;continue;}
  if(prefix[N]>CAP||counts[j]!=len||prefix[j]<0||prefix[j]>CAP-len){bad(status);continue;}
  B*d=out+prefix[j];I at=0;for(int k=0;k<n;k++){if(k)d[at++]=' ';for(I l=0;l<t[k].len;l++)d[at++]=w->bytes[t[k].pos+l];}d[at]='\n';
 }
}

#undef PP_LITERAL
