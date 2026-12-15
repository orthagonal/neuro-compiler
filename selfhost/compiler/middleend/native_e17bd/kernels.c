/* Live ResidentMIR adapter for original R11 def-use bank IDs 1 through 5, with a separate no-stack-pointer class projection.
 * Conservative subset: only integer COPY / MOV32ri / sign-extended MOV64ri32 transactions, source
 * and all destination uses in one block, no calls/PHIs/opaque operands.
 * The original model decides whether to propose a certified transaction.
 * One commit per unit per invocation; row/block offsets are repaired. */
#include "legacy/e17_history/native_e2/device.h"
typedef unsigned char B;
#define MAXL 192
#define FLAG (1LL<<32)
static int integer_width(I w){return w==32||w==64;}
static int vrtype(I t){return t==6||t==7||t==8||t==9;}
static int put(B*d,I*n,B c){if(*n>=MAXL)return 0;d[(*n)++]=c;return 1;}
static int text(B*d,I*n,const char*s){while(*s)if(!put(d,n,(B)*s++))return 0;return 1;}
static int num(B*d,I*n,I x){unsigned long long v=(unsigned long long)x;if(x<0){if(!put(d,n,'-'))return 0;v=0-v;}B s[24];int k=0;do{s[k++]=(B)('0'+v%10);v/=10;}while(v);while(k)if(!put(d,n,s[--k]))return 0;return 1;}
static int reg(B*d,I*n,I id,I w,int nosp){return id>=0&&integer_width(w)&&text(d,n,"%")&&num(d,n,id)&&text(d,n,w==32?":gr32":nosp?":gr64_nosp":":gr64");}
static const char*phy(I r,I w){switch(r){case 1:return w==32?"ecx":"rcx";case 2:return w==32?"edx":"rdx";case 6:return w==32?"esi":"rsi";case 7:return w==32?"edi":"rdi";case 8:return w==32?"r8d":"r8";case 9:return w==32?"r9d":"r9";}return 0;}
static int pure(const I*h,const I*a,I V){if(!integer_width(h[1])||h[11]<0||h[11]>=V||h[10]||h[14]||h[15]||a[0]!=1||a[1]!=h[11])return 0;for(int k=4;k<14;k++)if(a[k])return 0;return (h[0]==1&&a[2]==1&&a[3]>=0&&a[3]<V&&vrtype(h[6]))?1:((h[0]==47&&h[1]==32)||(h[0]==60&&h[1]==64&&a[3]>=-2147483648LL&&a[3]<=2147483647LL))&&a[2]==4?2:0;}
/* Narrow whole-function operand whitelist. These instructions consume
 * virtual operands only through kind 1 slots. Other opcodes are barriers. */
static int known(I op){return op==1||op==10||op==11||op==12||op==47||op==60||op==128||op==89||(op>=50&&op<=59)||(op>=63&&op<=72)||(op>=109&&op<=120);}
static int vr(B*d,I*n,I v,I V,const I*def,const I*h,int nosp){return v>=0&&v<V&&def[v]>=0&&reg(d,n,v,h[def[v]*16+1],nosp);}
static const char*opname(I c){switch(c){case 50:return "CMP32rr";case 51:return "CMP32ri";case 52:return "NEG32r";case 53:return "NOT32r";case 54:return "ADD32rr";case 55:return "SUB32rr";case 56:return "IMUL32rr";case 57:return "AND32rr";case 58:return "OR32rr";case 59:return "XOR32rr";case 63:return "CMP64rr";case 64:return "CMP64ri32";case 65:return "NEG64r";case 66:return "NOT64r";case 67:return "ADD64rr";case 68:return "SUB64rr";case 69:return "IMUL64rr";case 70:return "AND64rr";case 71:return "OR64rr";case 72:return "XOR64rr";case 109:return "ADD32ri";case 110:return "SUB32ri";case 111:return "IMUL32ri";case 112:return "AND32ri";case 113:return "OR32ri";case 114:return "XOR32ri";case 115:return "ADD64ri32";case 116:return "SUB64ri32";case 117:return "IMUL64ri32";case 118:return "AND64ri32";case 119:return "OR64ri32";case 120:return "XOR64ri32";case 89:return "CMOV32rr";default:return 0;}}
/* Render native operand order, not an invented two-address LLVM form.
 * The exact R11 regex and hash are applied in BC/AY afterward. */
static int render(B*d,I*n,I V,const I*def,const I*all,const I*h,const I*a,int nosp){I c=h[0],w=h[1];*n=0;if(c==128){const char*p=phy(a[3],w);return p&&a[2]==5&&reg(d,n,h[11],w,nosp)&&text(d,n," = COPY $")&&text(d,n,p);}if(c==1||c==47||c==60){if(!reg(d,n,h[11],w,nosp)||!text(d,n,c==1?" = COPY ":c==47?" = MOV32ri ":a[3]>=-2147483648LL&&a[3]<=2147483647LL?" = MOV64ri32 ":" = MOV64ri "))return 0;return c==1? a[2]==1&&vr(d,n,a[3],V,def,all,nosp):a[2]==4&&num(d,n,a[3]);}
 if(c==12){return text(d,n,"RET64")&&(a[0]==0||(a[0]==1&&text(d,n," ")&&vr(d,n,a[1],V,def,all,nosp)));}
 if(c==10||c==11){return a[0]==3&&text(d,n,c==10?"JMP_1 %bb.":"JCC_1 %bb.")&&num(d,n,a[1])&&(c==10||(text(d,n,", ")&&num(d,n,h[13])&&text(d,n,", implicit $eflags")));}
 const char*op=opname(c);if(!op)return 0;int first=0;if(h[11]>=0){if(a[0]!=1||a[1]!=h[11]||!reg(d,n,h[11],w,nosp)||!text(d,n," = "))return 0;first=1;}if(!text(d,n,op))return 0;
 int k=first;for(;k<7&&a[2*k];k++){if(!text(d,n,k==first?" ":", "))return 0;if(a[2*k]==1){if(!vr(d,n,a[2*k+1],V,def,all,nosp))return 0;}else if(a[2*k]==4){if(!num(d,n,a[2*k+1]))return 0;}else return 0;}
 if(h[14]&FLAG)if(!text(d,n,", implicit $eflags"))return 0;if(h[15]&FLAG)if(!text(d,n,", implicit-def $eflags"))return 0;return 1;
}
void ncc_bd_defs(I O,I V,const I*count,const U*prod,const U*mir,const I*h,I*def){I b=batch_id(),v=lane_id();if(v>=V)return;I pos=-1;if(!prod[b]&&!mir[b]&&count[b]>=0&&count[b]<=O){for(I j=0;j<count[b];j++)if(h[(b*O+j)*16+11]==v){if(pos>=0){pos=-2;break;}pos=j;}}def[b*V+v]=pos;}
static I bankid(const I*bank,I kind,I cls){for(int j=0;j<5;j++){const I*p=bank+j*5;if(p[1]==kind&&p[2]==cls&&(kind==1||(p[3]==(cls==2?1:2)&&p[4]==(cls==2?1:2))))return p[0];}return 0;}
static int proof(I O,I V,I n,I j,I d,I q,I src,const I*h,const I*a,const I*def){if(q<0||q>=j||src<0||src>=V||def[src]!=q)return 0;const I*p=h+j*16,*s=h+q*16;if(s[4]!=p[4]||s[5]!=p[5]||s[1]!=p[1]||!known(s[0])||a[q*14]!=1||a[q*14+1]!=src)return 0;
 for(I k=0;k<n;k++){const I*t=h+k*16,*x=a+k*14;if(!known(t[0]))return 0;for(int z=0;z<7;z++){I kind=x[2*z],v=x[2*z+1];if(kind!=0&&kind!=1&&kind!=3&&kind!=4&&kind!=5&&kind!=7)return 0;if(kind!=1)continue;if(v<0||v>=V||def[v]<0)return 0;if(v==d&&!(k==j&&z==0)){if(k<=j||t[4]!=p[4]||t[5]!=p[5])return 0;}}}
 return 1;
}
/* One independent lane per potential definition; all counts and proof bits
 * are produced from the actual resident header/operand graph. */
void ncc_bd_prepare(I O,I V,I K,I nosp,const I*count,const I*counts,const U*prod,const U*mir,const I*h,const I*a,const I*blocks,const I*off,const I*def,const I*bank,I*cnt,I*len,B*raw,I*meta,I*opts,I*compat,I*cert,I*bind,I*stats){I b=batch_id(),j=lane_id();if(j>=O)return;I site=b*O+j;cnt[site]=0;opts[site]=0;for(int z=0;z<5;z++)len[site*5+z]=0;for(int z=0;z<4;z++)meta[site*4+z]=0;for(int z=0;z<6;z++){compat[site*6+z]=0;cert[site*6+z]=0;bind[site*6+z]=-1;}
 if(prod[b]||mir[b]||count[b]<1||count[b]>O||j>=count[b]||counts[b*8+4]!=0)return;I nb=counts[b*8+2];if(nb<1||nb>K)return;
 h+=b*O*16;a+=b*O*14;def+=b*V;off+=b*(K+1);blocks+=b*K*4;I n=count[b];const I*p=h+j*16,*x=a+j*14;I d=p[11],k=p[4],f=p[5];int kind=pure(p,x,V);if(!kind||def[d]!=j||k<0||k>=nb||f<0||off[k]<0||off[k]>j||off[k+1]<=j||off[k+1]>n)return;
 if(nosp&&(kind!=1||p[1]!=64))return;I id=bankid(bank,kind,nosp?3:p[1]==32?2:1);if(id<1||id>5)return;I numopts=0,best=-1,uses=0,nbf=0;
 for(I t=0;t<nb;t++)nbf+=blocks[t*4]==f;
 if(!nbf)return;
 /* Count exact virtual-register occurrences and compatible bindings across
  * the function, not just the certified (earlier same-block) ones. */
 for(I t=0;t<n;t++){const I*q=h+t*16,*y=a+t*14;if(q[5]!=f)continue;for(int z=0;z<7;z++)uses+=y[2*z]==1&&y[2*z+1]==d;I v=q[11];if(t==j||v<0||v>=V||def[v]!=t||q[1]!=p[1])continue;
  int match=kind==1?(v==x[3]):pure(q,y,V)==2&&(p[1]==32?(unsigned)y[3]==(unsigned)x[3]:y[3]==x[3]);if(!match)continue;numopts++;
  if(best<0&&proof(O,V,n,j,d,t,v,h,a,def))best=v;
 }
 if(!numopts||uses<1)return;I start=imax(off[k],j-2),end=imin(off[k+1],j+3);for(I t=start;t<end;t++)if(!render(raw+(site*5+t-start)*MAXL,len+site*5+t-start,V,def,h,h+t*16,a+t*14,nosp))return;
 cnt[site]=end-start;meta[site*4]=uses;meta[site*4+1]=nbf;meta[site*4+2]=j-off[k];meta[site*4+3]=off[k+1]-off[k];opts[site]=numopts;compat[site*6+id]=1;cert[site*6+id]=best>=0;bind[site*6+id]=best;ncc_ptx_atomic_add_u64((unsigned long long*)stats,1);if(best>=0)ncc_ptx_atomic_add_u64((unsigned long long*)stats+1,1);
}
void ncc_bd_clear(I B,I reset,I*chosen,I*stats){I j=lane_id();if(j<B)chosen[j]=0x7fffffffffffffffLL;if(reset&&j<4)stats[j]=0;}
void ncc_bd_choose(I O,const I*joint,const I*bindings,const I*cnt,I*chosen,I*source,I*stats){I b=batch_id(),j=lane_id();if(j>=O)return;I site=b*O+j;source[site]=-1;if(!cnt[site])return;for(int k=0;k<4;k++){I id=joint[site*4+k];if(id>0&&id<6&&bindings[site*6+id]>=0){source[site]=bindings[site*6+id];ncc_ptx_atomic_add_u64((unsigned long long*)stats+2,1);unsigned long long*dst=(unsigned long long*)(chosen+b),old=*dst;while(old>(unsigned long long)j){unsigned long long z=ncc_ptx_atomic_cas_u64(dst,old,(unsigned long long)j);if(z==old)break;old=z;}break;}}}
void ncc_bd_compact(I O,const I*chosen,const I*source,const I*count,const I*h,const I*a,I*oh,I*oa){I b=batch_id(),j=lane_id(),k=chosen[b];if(j>=O||k>=count[b]||k<0||j>=count[b]-1)return;I at=j+(j>=k),dst=h[(b*O+k)*16+11],src=source[b*O+k];const I*p=h+(b*O+at)*16,*x=a+(b*O+at)*14;I*q=oh+(b*O+j)*16,*y=oa+(b*O+j)*14;for(int z=0;z<16;z++)q[z]=p[z];for(int z=0;z<7;z++){y[2*z]=x[2*z];y[2*z+1]=x[2*z]==1&&x[2*z+1]==dst?src:x[2*z+1];}}
void ncc_bd_commit(I O,I C,I K,const I*chosen,const I*count,const I*oh,const I*oa,I*h,I*a,I*row,I*block){I b=batch_id(),j=lane_id(),k=chosen[b];if(k>=count[b]||k<0)return;if(j<count[b]-1){for(int z=0;z<16;z++)h[(b*O+j)*16+z]=oh[(b*O+j)*16+z];for(int z=0;z<14;z++)a[(b*O+j)*14+z]=oa[(b*O+j)*14+z];}else if(j==count[b]-1){for(int z=0;z<16;z++)h[(b*O+j)*16+z]=0;for(int z=0;z<14;z++)a[(b*O+j)*14+z]=0;}
 if(j<=C&&row[b*(C+1)+j]>k)row[b*(C+1)+j]--;if(j<=K&&block[b*(K+1)+j]>k)block[b*(K+1)+j]--;}
void ncc_bd_finish(const I*chosen,I*count,I*stats){I b=batch_id();if(!lane_id()&&chosen[b]>=0&&chosen[b]<count[b]){count[b]--;ncc_ptx_atomic_add_u64((unsigned long long*)stats+3,1);}}
