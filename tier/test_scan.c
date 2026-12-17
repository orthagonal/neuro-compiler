#include <assert.h>
#include <stdio.h>
#define GFN static
#include "body.h"
#include "pack.h"
#include "parallel.h"
#include "scan_pack.h"
int main(void){static R20GPlan p;static GParallel w;p.ok=1;unsigned x=1;long long tests=0;for(int trial=0;trial<20;trial++){for(int c=0;c<6;c++)for(GI i=0;i<R20G_P;i++){x=x*1664525u+1013904223u;w.scan[c][i]=trial==0?0:trial==1?1:(x>>31);}
 static GI expect[6][R20G_P];for(int c=0;c<6;c++){GI sum=0;for(GI i=0;i<R20G_P;i++){expect[c][i]=sum;sum+=w.scan[c][i];}}for(GI step=1;step<R20G_P;step*=2)for(GI i=R20G_P/(2*step);i-->0;)gs_up(&p,&w,step,i);gs_zero(&p,&w);for(GI step=R20G_P/2;step>0;step/=2)for(GI i=R20G_P/(2*step);i-->0;)gs_down(&p,&w,step,i);for(int c=0;c<6;c++)for(GI i=0;i<R20G_P;i++){assert(w.scan[c][i]==expect[c][i]);tests++;}}
printf("exclusive scan values: %lld/%lld\n",tests,tests);return 0;}
