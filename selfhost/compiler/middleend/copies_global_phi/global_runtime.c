#include "runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef E2I I;
static int invoke(const E2Runtime*t,const char*n,I lanes,void**a){return t->launch(t->user,n,(unsigned)lanes,1,a);}
#define RUN(name,N,...) do{void*args[]={__VA_ARGS__};rc=invoke(t,#name,N,args);if(rc)goto done;}while(0)
#define AL(p,N) do{rc=t->alloc(t->user,(void**)&p,(size_t)(N)*sizeof(*p));if(rc||!p){if(!rc)rc=1;goto done;}own[n++]=p;}while(0)
#define FILL(p,N) do{I len=N,zero=0;RUN(ncc_e2_fill,len,&len,&zero,&p);}while(0)
/* Diagnostic-only G4B12 snapshots.  These are host copies requested only
 * when explicitly enabled; the production allocator remains GPU-resident. */
static void global_capture_vec(const E2Runtime*t,const char*name,const I*p,I n){
 const char*d=getenv("NCC_GLOBAL_CAPTURE_DIR");if(!d||!*d||!t||!t->read_bytes||!p||n<1)return;
 size_t z=(size_t)n*sizeof(I);I*x=(I*)malloc(z);if(!x)return;
 int rr=t->read_bytes(t->user,x,p,z);if(rr){fprintf(stderr,"G4B12 capture read failed %s n=%lld bytes=%zu rc=%d\n",name,(long long)n,z,rr);}
 else {char path[1024];if(snprintf(path,sizeof path,"%s\\%s",d,name)>0&&strlen(path)<sizeof path){FILE*f=fopen(path,"wb");if(f){fwrite(x,1,z,f);fclose(f);}}}
 free(x);
}
/* Each fixed round uses the existing device scan implementation. */
static int scan(const E2Runtime*t,I V,int mode,const I*in,I*out,I*scratch){int rc=t->copy(t->user,out,in,(size_t)V*8);I*a=out,*b=scratch;for(I step=1;!rc&&step<V;step*=2){void*args[]={&V,&step,&mode,&a,&b};rc=invoke(t,"ncc_e2_scan",V,args);I*q=a;a=b;b=q;}if(!rc&&a!=out)rc=t->copy(t->user,out,a,(size_t)V*8);return rc;}
int e17bo_global_refine_target(const E2Runtime*t,I V,I O,I F,int win,const I*owner,const I*begin,const I*end,const I*bank,const I*width,const I*uses,const I*protect,const float*net,I*home){if(!t||V<1||V>3000000||O<1||F<1)return 1;
 void*own[19];int n=0,rc=0;I *work=0,*keys=0,*perm=0,*tmp=0,*ptmp=0,*stop=0,*occ=0,*eligible=0,*prefix=0,*suffix=0,*scratch=0,*chosen=0,*used0=0,*used1=0,*cost0=0,*cost1=0;unsigned*bad=0;
 AL(work,V);AL(keys,V);AL(perm,V);AL(tmp,V);AL(ptmp,V);AL(stop,V);AL(occ,V);AL(eligible,V);AL(prefix,V);AL(suffix,V);AL(scratch,V);AL(chosen,V);AL(used0,F);AL(used1,F);AL(cost0,F);AL(cost1,F);AL(bad,1);FILL(used0,F);FILL(used1,F);FILL(cost0,F);FILL(cost1,F);I one=1;unsigned zero=0;RUN(ncc_e2_fill_u,1,&one,&zero,&bad);
 RUN(ncc_bo_global_init,V,&O,&F,&V,&win,&owner,&begin,&end,&bank,&width,&protect,&home,&work,&keys,&perm,&used0);
 for(I step=1;step<V;step*=2){RUN(ncc_e2_merge,V,&V,&step,&keys,&perm,&tmp,&ptmp);I*q=keys;keys=tmp;tmp=q;q=perm;perm=ptmp;ptmp=q;}
 RUN(ncc_bo_global_sorted,V,&V,&O,&F,&perm,&owner,&begin,&end,&bank,&stop);
 const I regs[]={3,6,7,12,13,14,15,22,23,24,25,26,27,28,29,30,31};for(int k=0;k<17;k++){I reg=regs[k];if(!win&&(reg==6||reg==7||reg>=16))continue;for(int hot=1;hot>=0;hot--){RUN(ncc_bo_global_occ,V,&V,&reg,&perm,&work,&stop,&occ);rc=scan(t,V,1,occ,prefix,scratch);if(rc)goto done;RUN(ncc_bo_global_eligible,V,&V,&O,&F,&reg,&hot,&win,&perm,&keys,&stop,&owner,&begin,&end,&bank,&width,&protect,&uses,&used0,&work,&prefix,&net,&eligible);rc=scan(t,V,2,eligible,suffix,scratch);if(rc)goto done;RUN(ncc_bo_global_suffix,V,&V,&eligible,&suffix,&chosen);rc=scan(t,V,1,chosen,prefix,scratch);if(rc)goto done;RUN(ncc_bo_global_commit,V,&V,&reg,&perm,&keys,&eligible,&suffix,&prefix,&work);}}
 RUN(ncc_bo_global_check,V,&V,&O,&F,&win,&owner,&begin,&end,&bank,&width,&protect,&home,&work,&bad);
 RUN(ncc_bo_global_cost,V,&V,&F,&win,&owner,&bank,&uses,&home,&work,&cost0,&cost1,&used1);
 RUN(ncc_bo_global_finish,V,&V,&F,&O,&win,&owner,&begin,&end,&bank,&work,&used0,&used1,&cost0,&cost1,&bad,&home);
 done:{int x=t->sync(t->user);if(!rc)rc=x;while(n){x=t->release(t->user,own[--n]);if(!rc)rc=x;}}return rc;
}
int e17bo_global_refine(const E2Runtime*t,I V,I O,I F,const I*owner,const I*begin,const I*end,const I*bank,const I*width,const I*uses,const I*protect,const float*net,I*home){return e17bo_global_refine_target(t,V,O,F,0,owner,begin,end,bank,width,uses,protect,net,home);}
int e17bo_global_live_target(const E2Runtime*t,const E2SSA*s,E2Result*r,const float*net,int win){if(s->B!=1)return 1;I C=s->C,V=r->V,O=r->O,F=r->F,P=s->P;void*own[3];int n=0,rc=0;I *uses=0,*protect=0,*reserved=0;AL(uses,V);AL(protect,V);AL(reserved,F);FILL(reserved,F);
 RUN(ncc_bo_global_use_init,V,&C,&V,&s->counts,&s->rows,&r->owner,&uses,&protect);
 RUN(ncc_bo_global_uses,O>P?O:P,&C,&V,&O,&F,&P,&win,&s->counts,&s->rows,&s->args,&s->phi,&r->headers,&r->operands,&r->count,&s->producer,&r->mir_status,&r->ra_status,&uses,&protect,&reserved);
 RUN(ncc_bo_global_protect,V,&V,&F,&r->owner,&reserved,&s->producer,&r->mir_status,&r->ra_status,&protect);
 if(!t->sync(t->user)){global_capture_vec(t,"uses.i64",uses,V);global_capture_vec(t,"protect.i64",protect,V);global_capture_vec(t,"home_input.i64",r->home,V);}
 rc=e17bo_global_refine_target(t,V,O,F,win,r->owner,r->begin,r->end,r->bank,r->width,uses,protect,net,r->home);
 if(!rc&&!t->sync(t->user))global_capture_vec(t,"home_output.i64",r->home,V);
 done:{int x=t->sync(t->user);if(!rc)rc=x;while(n){x=t->release(t->user,own[--n]);if(!rc)rc=x;}}return rc;
}

int e17bo_global_live(const E2Runtime*t,const E2SSA*s,E2Result*r,const float*net){return e17bo_global_live_target(t,s,r,net,0);}
