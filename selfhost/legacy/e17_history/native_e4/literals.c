/* Literal E37 layout.integer_literals, expressions.typed_integers and
 * character_literals. One token per lane, no host text conversion. */
#include "legacy/e17_history/native_e2/device.h"
#include "extent_expr.h"
static I ncc_dev_e4_digit(I c){return c>=48&&c<=57?c-48:c>=65&&c<=70?c-55:c>=97&&c<=102?c-87:99;}
static I ncc_dev_e4_byte(const unsigned char*s,I n,I i){return s[imin(imax(i,0),n-1)];}
void ncc_e4_literals(I S,I T,int long_bytes,const I*tc,const I*terms,const I*spans,const unsigned char*source,I*out){I b=batch_id(),i=lane_id();if(i>=T)return;I*z=out+7*(b*T+i);z[0]=-1;z[1]=0;z[2]=0;z[3]=-1;z[4]=0;z[5]=0;z[6]=0;if(i>=tc[b])return;const unsigned char*s=source+b*S;I lo=spans[4*(b*T+i)],hi=spans[4*(b*T+i)+1],len=hi-lo,term=terms[b*(T+1)+i];I c0=ncc_dev_e4_byte(s,S,lo),c1=ncc_dev_e4_byte(s,S,lo+1);int hx=len>2&&c0==48&&(c1==120||c1==88),oc=len>1&&c0==48&&!hx;I radix=hx?16:oc?8:10;
 if(term==518&&len>0){I v=0;int valid=len<=24;for(I j=0;j<24;j++){I digit=ncc_dev_e4_digit(ncc_dev_e4_byte(s,S,lo+j));int use=j<len&&!(hx&&j<2);int ok=digit<radix&&v<=(9223372036854775807LL-digit)/radix;if(use&&!ok)valid=0;if(use&&ok)v=v*radix+digit;}z[0]=valid?v:-1;z[1]=valid;
  I low=0,high=0,suffix=0,ns=0,digits=0;int tail=0;valid=len<=32;for(I j=0;j<32;j++){I c=ncc_dev_e4_byte(s,S,lo+j),digit=ncc_dev_e4_digit(c),cc=c|32;int use=j<len&&!(hx&&j<2),isd=use&&!tail&&digit<radix,iss=use&&!isd;tail=tail||iss;if(iss){if((cc!=117&&cc!=108)||ns>=3)valid=0;ns++;suffix=suffix*256+cc;}if(isd){digits++;I prod=low*radix+digit,upper=high*radix+(prod>>32);if(upper>4294967295LL)valid=0;high=upper&4294967295LL;low=prod&4294967295LL;}}
  int u=suffix==117||suffix==30060||suffix==27765||suffix==7695468||suffix==7105653;int lng=suffix==108||suffix==30060||suffix==27765||suffix==27756||suffix==7695468||suffix==7105653;valid=valid&&digits>0&&(suffix==0||u||lng);int fits32=high==0&&low<=2147483647LL,fitsu32=high==0,fits64=high<2147483648LL,decimal=c0!=48;I ty=u?(lng||!fitsu32?9:7):lng?(fits64?8:!decimal?9:-1):fits32?6:!decimal&&fitsu32?7:fits64?8:!decimal?9:-1;if(long_bytes==4){int ll=suffix==27756||suffix==7695468||suffix==7105653;I ordinary=fits32?6:!decimal&&fitsu32?7:fits64?8:!decimal?9:-1;ty=u?(ll||!fitsu32?9:7):ll?(fits64?8:!decimal?9:-1):ordinary;}valid=valid&&ty>=0;z[2]=valid;z[3]=valid?ty:-1;z[4]=valid?(I)(((unsigned long long)high<<32)|(unsigned long long)low):0;
 }
 if(term==514){I c2=ncc_dev_e4_byte(s,S,lo+2),c3=ncc_dev_e4_byte(s,S,lo+3),c4=ncc_dev_e4_byte(s,S,lo+4),end=ncc_dev_e4_byte(s,S,hi-1);int plain=len==3&&c1!=39&&c1!=92&&c1!=0,simple=len==4&&c1==92&&(c2==110||c2==114||c2==116||c2==118||c2==102||c2==97||c2==98||c2==92||c2==39||c2==34||c2==63);I v=c2==110?10:c2==114?13:c2==116?9:c2==118?11:c2==102?12:c2==97?7:c2==98?8:c2;int octal=len>=4&&len<=6&&c1==92;I ov=0;for(I j=2;j<=4;j++){I x=ncc_dev_e4_byte(s,S,lo+j);if(j<len-1){octal=octal&&x>=48&&x<=55;ov=ov*8+x-48;}}I h1=ncc_dev_e4_digit(c3),h2=ncc_dev_e4_digit(c4);int hexok=c1==92&&c2==120&&(len==5||len==6)&&h1<16&&(len==5||h2<16);int valid=c0==39&&end==39&&(plain||simple||(octal&&ov<=255)||hexok);z[5]=valid;z[6]=valid?(plain?c1:simple?v:octal?ov:len==5?h1:h1*16+h2):0;}
}
static I ncc_dev_e4_term(const I*t,I n,I i){return t[imin(imax(i,0),n-1)];}
void ncc_e4_array_extents(I N,I M,I T,const I*ac,const I*nodes,const I*cst,const I*decl,const I*terms,const I*first,const I*arity,const I*lit,I*out,I*element){I b=batch_id(),i=lane_id();if(i>=N)return;const I*d=decl+11*(b*N+i),*a=nodes+9*b*N,*c=cst+6*b*M,*t=terms+b*(T+1),*l=lit+7*b*T;I k=a[9*i],dec=d[4],nm=d[5],ds=imin(imax(dec,0),M-1),lo=c[6*ds+1],hi=c[6*ds+2],pos=nm+1;int cand=i<ac[b]&&(k==18||k==38)&&dec>=0&&nm>=lo&&pos<hi&&ncc_dev_e4_term(t,T,pos)==520;int ok=cand;I count=0,total=1,f=first[b*N+i],fs=imax(f,0);I*z=out+8*(b*N+i);z[0]=cand;for(I j=0;j<4;j++){int need=cand&&pos<hi,start=ncc_dev_e4_term(t,T,pos)==520;I p=imin(imax(pos+1,0),T-1);I exv=0,after=pos;int expl=need&&hi<=T&&ncc_dev_extent_bracket(t,l,pos,hi,0,&after,&exv);int infer=j==0&&k==38&&ncc_dev_e4_term(t,T,pos+1)==521&&pos+2<=hi&&f>=0&&a[9*fs]==25;I ex=infer?arity[b*N+fs]:exv;int step=need&&start&&(expl||infer)&&ex>0&&ex<=2147483647LL&&total<=9223372036854775807LL/imax(ex,1);ok=ok&&(!need||step);z[2+j]=step?ex:0;if(step){count++;total*=ex;pos=infer?pos+2:after;}}ok=ok&&pos==hi&&count>0;z[1]=ok;z[6]=ok?count:0;z[7]=ok?total:0;element[b*N+i]=ok;
 /* C17 6.7.6.3: one-dimensional parameter array declarators adjust to
    pointers. Validate the positive literal bound before publishing only
    the element/adjustment bit. Do not publish an object-array descriptor.
    A static minimum bound is a caller contract, not local storage. */
 if(i<ac[b]&&k==31&&dec>=0&&hi<=T){
  pos=nm>=lo?nm+1:lo;
  if(nm<0)while(pos<hi&&t[pos]==487)pos++;
  if(pos>=hi||t[pos]!=520)return;
  I end=pos,outer=0,inner=0,next=0;
  if(ncc_dev_extent_bracket(t,l,pos,hi,1,&end,&outer)){
   if(end==hi)element[b*N+i]=1;
   else if(nm==lo&&ncc_dev_extent_bracket(t,l,end,hi,0,&next,&inner)&&next==hi&&t[pos+1]!=541&&t[pos+1]!=557&&t[pos+1]!=562)element[b*N+i]=1;
  }
 }
}
