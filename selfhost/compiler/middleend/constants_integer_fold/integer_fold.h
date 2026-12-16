#ifndef NCC_INTEGER_FOLD_H
#define NCC_INTEGER_FOLD_H
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned long long NCCIntBits;
static int ncc_dev_const_int(I t){return (t>=2&&t<=9)||t==12;}
static I ncc_dev_const_promote(I t){return t==12||t<6?6:t;}
static int ncc_dev_const_width(I t){return t==12||t<=3?8:t<=5?16:t<=7?32:64;}
static I ncc_dev_const_norm(I t,NCCIntBits v){if(t==12)return !!v;int w=ncc_dev_const_width(t);if(w==64)return (I)v;NCCIntBits m=(1ULL<<w)-1;v&=m;if(!(t&1)&&(v&(1ULL<<(w-1))))v|=~m;return (I)v;}
static int ncc_dev_const_binop(I op){return op==489||op==493||op==487||op==499||op==480||op==482||op==572||op==522||op==504||op==511||op==508||op==479||op==503||op==506||op==509||op==510||op==483||op==574;}
static int ncc_dev_const_unop(I op){return op==489||op==493||op==576||op==478;}
/* S15 typed_constant: integer promotions, common types, width normalization,
 * signed overflow and invalid shift/division rejection. Type 0 = invalid. */
static I ncc_dev_const_un(I op,I t,I a,I *v){if(!ncc_dev_const_int(t))return 0;t=ncc_dev_const_promote(t);a=ncc_dev_const_norm(t,(NCCIntBits)a);if(op==478){*v=!a;return 6;}if(op==493){if(!(t&1)&&a==(t==6?-2147483648LL:(-9223372036854775807LL-1)))return 0;*v=ncc_dev_const_norm(t,0ULL-(NCCIntBits)a);}else if(op==576)*v=ncc_dev_const_norm(t,~(NCCIntBits)a);else if(op==489)*v=a;else return 0;return t;}
static I ncc_dev_const_binary(I op,I at,I a,I bt,I b,I *v){
 if(!ncc_dev_const_int(at)||!ncc_dev_const_int(bt))return 0;
 at=ncc_dev_const_promote(at);bt=ncc_dev_const_promote(bt);
 if(op==483||op==574){*v=op==483?(a!=0&&b!=0):(a!=0||b!=0);return 6;}
 int sh=op==504||op==511;I t=sh?at:imax(at,bt);int w=ncc_dev_const_width(t),u=t&1;
 a=ncc_dev_const_norm(t,(NCCIntBits)a);b=ncc_dev_const_norm(sh?bt:t,(NCCIntBits)b);
 NCCIntBits x=(NCCIntBits)a,y=(NCCIntBits)b,r=0;I hi=w==32?2147483647LL:9223372036854775807LL,lo=-hi-1;
 if(op==508||op==479||op==503||op==506||op==509||op==510){*v=op==508?x==y:op==479?x!=y:op==503?(u?x<y:a<b):op==506?(u?x<=y:a<=b):op==509?(u?x>y:a>b):(u?x>=y:a>=b);return 6;}
 if(op==489){if(!u&&((b>0&&a>hi-b)||(b<0&&a<lo-b)))return 0;r=x+y;}
 else if(op==493){if(!u&&((b<0&&a>hi+b)||(b>0&&a<lo+b)))return 0;r=x-y;}
 else if(op==487){if(!u){NCCIntBits aa=a<0?0ULL-x:x,bb=b<0?0ULL-y:y,limit=(NCCIntBits)hi+((a<0)!=(b<0));if(bb&&aa>limit/bb)return 0;}r=x*y;}
 else if(op==499||op==480){if(!b||(!u&&a==lo&&b==-1))return 0;r=u?(op==499?x/y:x%y):(NCCIntBits)(op==499?a/b:a%b);}
 else if(op==482)r=x&y;else if(op==572)r=x|y;else if(op==522)r=x^y;
 else if(sh){if(y>=(NCCIntBits)w)return 0;unsigned k=(unsigned)y;if(op==504){if(!u&&(a<0||x>((NCCIntBits)hi>>k)))return 0;r=x<<k;}else if(u||a>=0)r=x>>k;else r=k?((x>>k)|(~0ULL<<(64-k))):x;}
 else return 0;*v=ncc_dev_const_norm(t,r);return t;
}
#endif
