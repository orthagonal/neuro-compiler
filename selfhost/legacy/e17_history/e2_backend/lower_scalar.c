#include "lower_scalar.h"
static I ncc_dev_e2_l_frame_total(I bytes,I mask){I x=ncc_dev_e2_popcount((unsigned long long)mask>>16),g=ncc_dev_e2_popcount((unsigned long long)mask&65535);return ((x?(bytes+15)/16*16+16*x:bytes)+8*g+15)/16*16;}
static void ncc_dev_e2_l_prologue(I*wh,I*wa,I*wl,I*ws,U*we,I bytes,I mask,int probes){
 I saved=8*ncc_dev_e2_popcount((unsigned long long)mask&65535),reserve=ncc_dev_e2_l_frame_total(bytes,mask)-saved;
 ncc_dev_e2_w_p1(wh,wa,wl,ws,we,X_push,ncc_dev_e2_regd(5,64),0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_mov,ncc_dev_e2_regd(5,64),0,ncc_dev_e2_regd(4,64),0);for(int r=0;r<16;r++)if(mask&(1LL<<r))ncc_dev_e2_w_p1(wh,wa,wl,ws,we,X_push,ncc_dev_e2_regd(r,64),0);
 /* W3: probe each page before a large Windows stack decrement. R11 is volatile. */
 if(probes&&reserve>=4096)for(I off=4096;;off+=4096){I d=imin(off,reserve);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_mov,ncc_dev_e2_regd(11,64),0,ncc_dev_e2_memd(4,64,-1,1,0),-d);if(d==reserve)break;}
 if(reserve)ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_sub,ncc_dev_e2_regd(4,64),0,2,reserve);I at=(bytes+15)/16*16;for(int r=22;r<32;r++)if(mask&(1LL<<r)){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_movdqu,ncc_dev_e2_memd(4,128,-1,1,0),at,ncc_dev_e2_regd(r,128),0);at+=16;}
}
static void ncc_dev_e2_l_epilogue(I*wh,I*wa,I*wl,I*ws,U*we,I bytes,I mask){
 I saved=8*ncc_dev_e2_popcount((unsigned long long)mask&65535),reserve=ncc_dev_e2_l_frame_total(bytes,mask)-saved;
 I at=(bytes+15)/16*16;for(int r=22;r<32;r++)if(mask&(1LL<<r)){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_movdqu,ncc_dev_e2_regd(r,128),0,ncc_dev_e2_memd(4,128,-1,1,0),at);at+=16;}if(reserve)ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_add,ncc_dev_e2_regd(4,64),0,2,reserve);for(int r=15;r>=0;r--)if(mask&(1LL<<r))ncc_dev_e2_w_p1(wh,wa,wl,ws,we,X_pop,ncc_dev_e2_regd(r,64),0);ncc_dev_e2_w_p1(wh,wa,wl,ws,we,X_pop,ncc_dev_e2_regd(5,64),0);ncc_dev_e2_w_p0(wh,wa,wl,ws,we,X_ret);
}
static void ncc_dev_e2_l_int_fp(I*wh,I*wa,I*wl,I*ws,U*we,I d,I s,I sw,int invert){
 ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_mov,ncc_dev_e2_regd(11,32),0,2,0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,sw==32?X_movd:X_movq,ncc_dev_e2_regd(17,sw),0,ncc_dev_e2_regd(11,sw),0);
 ncc_dev_e2_w_p2(wh,wa,wl,ws,we,sw==32?X_ucomiss:X_ucomisd,ncc_dev_e2_regd(s,sw),0,ncc_dev_e2_regd(17,sw),0);
 ncc_dev_e2_w_p1(wh,wa,wl,ws,we,invert?X_sete:X_setne,ncc_dev_e2_regd(10,8),0);ncc_dev_e2_w_p1(wh,wa,wl,ws,we,invert?X_setnp:X_setp,ncc_dev_e2_regd(11,8),0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,invert?X_and:X_or,ncc_dev_e2_regd(10,8),0,ncc_dev_e2_regd(11,8),0);
 ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_movzx,ncc_dev_e2_regd(d,32),0,ncc_dev_e2_regd(10,8),0);
}
static void ncc_dev_e2_l_cast(I*wh,I*wa,I*wl,I*ws,U*we,I d,I s,I st,I dt){
 I sw=ncc_dev_e2_l_width_of(st),dw=ncc_dev_e2_l_width_of(dt);
 if(dt==12){if(ncc_dev_e2_l_is_fp(st))ncc_dev_e2_l_int_fp(wh,wa,wl,ws,we,d,s,sw,0);else{ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_test,ncc_dev_e2_regd(s,sw),0,ncc_dev_e2_regd(s,sw),0);ncc_dev_e2_w_p1(wh,wa,wl,ws,we,X_setne,ncc_dev_e2_regd(d,8),0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_movzx,ncc_dev_e2_regd(d,32),0,ncc_dev_e2_regd(d,8),0);}return;}
 if(!ncc_dev_e2_l_is_fp(st)&&!ncc_dev_e2_l_is_fp(dt)){
  if(dw<=sw){ncc_dev_e2_w_copy(wh,wa,wl,ws,we,d,s,dw);return;}
  if(sw==32){if(ncc_dev_e2_l_is_signed(st))ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_movsxd,ncc_dev_e2_regd(d,64),0,ncc_dev_e2_regd(s,32),0);else ncc_dev_e2_w_copy(wh,wa,wl,ws,we,d,s,32);}
  else ncc_dev_e2_w_p2(wh,wa,wl,ws,we,ncc_dev_e2_l_is_signed(st)?X_movsx:X_movzx,ncc_dev_e2_regd(d,dw),0,ncc_dev_e2_regd(s,sw),0);return;
 }
 if(ncc_dev_e2_l_is_fp(st)&&ncc_dev_e2_l_is_fp(dt)){if(sw==dw)ncc_dev_e2_w_copy(wh,wa,wl,ws,we,d,s,dw);else ncc_dev_e2_w_p2(wh,wa,wl,ws,we,dw==64?X_cvtss2sd:X_cvtsd2ss,ncc_dev_e2_regd(d,dw),0,ncc_dev_e2_regd(s,sw),0);return;}
 if(!ncc_dev_e2_l_is_fp(st)){
  I cv=dw==32?X_cvtsi2ss:X_cvtsi2sd;
  if(st==9){
   ncc_dev_e2_w_copy(wh,wa,wl,ws,we,10,s,64);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_test,ncc_dev_e2_regd(10,64),0,ncc_dev_e2_regd(10,64),0);ncc_dev_e2_w_branch(wh,wa,wl,ws,we,X_jns,2,ws[4]*4);
   ncc_dev_e2_w_copy(wh,wa,wl,ws,we,11,10,64);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_shr,ncc_dev_e2_regd(10,64),0,2,1);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_and,ncc_dev_e2_regd(11,64),0,2,1);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_or,ncc_dev_e2_regd(10,64),0,ncc_dev_e2_regd(11,64),0);
   ncc_dev_e2_w_p2(wh,wa,wl,ws,we,cv,ncc_dev_e2_regd(d,dw),0,ncc_dev_e2_regd(10,64),0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,dw==32?X_addss:X_addsd,ncc_dev_e2_regd(d,dw),0,ncc_dev_e2_regd(d,dw),0);ncc_dev_e2_w_branch(wh,wa,wl,ws,we,X_jmp,2,ws[4]*4+1);
   ncc_dev_e2_w_label(wh,wa,wl,ws,we,0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,cv,ncc_dev_e2_regd(d,dw),0,ncc_dev_e2_regd(10,64),0);ncc_dev_e2_w_label(wh,wa,wl,ws,we,1);return;
  }
  I tw=sw;if(sw<32){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,ncc_dev_e2_l_is_signed(st)?X_movsx:X_movzx,ncc_dev_e2_regd(10,32),0,ncc_dev_e2_regd(s,sw),0);s=10;tw=32;}
  if(sw==32&&!ncc_dev_e2_l_is_signed(st)){ncc_dev_e2_w_copy(wh,wa,wl,ws,we,10,s,32);s=10;tw=64;}
  ncc_dev_e2_w_p2(wh,wa,wl,ws,we,cv,ncc_dev_e2_regd(d,dw),0,ncc_dev_e2_regd(s,tw),0);return;
 }
 I cv=sw==32?X_cvttss2si:X_cvttsd2si;
 if(dt==9){
  ncc_dev_e2_w_copy(wh,wa,wl,ws,we,16,s,sw);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_mov,ncc_dev_e2_regd(11,sw),0,2,sw==32?0x5f000000LL:0x43e0000000000000LL);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,sw==32?X_movd:X_movq,ncc_dev_e2_regd(17,sw),0,ncc_dev_e2_regd(11,sw),0);
  ncc_dev_e2_w_p2(wh,wa,wl,ws,we,sw==32?X_ucomiss:X_ucomisd,ncc_dev_e2_regd(16,sw),0,ncc_dev_e2_regd(17,sw),0);ncc_dev_e2_w_branch(wh,wa,wl,ws,we,X_jb,2,ws[4]*4);
  ncc_dev_e2_w_p2(wh,wa,wl,ws,we,sw==32?X_subss:X_subsd,ncc_dev_e2_regd(16,sw),0,ncc_dev_e2_regd(17,sw),0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,cv,ncc_dev_e2_regd(10,64),0,ncc_dev_e2_regd(16,sw),0);
  ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_mov,ncc_dev_e2_regd(11,64),0,2,(I)0x8000000000000000ULL);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_xor,ncc_dev_e2_regd(10,64),0,ncc_dev_e2_regd(11,64),0);ncc_dev_e2_w_branch(wh,wa,wl,ws,we,X_jmp,2,ws[4]*4+1);
  ncc_dev_e2_w_label(wh,wa,wl,ws,we,0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,cv,ncc_dev_e2_regd(10,64),0,ncc_dev_e2_regd(16,sw),0);ncc_dev_e2_w_label(wh,wa,wl,ws,we,1);ncc_dev_e2_w_copy(wh,wa,wl,ws,we,d,10,64);return;
 }
 I tw=dw==64||(dw==32&&!ncc_dev_e2_l_is_signed(dt))?64:32;ncc_dev_e2_w_p2(wh,wa,wl,ws,we,cv,ncc_dev_e2_regd(d,tw),0,ncc_dev_e2_regd(s,sw),0);
}
static void ncc_dev_e2_l_recipe(I*wh,I*wa,I*wl,I*ws,U*we,const I*z,const I*a,I bytes,I mask,I ref,I F,const I*fnmap){
 I c=z[0],width=z[1],d=a[1],x=a[3],y=a[5];
 if((c==4||c==7)&&(x<0||x>=F)){ncc_ptx_atomic_or_u32(we,64u);return;}
 if((c==11||c==89)&&(z[13]<0||z[13]>=16)){ncc_ptx_atomic_or_u32(we,2u);return;}
 if(c==12){ncc_dev_e2_l_epilogue(wh,wa,wl,ws,we,bytes,mask);return;}
 if(c==10||c==11){const int cc[]={X_jo,X_jno,X_jb,X_jae,X_je,X_jne,X_jbe,X_ja,X_js,X_jns,X_jp,X_jnp,X_jl,X_jge,X_jle,X_jg};ncc_dev_e2_w_branch(wh,wa,wl,ws,we,c==10?X_jmp:cc[z[13]],1,d);return;}
 if(c==7||c==9){ncc_dev_e2_w_put(wh,wa,wl,ws,we,X_call,4,0,0,0,0,0,3,c==7?fnmap[x]:ref,c==9?4:2);return;}
 if(c==8){ncc_dev_e2_w_p1(wh,wa,wl,ws,we,X_call,ncc_dev_e2_regd(x,64),0);return;}
 if(c==130){ncc_dev_e2_w_p0(wh,wa,wl,ws,we,X_ud2);return;}
 if(c==137||c==138){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,c==137?X_sub:X_add,ncc_dev_e2_regd(4,64),0,2,d);return;}
 if(c==132){I address_d=ncc_dev_e2_memd(a[2]==16?4:5,width,-1,1,(-1)>=0),address_v=((-1)>=0?(-1):(a[2]==15?x:a[2]==16?x:x-ncc_dev_e2_l_frame_total(bytes,mask)));ncc_dev_e2_w_load(wh,wa,wl,ws,we,d,address_d,address_v,width);return;}
 if(c==133){I address_d=ncc_dev_e2_memd(a[0]==16?4:5,width,-1,1,(-1)>=0),address_v=((-1)>=0?(-1):(a[0]==16?d:d-ncc_dev_e2_l_frame_total(bytes,mask)));ncc_dev_e2_w_store(wh,wa,wl,ws,we,address_d,address_v,x,width);return;}
 if(c==134||c==1){ncc_dev_e2_w_copy(wh,wa,wl,ws,we,d,x,width);return;}
 if(c==135||c==136){
  I sw=a[5];if(a[2]==4){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_mov,ncc_dev_e2_regd(d,width),0,2,c==135?(I)((a[3]^(1LL<<(sw-1)))-(1LL<<(sw-1))):a[3]&((1ULL<<sw)-1));return;}
  if(sw>=width){ncc_dev_e2_w_copy(wh,wa,wl,ws,we,d,x,width);return;}
  if(sw==32){if(c==135)ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_movsxd,ncc_dev_e2_regd(d,64),0,ncc_dev_e2_regd(x,32),0);else ncc_dev_e2_w_copy(wh,wa,wl,ws,we,d,x,32);}
  else ncc_dev_e2_w_p2(wh,wa,wl,ws,we,c==135?X_movsx:X_movzx,ncc_dev_e2_regd(d,width),0,ncc_dev_e2_regd(x,sw),0);return;
 }
 if(c==3){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_lea,ncc_dev_e2_regd(d,64),0,ncc_dev_e2_memd(5,64,-1,1,(-1)>=0),((-1)>=0?(-1):(x-ncc_dev_e2_l_frame_total(bytes,mask))));return;}
 if(c==4||c==5||c==6){I id=c==4?fnmap[x]:ref;ncc_dev_e2_w_put(wh,wa,wl,ws,we,c==6?X_mov:X_lea,ncc_dev_e2_regd(d,64),0,ncc_dev_e2_memd(0,64,-1,1,(id)>=0),((id)>=0?(id):(0)),0,0,3,id,c==6?9:2);return;}
 if(c==13){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_lea,ncc_dev_e2_regd(d,width),0,ncc_dev_e2_memd(x,width,-1,1,0),y);return;}
 if(c==14){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_lea,ncc_dev_e2_regd(d,width),0,ncc_dev_e2_memd(x,width,y,a[7],0),a[8]==4?a[9]:0);return;}
 if((c==56||c==69)&&a[4]==4){ncc_dev_e2_w_put(wh,wa,wl,ws,we,X_imul,ncc_dev_e2_regd(d,width),0,ncc_dev_e2_regd(x,width),0,2,y,0,-1,0);return;}
 if(c==15||c==75){ncc_dev_e2_l_cast(wh,wa,wl,ws,we,d,x,a[5],a[7]);return;}
 if(c==16){ncc_dev_e2_l_cast(wh,wa,wl,ws,we,d,x,z[12],12);return;}
 if(c==18){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_movsxd,ncc_dev_e2_regd(d,64),0,ncc_dev_e2_regd(x,32),0);return;}
 if(c==19||c==20){ncc_dev_e2_w_copy(wh,wa,wl,ws,we,d,x,32);return;}
 if(c==76||c==77){ncc_dev_e2_l_int_fp(wh,wa,wl,ws,we,d,x,ncc_dev_e2_l_width_of(z[12]),c==77);return;}
 if(c==131){ncc_dev_e2_l_int_fp(wh,wa,wl,ws,we,10,d,ncc_dev_e2_l_width_of(z[12]),0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_test,ncc_dev_e2_regd(10,32),0,ncc_dev_e2_regd(10,32),0);return;}
 if(c==129){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_mov,ncc_dev_e2_regd(11,width),0,2,x);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,width==32?X_movd:X_movq,ncc_dev_e2_regd(d,width),0,ncc_dev_e2_regd(11,width),0);return;}
 if(c>=90&&c<=93){if(c==90||c==92)ncc_dev_e2_w_p0(wh,wa,wl,ws,we,width==64?X_cqo:X_cdq);else ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_xor,ncc_dev_e2_regd(2,32),0,ncc_dev_e2_regd(2,32),0);ncc_dev_e2_w_p1(wh,wa,wl,ws,we,c==90||c==92?X_idiv:X_div,ncc_dev_e2_regd(y,width),0);return;}
 if(c>=94&&c<=96){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,c==94?X_shl:c==95?X_sar:X_shr,ncc_dev_e2_regd(d,width),0,ncc_dev_e2_regd(1,8),0);return;}
 if(c==89){const int cc[]={X_cmovo,X_cmovno,X_cmovb,X_cmovae,X_cmove,X_cmovne,X_cmovbe,X_cmova,X_cmovs,X_cmovns,X_cmovp,X_cmovnp,X_cmovl,X_cmovge,X_cmovle,X_cmovg};ncc_dev_e2_w_p2(wh,wa,wl,ws,we,cc[z[13]],ncc_dev_e2_regd(d,32),0,ncc_dev_e2_regd(y,32),0);return;}
 if(c>=78&&c<=88){
  I sw=ncc_dev_e2_l_width_of(z[12]);
  if(c<=81){const int s[]={X_addss,X_subss,X_mulss,X_divss},q[]={X_addsd,X_subsd,X_mulsd,X_divsd};ncc_dev_e2_w_p2(wh,wa,wl,ws,we,sw==32?s[c-78]:q[c-78],ncc_dev_e2_regd(d,sw),0,ncc_dev_e2_regd(y,sw),0);return;}
  if(c==82){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,sw==32?X_movd:X_movq,ncc_dev_e2_regd(11,sw),0,ncc_dev_e2_regd(x,sw),0);if(sw==32)ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_xor,ncc_dev_e2_regd(11,32),0,2,0x80000000LL);else{ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_mov,ncc_dev_e2_regd(10,64),0,2,(I)0x8000000000000000ULL);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_xor,ncc_dev_e2_regd(11,64),0,ncc_dev_e2_regd(10,64),0);}ncc_dev_e2_w_p2(wh,wa,wl,ws,we,sw==32?X_movd:X_movq,ncc_dev_e2_regd(d,sw),0,ncc_dev_e2_regd(11,sw),0);return;}
  const int codes[]={X_sete,X_setne,X_setb,X_setbe,X_seta,X_setae};ncc_dev_e2_w_p2(wh,wa,wl,ws,we,sw==32?X_ucomiss:X_ucomisd,ncc_dev_e2_regd(x,sw),0,ncc_dev_e2_regd(y,sw),0);ncc_dev_e2_w_p1(wh,wa,wl,ws,we,codes[c-83],ncc_dev_e2_regd(d,8),0);
  if(c<=86){ncc_dev_e2_w_p1(wh,wa,wl,ws,we,c==84?X_setp:X_setnp,ncc_dev_e2_regd(11,8),0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,c==84?X_or:X_and,ncc_dev_e2_regd(d,8),0,ncc_dev_e2_regd(11,8),0);}ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_movzx,ncc_dev_e2_regd(d,32),0,ncc_dev_e2_regd(d,8),0);return;
 }
 if(c>=21&&c<=72){I op=(c-21)%13;
  if(op==0){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_mov,ncc_dev_e2_regd(d,width),0,2,x);return;}
  if(op==1){I tag=a[12]==4&&a[13]==0x47313643LL,index=tag&&a[4]==2?y:-1,scale=index>=0?a[9]:1;ncc_dev_e2_w_load(wh,wa,wl,ws,we,d,ncc_dev_e2_memd(x,width,index,scale,0),a[7],width);return;}
  if(op==2){I tag=a[12]==4&&(a[13]==0x47313643LL||a[13]==0x47313743LL),index=tag&&a[4]==2?y:-1,scale=index>=0?a[9]:1,disp=tag?(index>=0?a[7]:a[5]):0;ncc_dev_e2_w_store(wh,wa,wl,ws,we,ncc_dev_e2_memd(d,width,index,scale,0),disp,x,width);return;}
  if(op==3||op==4){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_cmp,ncc_dev_e2_regd(d,width),0,op==3?ncc_dev_e2_regd(x,width):2,op==3?0:x);return;}
  if(op==5||op==6){ncc_dev_e2_w_p1(wh,wa,wl,ws,we,op==5?X_neg:X_not,ncc_dev_e2_regd(d,width),0);return;}
  if(op==9&&width==8){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_movzx,ncc_dev_e2_regd(10,32),0,ncc_dev_e2_regd(d,8),0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_movzx,ncc_dev_e2_regd(11,32),0,ncc_dev_e2_regd(y,8),0);ncc_dev_e2_w_p2(wh,wa,wl,ws,we,X_imul,ncc_dev_e2_regd(10,32),0,ncc_dev_e2_regd(11,32),0);ncc_dev_e2_w_copy(wh,wa,wl,ws,we,d,10,8);return;}
  const int codes[]={X_add,X_sub,X_imul,X_and,X_or,X_xor};if(op>=7){ncc_dev_e2_w_p2(wh,wa,wl,ws,we,codes[op-7],ncc_dev_e2_regd(d,width),0,ncc_dev_e2_regd(y,width),0);return;}
 }
 ncc_ptx_atomic_or_u32(we,2u);
}
void ncc_e2_lower_pass_scalar(I N,I stride,I F,I T,I M,const I*count,const I*h,const I*a,const I*nf,const I*frame,const I*saved,
 const I*refs,const I*symmap,const B*valid,I*keys,I*length,const I*perm,const I*offsets,I*out_h,I*out_a,I*rowmap,I*labels,U*error,const I*entry,const I*firstblock,int emit,I*scratch,int probes){
 I b=batch_id(),t=lane_id();if(t>=T)return;I task=emit?perm[b*T+t]:t;
 if(!emit){keys[b*T+t]=0x7fffffffffffffffLL;length[b*T+t]=0;}
 if(!valid[b])return;if(count[b]<0||count[b]>N){if(!t)ncc_ptx_atomic_or_u32(error+b,1u);return;}
 int pro=task>=N;I f=pro?task-N:task<count[b]?h[(b*stride+task)*16+5]:-1;
 if(f<0)return;if(f>=nf[b]||f>=F){ncc_ptx_atomic_or_u32(error+b,1u);return;}
 if(saved[b*F+f]&~0xffc0f0c8LL){ncc_ptx_atomic_or_u32(error+b,2u);return;}
 if(frame[b*F+f]<0||frame[b*F+f]>0x7ffff000LL){ncc_ptx_atomic_or_u32(error+b,16u);return;}
 I*wh=emit?out_h+b*M*8:0,*wa=emit?out_a+b*M*21:0,*wl=labels+b*N*4,*ws=scratch+(b*T+t)*5;U*we=error+b;ws[0]=emit?offsets[b*(T+1)+t]:0;ws[1]=0;ws[2]=M;ws[3]=f;ws[4]=task;
 if(pro){ncc_dev_e2_l_prologue(wh,wa,wl,ws,we,frame[b*F+f],saved[b*F+f],probes);if(entry[b*F+f]<0){ncc_ptx_atomic_or_u32(error+b,1u);return;}if(entry[b*F+f]!=firstblock[b*F+f])ncc_dev_e2_w_branch(wh,wa,wl,ws,we,X_jmp,1,entry[b*F+f]);}
 else ncc_dev_e2_l_recipe(wh,wa,wl,ws,we,h+(b*stride+task)*16,a+(b*stride+task)*14,frame[b*F+f],saved[b*F+f],refs[b*N+task],F,symmap+b*F);
 if(!emit){keys[b*T+t]=f*(N+1)+(pro?0:task+1);length[b*T+t]=ws[1];}
 else if(!pro)rowmap[b*(N+1)+task]=ws[0];
}
