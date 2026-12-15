/* Frozen numeric recipe tables. */
static const int primary[X_COUNT][2]={
{2,2},
{2,0},
{0,0},
{0,0},
{2,4},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{2,7},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{5,175},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{3,141},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{1,0},
{0,0},
{0,0},
{6,190},
{8,99},
{7,182},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{2,1},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{2,3},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{2,5},
{0,0},
{0,0},
{0,0},
{4,0},
{0,0},
{0,0},
{0,0},
{2,6},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0}};
static const int extra[X_COUNT][2]={
{1,2},
{1,0},
{16,177},
{16,176},
{1,4},
{6,4},
{6,7},
{6,6},
{6,5},
{10,2},
{9,153},
{5,7},
{5,3},
{5,2},
{5,6},
{5,4},
{5,15},
{5,13},
{5,12},
{5,14},
{5,5},
{5,1},
{5,11},
{5,9},
{5,0},
{5,10},
{5,8},
{1,7},
{14,3},
{14,2},
{9,409},
{13,1},
{12,1},
{12,0},
{13,0},
{12,3},
{12,2},
{3,1},
{3,6},
{16,189},
{16,188},
{3,7},
{7,0},
{3,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{10,4},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{9,201},
{16,191},
{16,190},
{16,187},
{16,186},
{0,0},
{11,0},
{11,1},
{0,0},
{0,0},
{0,0},
{16,179},
{16,178},
{3,3},
{9,144},
{3,2},
{1,1},
{8,88},
{8,80},
{15,0},
{9,195},
{2,7},
{1,3},
{4,7},
{4,3},
{4,2},
{4,6},
{4,4},
{4,15},
{4,13},
{4,12},
{4,14},
{4,5},
{4,1},
{4,11},
{4,9},
{4,0},
{4,10},
{4,8},
{2,4},
{2,5},
{16,163},
{16,162},
{1,5},
{16,185},
{16,184},
{9,517},
{0,0},
{14,1},
{14,0},
{9,523},
{1,6},
{15,2},
{15,1},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0},
{0,0}};

/* Numeric x86 operands: kind, register, width, index, scale, displacement, symbol. */
static int ncc_dev_e2_enc_width(I w){return w==8||w==16||w==32||w==64;}
static int ncc_dev_e2_enc_gr(const I *a){return a[0]==1&&a[1]>=0&&a[1]<16&&ncc_dev_e2_enc_width(a[2]);}
static int ncc_dev_e2_enc_xm(const I *a){return a[0]==1&&a[1]>=0&&a[1]<16&&a[2]==128;}
static int ncc_dev_e2_enc_fit8(I v){return v>=-128&&v<=127;}
static int ncc_dev_e2_enc_fit32(I v){return v>=INT32_MIN&&v<=INT32_MAX;}
static int ncc_dev_e2_enc_mem(const I *a){return a[0]==3&&a[1]>=0&&a[1]<16&&a[3]>=-1&&a[3]<16&&a[3]!=4&&(a[4]==1||a[4]==2||a[4]==4||a[4]==8)&&a[6]==-1&&ncc_dev_e2_enc_fit32(a[5])&&(a[2]==0||ncc_dev_e2_enc_width(a[2]));}
static int ncc_dev_e2_enc_imm(const I *a){return a[0]==2&&a[1]==0;}
static int ncc_dev_e2_enc_fits(I x,int b){return b==8||(x>=-((I)1<<(8*b-1))&&x<((I)1<<(8*b)));}
static void ncc_dev_e2_enc_emit(unsigned char *p,int *n,I b){if(*n<15)p[(*n)++]=(unsigned char)b;else *n=16;}
static void ncc_dev_e2_enc_le(unsigned char *p,int *n,I v,int count){uint64_t x=(uint64_t)v;for(int i=0;i<count;i++)ncc_dev_e2_enc_emit(p,n,x>>(8*i));}
static void ncc_dev_e2_enc_prefix(unsigned char *p,int *n,int pre,int rex,int force,int two,int op){if(pre)ncc_dev_e2_enc_emit(p,n,pre);if(rex!=0x40||force)ncc_dev_e2_enc_emit(p,n,rex);if(two)ncc_dev_e2_enc_emit(p,n,0x0f);ncc_dev_e2_enc_emit(p,n,op);}
static void ncc_dev_e2_enc_rm(unsigned char *p,int *n,int f,const I *a){int b=(int)a[1],ix=(int)a[3],scale=(int)a[4],sib=a[0]==3&&((b&7)==4||ix>=0);int mode=a[0]==1?3:a[5]==0&&(b&7)!=5?0:ncc_dev_e2_enc_fit8(a[5])?1:2;ncc_dev_e2_enc_emit(p,n,(mode<<6)|((f&7)<<3)|(sib?4:b&7));if(sib)ncc_dev_e2_enc_emit(p,n,((scale==2?1:scale==4?2:scale==8?3:0)<<6)|(((ix>=0?ix:4)&7)<<3)|(b&7));if(a[0]==3)ncc_dev_e2_enc_le(p,n,a[5],mode==1?1:mode==2?4:0);}
static int ncc_dev_e2_enc_rex(int rw,int f,const I *a){int ix=a[0]==3&&a[3]>=0?(int)a[3]:0;return 0x40|(rw<<3)|((f>>3)<<2)|((ix>>3)<<1)|((int)a[1]>>3);}
static int ncc_dev_e2_enc_force(int f,int fw,const I *a){return (fw==8&&f>=4)||(a[0]==1&&a[2]==8&&a[1]>=4);}
static int ncc_dev_e2_enc_primary_form(I code,const I *a,unsigned char *p,int *cursor){const I *b=a+7;int g=primary[code][0],v=primary[code][1],w=(int)a[2],w1=(int)b[2],rr=ncc_dev_e2_enc_gr(a)&&ncc_dev_e2_enc_gr(b),rmem=ncc_dev_e2_enc_gr(a)&&ncc_dev_e2_enc_mem(b),mreg=ncc_dev_e2_enc_mem(a)&&ncc_dev_e2_enc_gr(b),same=w==w1;*cursor=0;if(a[14]!=0)return 0;
 int normal=(g==1||g==2)&&(rr||rmem||mreg)&&same,lea=g==3&&rmem&&w!=8,test=g==4&&(rr||mreg)&&same,mul=g==5&&(rr||rmem)&&same&&w!=8,ext=(g==6||g==7)&&(rr||rmem)&&(w1==8||w1==16)&&w>w1,sxd=g==8&&(rr||rmem)&&w==64&&w1==32;
 int immediate=g==1&&ncc_dev_e2_enc_gr(a)&&b[0]==2&&(b[1]==0||(b[1]==1&&b[5]<0))&&(w==64||(b[1]==0&&ncc_dev_e2_enc_fits(b[5],w/8)));if(!(normal||lea||test||mul||ext||sxd||immediate))return 0;
 if(immediate){int shortimm=w==64&&b[1]==0&&ncc_dev_e2_enc_fit32(b[5]);if(shortimm){ncc_dev_e2_enc_prefix(p,cursor,0,ncc_dev_e2_enc_rex(1,0,a),0,0,0xc7);ncc_dev_e2_enc_rm(p,cursor,0,a);ncc_dev_e2_enc_le(p,cursor,b[5],4);}else{ncc_dev_e2_enc_prefix(p,cursor,w==16?0x66:0,0x40|((w==64)<<3)|((int)a[1]>>3),w==8&&a[1]>=4,0,(w==8?0xb0:0xb8)+((int)a[1]&7));ncc_dev_e2_enc_le(p,cursor,b[5],w/8);}return (*cursor);}
 int reverse=(g==1||g==2||g==4)&&ncc_dev_e2_enc_gr(b),f=(int)(reverse?b[1]:a[1]),fw=reverse?w1:w;const I *m=reverse?a:b;int op=v;if(g==1)op=reverse?(w==8?0x88:0x89):(w==8?0x8a:0x8b);if(g==2)op=v*8+(reverse?0:2)+(w!=8);if(g==4)op=w==8?0x84:0x85;if(g==6||g==7)op=v+(w1==16);ncc_dev_e2_enc_prefix(p,cursor,w==16?0x66:0,ncc_dev_e2_enc_rex(w==64,f,m),ncc_dev_e2_enc_force(f,fw,m),g==5||g==6||g==7,op);ncc_dev_e2_enc_rm(p,cursor,f,m);return (*cursor);
}
static int ncc_dev_e2_enc_extra_form(I code,const I *a,unsigned char *p,int *cursor){const I *b=a+7,*c=a+14;int fam=extra[code][0],v=extra[code][1],w=(int)a[2],w1=(int)b[2],dst=ncc_dev_e2_enc_gr(a)||ncc_dev_e2_enc_mem(a),src=ncc_dev_e2_enc_gr(b)||ncc_dev_e2_enc_mem(b),one=b[0]==0&&c[0]==0,two=b[0]!=0&&c[0]==0,three=c[0]!=0;*cursor=0;int iby=w==8||ncc_dev_e2_enc_fit8(b[5])?1:w==16?2:4,iby3=ncc_dev_e2_enc_fit8(c[5])?1:w==16?2:4;
 int alu=fam==1&&two&&dst&&ncc_dev_e2_enc_width(w)&&ncc_dev_e2_enc_imm(b)&&ncc_dev_e2_enc_fits(b[5],iby),shift=fam==2&&two&&dst&&ncc_dev_e2_enc_width(w)&&((ncc_dev_e2_enc_imm(b)&&b[5]>=-128&&b[5]<=255)||(ncc_dev_e2_enc_gr(b)&&b[1]==1&&w1==8)),unary=fam==3&&one&&dst&&ncc_dev_e2_enc_width(w),setc=fam==4&&one&&((ncc_dev_e2_enc_gr(a)&&w==8)||(ncc_dev_e2_enc_mem(a)&&(w==8||w==0))),cmov=fam==5&&two&&ncc_dev_e2_enc_gr(a)&&src&&w==w1&&w!=8,bit=fam==6&&two&&dst&&ncc_dev_e2_enc_width(w)&&w!=8&&ncc_dev_e2_enc_imm(b)&&b[5]>=0&&b[5]<w,mul=fam==7&&three&&ncc_dev_e2_enc_gr(a)&&src&&w==w1&&w!=8&&ncc_dev_e2_enc_imm(c)&&ncc_dev_e2_enc_fits(c[5],iby3),push=fam==8&&one&&ncc_dev_e2_enc_gr(a)&&w==64,simple=fam==9&&one&&a[0]==0,indirect=fam==10&&one&&((ncc_dev_e2_enc_gr(a)&&w==64)||(ncc_dev_e2_enc_mem(a)&&(w==0||w==64)));
 int movfp=fam==11&&two&&((ncc_dev_e2_enc_xm(a)&&src&&w1==32+32*v)||(dst&&ncc_dev_e2_enc_xm(b)&&w==32+32*v)),tofp=v<2,fpcast=fam==12&&two&&((tofp&&ncc_dev_e2_enc_xm(a)&&ncc_dev_e2_enc_gr(b)&&(w1==32||w1==64))||(!tofp&&ncc_dev_e2_enc_gr(a)&&ncc_dev_e2_enc_xm(b)&&(w==32||w==64))),fp2=fam>=13&&fam<=16&&two&&ncc_dev_e2_enc_xm(a)&&ncc_dev_e2_enc_xm(b);
 if(!(alu||shift||unary||setc||cmov||bit||mul||push||simple||indirect||movfp||fpcast||fp2))return 0;
 if(push){ncc_dev_e2_enc_prefix(p,cursor,0,0x40|((int)a[1]>>3),0,0,v+((int)a[1]&7));return (*cursor);}if(simple){ncc_dev_e2_enc_prefix(p,cursor,0,(v>>8)==1?0x48:0x40,0,(v>>8)==2,v&255);return (*cursor);}
 int first=alu||shift||unary||setc||bit||indirect||(movfp&&!ncc_dev_e2_enc_xm(a)),ext=alu||shift||unary||setc||bit||indirect;const I *m=first?a:b;int f=movfp&&!ncc_dev_e2_enc_xm(a)?(int)b[1]:(int)a[1],fw=movfp&&!ncc_dev_e2_enc_xm(a)?w1:w;if(ext){f=setc?0:v;fw=0;}int ww=setc?8:w,rw=ww==64&&!indirect,pre=ww==16?0x66:0,op=0,sse=movfp||fpcast||fp2;
 if(sse){rw=(movfp&&v==1)||(fpcast&&(tofp?w1==64:w==64));pre=movfp?0x66:fpcast?((v&1)?0xf2:0xf3):fam==13?(v==0?0xf3:0xf2):fam==14&&((v&1)==1)?0x66:fam==15&&v!=1?0x66:fam==16?((v&1)?0xf2:0xf3):0;}
 if(alu)op=w==8?0x80:iby==1?0x83:0x81;if(shift)op=ncc_dev_e2_enc_imm(b)?b[5]==1?(w==8?0xd0:0xd1):(w==8?0xc0:0xc1):(w==8?0xd2:0xd3);if(unary)op=v<=1?(w==8?0xfe:0xff):(w==8?0xf6:0xf7);if(setc)op=0x90+v;if(cmov)op=0x40+v;if(bit)op=0xba;if(mul)op=iby3==1?0x6b:0x69;if(indirect)op=0xff;if(movfp)op=ncc_dev_e2_enc_xm(a)?0x6e:0x7e;if(fpcast)op=tofp?0x2a:0x2c;if(fam==13)op=0x5a;if(fam==14)op=v<2?0x2e:0x2f;if(fam==15)op=v==0?0xef:0x57;if(fam==16)op=v>>1;
 ncc_dev_e2_enc_prefix(p,cursor,pre,ncc_dev_e2_enc_rex(rw,ext?0:f,m),ncc_dev_e2_enc_force(f,fw,m),setc||cmov||bit||sse,op);ncc_dev_e2_enc_rm(p,cursor,f,m);ncc_dev_e2_enc_le(p,cursor,mul?c[5]:b[5],alu?iby:mul?iby3:bit||(shift&&ncc_dev_e2_enc_imm(b)&&b[5]!=1)?1:0);return (*cursor);
}
/* Symbolic and non-I68 forms from the independent I4 encoder. Symbol suffixes
 * are normalized by the caller; 2=PC32, 4=PLT32, 9=GOTPCREL, 23=TPOFF32. */
static int ncc_dev_e2_enc_cond(I code){switch(code){case X_jo:return 0;case X_jno:return 1;case X_jb:return 2;case X_jae:return 3;case X_je:return 4;case X_jne:return 5;case X_jbe:return 6;case X_ja:return 7;case X_js:return 8;case X_jns:return 9;case X_jp:return 10;case X_jnp:return 11;case X_jl:return 12;case X_jge:return 13;case X_jle:return 14;case X_jg:return 15;default:return -1;}}
static int ncc_dev_e2_enc_gpu_template(I code,const I *a,unsigned char *p,unsigned char *s,I *ll,I *sl,I *sym,I *rel,I *fix,int *cursor){
 if(code<0||code>=X_COUNT)return 0;const I *b=a+7;int sh=0;*cursor=0;*sym=-1;*rel=0;*fix=-1;for(int k=0;k<15;k++){p[k]=0;s[k]=0;}
 if(code==X_movdqu){int store=a[0]==3;const I*m=store?a:b,*reg=store?b:a;if(a[14]||!ncc_dev_e2_enc_xm(reg)||m[0]!=3||m[2]!=128||m[1]<0||m[1]>=16||m[3]!=-1||m[4]!=1||m[6]!=-1||!ncc_dev_e2_enc_fit32(m[5]))return 0;ncc_dev_e2_enc_prefix(p,cursor,0xf3,ncc_dev_e2_enc_rex(0,(int)reg[1],m),0,1,store?0x7f:0x6f);ncc_dev_e2_enc_rm(p,cursor,(int)reg[1],m);*ll=*sl=*cursor;for(int k=0;k<15;k++)s[k]=p[k];return *cursor<=15;}
 (*cursor)=ncc_dev_e2_enc_primary_form(code,a,p,cursor);if(!(*cursor))(*cursor)=ncc_dev_e2_enc_extra_form(code,a,p,cursor);
 if((*cursor)){*ll=*sl=(*cursor);for(int k=0;k<15;k++)s[k]=p[k];return (*cursor)<=15;}
 int cc=ncc_dev_e2_enc_cond(code);if((code==X_jmp||code==X_call||cc>=0)&&a[0]==4&&a[6]>=0&&!b[0]){if(code==X_call){ncc_dev_e2_enc_emit(p,cursor,0xe8);}else if(code==X_jmp){ncc_dev_e2_enc_emit(p,cursor,0xe9);s[0]=0xeb;sh=2;}else{ncc_dev_e2_enc_emit(p,cursor,0x0f);ncc_dev_e2_enc_emit(p,cursor,0x80+cc);s[0]=(unsigned char)(0x70+cc);sh=2;}*sym=a[6];*rel=2;*fix=(*cursor);ncc_dev_e2_enc_le(p,cursor,0,4);}
 else if(code==X_tlsadd&&a[0]==4&&a[6]>=0&&!b[0]){ncc_dev_e2_enc_emit(p,cursor,0x49);ncc_dev_e2_enc_emit(p,cursor,0x81);ncc_dev_e2_enc_emit(p,cursor,0xc2);*sym=a[6];*rel=23;*fix=(*cursor);ncc_dev_e2_enc_le(p,cursor,0,4);}
 else if(code==X_tlsbase&&!a[0]){const unsigned char x[]={0x64,0x4c,0x8b,0x14,0x25,0,0,0,0};for(int k=0;k<sizeof x;k++)p[k]=x[k];(*cursor)=sizeof x;}
 else if(code==X_mfence&&!a[0]){ncc_dev_e2_enc_emit(p,cursor,0x0f);ncc_dev_e2_enc_emit(p,cursor,0xae);ncc_dev_e2_enc_emit(p,cursor,0xf0);}
 else if(code>=X_faddp&&code<=X_fstp0&&!a[0]){const unsigned char x[][2]={{0xde,0xc1},{0xde,0xe9},{0xde,0xc9},{0xde,0xf9},{0xdf,0xe9},{0xdd,0xd8}};p[0]=x[code-X_faddp][0];p[1]=x[code-X_faddp][1];(*cursor)=2;}
 else if(code>=X_fld80&&code<=X_fisttp64&&ncc_dev_e2_enc_mem(a)&&!b[0]){const int x[][2]={{0xdb,5},{0xdb,7},{0xd9,0},{0xdd,0},{0xd9,3},{0xdd,3},{0xdf,5},{0xdb,1},{0xdd,1}};int op=x[code-X_fld80][0],ext=x[code-X_fld80][1];ncc_dev_e2_enc_prefix(p,cursor,0,ncc_dev_e2_enc_rex(0,0,a),0,0,op);ncc_dev_e2_enc_rm(p,cursor,ext,a);}
 else if((code==X_xchg||code==X_lock_xadd||code==X_lock_cmpxchg)&&ncc_dev_e2_enc_mem(a)&&ncc_dev_e2_enc_gr(b)&&a[2]==b[2]&&!a[14]){int w=(int)a[2],r=(int)b[1],lock=code!=X_xchg,op=(code==X_xchg?0x86:code==X_lock_xadd?0xc0:0xb0)+(w!=8);if(lock)ncc_dev_e2_enc_emit(p,cursor,0xf0);ncc_dev_e2_enc_prefix(p,cursor,w==16?0x66:0,ncc_dev_e2_enc_rex(w==64,r,a),ncc_dev_e2_enc_force(r,w,a),lock,op);ncc_dev_e2_enc_rm(p,cursor,r,a);}
 else if(a[14]==0&&((a[0]==3&&a[6]>=0&&ncc_dev_e2_enc_gr(b))||(b[0]==3&&b[6]>=0&&ncc_dev_e2_enc_gr(a)))){
  /* RIP-relative symbolic forms. Legacy I4 chooses direction from operand roles. */
  int g=primary[code][0],v=primary[code][1],rev=a[0]==3;const I *m=rev?a:b,*r=rev?b:a;int w=(int)a[2],f=(int)r[1],op=0,two=0;
  if(g==1&&a[2]==b[2])op=rev?(w==8?0x88:0x89):(w==8?0x8a:0x8b);
  else if(g==2&&a[2]==b[2])op=v*8+(rev?0:2)+(w!=8);
  else if(g==3&&!rev&&w!=8)op=0x8d;
  else if(g==4&&rev&&a[2]==b[2])op=w==8?0x84:0x85;
  else if(g==5&&!rev&&w!=8&&a[2]==b[2]){op=0xaf;two=1;}
  else if((g==6||g==7)&&!rev&&(b[2]==8||b[2]==16)&&w>b[2]){op=v+(b[2]==16);two=1;}
  else if(g==8&&!rev&&w==64&&b[2]==32)op=0x63;
  else return 0;
  ncc_dev_e2_enc_prefix(p,cursor,w==16?0x66:0,0x40|((w==64)<<3)|((f>>3)<<2),r[2]==8&&f>=4,two,op);ncc_dev_e2_enc_emit(p,cursor,((f&7)<<3)|5);*sym=m[6];*rel=2;*fix=(*cursor);ncc_dev_e2_enc_le(p,cursor,0,4);
 }else return 0;
 if((*cursor)<1||(*cursor)>15)return 0;*ll=(*cursor);*sl=sh?sh:(*cursor);if(!sh)for(int k=0;k<15;k++)s[k]=p[k];return 1;
}
