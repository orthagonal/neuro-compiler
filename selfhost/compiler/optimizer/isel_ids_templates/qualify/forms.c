/* Test-only wrapper around the actual production lowering and encoder. */
#include "../../legacy/e17_history/e2_backend/lower_scalar.c"
#include "../../legacy/e17_history/e2_backend/encode.c"
int forms_test(I code,I w,I d,I x,I y,I scale,I disp,unsigned char*out){I h[16]={0},a[14]={0},wh[16]={0},wa[42]={0},wl[4]={0},ws[5]={0,0,2,0,0};U err=0;h[0]=code;h[1]=w;a[0]=a[2]=2;a[1]=d;a[3]=x;if(code==14){a[4]=2;a[5]=y;a[6]=4;a[7]=scale;a[8]=4;a[9]=disp;}else{a[4]=4;a[5]=disp;}ncc_dev_e2_l_recipe(wh,wa,wl,ws,&err,h,a,0,0,0,0,0);if(err||ws[1]!=1)return -1;unsigned char shortb[15];I n=0,s=0,sym=-1,rel=0,fix=-1;int cursor=0;if(!ncc_dev_e2_enc_gpu_template(wh[0],wa,out,shortb,&n,&s,&sym,&rel,&fix,&cursor))return -2;return (int)n;}
