#include "dependencies.h"
#include <stdint.h>
#include <limits.h>
#define RUN(k,n,...) do{void*argv[]={__VA_ARGS__};int rc=r->launch(r->user,k,(unsigned)(n),1,argv);if(rc)return rc;}while(0)
int e17as_pack(const E2Runtime*r,E2I N,E2I D,E2I sentinel,const E2I*events,const E2I*dest,const unsigned char*valid,DependencyPackingWorkspace*w,E2I*src,E2I*dst,const E2I**count){
 if(!count)return 1;
 *count=NULL;
 if(!r||!r->launch||!w||N<1||N>UINT_MAX-128u||D<0||D>UINT_MAX-127u||(unsigned long long)N>SIZE_MAX/(33u*8u)||(unsigned long long)D>SIZE_MAX/8u)return 1;
 const void*p[]={events,dest,valid,w->masks,w->counts,w->scratch,w->prefix,w->status,src,dst};size_t n=(size_t)N,d=(size_t)D;size_t bytes[]={n*8,n*33*8,n*33,n*8,n*8,n*8,(n+1)*8,4,d*8,d*8};
 for(unsigned i=0;i<10;i++){if(!bytes[i])continue;uintptr_t a=(uintptr_t)p[i];if(!a||a%(i==2?1:i==7?4:8)||bytes[i]-1>UINTPTR_MAX-a)return 1;if(i>=3)for(unsigned j=0;j<i;j++)if(bytes[j]){uintptr_t b=(uintptr_t)p[j];if(a<=b?b-a<bytes[i]:a-b<bytes[j])return 1;}}
 E2I one=1;unsigned zero=0;RUN("ncc_e2_fill_u",1,&one,&zero,&w->status);
 RUN("ncc_e17as_masks",N,&N,&valid,&w->masks,&w->counts,&w->status);
 E2I *a=w->counts,*b=w->scratch;int mode=0;for(E2I step=1;step<N;step*=2){RUN("ncc_e2_scan",N,&N,&step,&mode,&a,&b);E2I*t=a;a=b;b=t;}
 RUN("ncc_e2_exclusive",N+1,&N,&a,&w->prefix);
 if(D){RUN("ncc_e17as_pack",D,&N,&D,&sentinel,&events,&dest,&w->masks,&w->prefix,&src,&dst,&w->status);}
 *count=w->prefix+N;return 0;
}
