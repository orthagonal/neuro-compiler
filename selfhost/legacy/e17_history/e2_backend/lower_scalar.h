#ifndef E2_LOWER_SCALAR_H
#define E2_LOWER_SCALAR_H
#include "compiler/shared/device_abi/device.h"
#include "x86_ids.h"
typedef unsigned char B;
/* Descriptor packs only bounded register/width/address mode fields. The
 * second lane value preserves the full 64-bit immediate/displacement/symbol. */
static I ncc_dev_e2_regd(I r,I w){return 1+((r>=16?r-16:r)<<3)+((r>=16?128:w)<<8);}
static I ncc_dev_e2_memd(I r,I w,I index,I scale,I symbol){return 3+(r<<3)+(w<<8)+((index+1)<<16)+(scale<<21)+(symbol<<25);}
static I ncc_dev_e2_l_width_of(I t){if(t==2||t==3||t==12)return 8;if(t==4||t==5)return 16;if(t==6||t==7||t==10)return 32;if(t==0||t==1)return 0;return 64;}
static int ncc_dev_e2_l_is_fp(I t){return t==10||t==11;}
static int ncc_dev_e2_l_is_signed(I t){return t==2||t==4||t==6||t==8;}
static int ncc_dev_e2_popcount(unsigned long long x){int n=0;while(x){n++;x&=x-1;}return n;}
static void ncc_dev_e2_unpack(I*o,I d,I v){I kind=d&7;o[0]=kind;o[1]=(d>>3)&31;o[2]=(d>>8)&255;o[3]=kind==3?((d>>16)&31)-1:-1;o[4]=kind==3?(d>>21)&15:1;o[5]=kind==2||(kind==3&&!(d&(1LL<<25)))?v:0;o[6]=kind==4||(kind==3&&(d&(1LL<<25)))?v:-1;}
#define WDECL I*wh,I*wa,I*wl,I*ws,U*we
#define WARGS wh,wa,wl,ws,we
static void ncc_dev_e2_w_put(WDECL,I code,I xd,I xv,I yd,I yv,I zd,I zv,I kind,I target,I reloc){I j=ws[0]+ws[1]++;if(!wh)return;if(j>=ws[2]){ncc_ptx_atomic_or_u32(we,16u);return;}I*q=wh+8*j;q[0]=code;q[1]=ws[3];q[2]=ws[4];q[3]=kind;q[4]=target;q[5]=reloc;q[6]=-1;q[7]=ws[4];ncc_dev_e2_unpack(wa+21*j,xd,xv);ncc_dev_e2_unpack(wa+21*j+7,yd,yv);ncc_dev_e2_unpack(wa+21*j+14,zd,zv);}
static void ncc_dev_e2_w_p0(WDECL,I code){ncc_dev_e2_w_put(WARGS,code,0,0,0,0,0,0,0,-1,0);}
static void ncc_dev_e2_w_p1(WDECL,I code,I ad,I av){ncc_dev_e2_w_put(WARGS,code,ad,av,0,0,0,0,0,-1,0);}
static void ncc_dev_e2_w_p2(WDECL,I code,I ad,I av,I bd,I bv){ncc_dev_e2_w_put(WARGS,code,ad,av,bd,bv,0,0,0,-1,0);}
static void ncc_dev_e2_w_branch(WDECL,I code,I kind,I id){ncc_dev_e2_w_put(WARGS,code,4,0,0,0,0,0,kind,id,2);}
static void ncc_dev_e2_w_label(WDECL,I slot){I j=ws[0]+ws[1];ncc_dev_e2_w_put(WARGS,-1,0,0,0,0,0,0,0,-1,0);if(wh&&j<ws[2]){wh[8*j+6]=ws[4]*4+slot;wl[ws[4]*4+slot]=j;}}
static void ncc_dev_e2_w_copy(WDECL,I d,I s,I w){if(d==s)return;if(d<16&&s<16)ncc_dev_e2_w_p2(WARGS,X_mov,ncc_dev_e2_regd(d,w),0,ncc_dev_e2_regd(s,w),0);else if(d>=16&&s>=16){ncc_dev_e2_w_p2(WARGS,w==32?X_movd:X_movq,ncc_dev_e2_regd(11,w),0,ncc_dev_e2_regd(s,w),0);ncc_dev_e2_w_p2(WARGS,w==32?X_movd:X_movq,ncc_dev_e2_regd(d,w),0,ncc_dev_e2_regd(11,w),0);}else ncc_dev_e2_w_p2(WARGS,w==32?X_movd:X_movq,ncc_dev_e2_regd(d,w),0,ncc_dev_e2_regd(s,w),0);}
static void ncc_dev_e2_w_load(WDECL,I d,I ad,I av,I w){if(d<16)ncc_dev_e2_w_p2(WARGS,X_mov,ncc_dev_e2_regd(d,w),0,ad,av);else ncc_dev_e2_w_p2(WARGS,w==32?X_movd:X_movq,ncc_dev_e2_regd(d,w),0,ad,av);}
static void ncc_dev_e2_w_store(WDECL,I ad,I av,I s,I w){if(s<16)ncc_dev_e2_w_p2(WARGS,X_mov,ad,av,ncc_dev_e2_regd(s,w),0);else ncc_dev_e2_w_p2(WARGS,w==32?X_movd:X_movq,ad,av,ncc_dev_e2_regd(s,w),0);}
#endif
