#include "runtime.h"
typedef E2I I;
static int valid(const E2Runtime*t,I B,const E17BTBank*a){return t&&t->alloc&&t->release&&t->launch&&t->sync&&a&&B>0&&B<=256&&a->K==750&&a->L>0&&a->L<=1024&&a->M>0&&a->M<=1024&&a->R>0&&a->R<=64;}
int e17bt_bind(const E2Runtime*t,I B,const E17BTBank*a,const I*q,const I*match,const I*choice,I*out,I*n){if(!valid(t,B,a)||!q||!match||!choice||!out||!n)return 1;I K=a->K,L=a->L,M=a->M,R=a->R;void*v[]={&B,&K,&L,&M,&R,(void*)&q,(void*)&match,(void*)&choice,(void*)&a->first,(void*)&a->target,(void*)&a->target_roles,(void*)&a->outlength,&out,&n};return t->launch(t->user,"ncc_bt_bind",(unsigned)M,(unsigned)B,v);}
int e17bt_propose(const E2Runtime*t,I B,const E17BTBank*a,const I*q,const I*kind,const I*n,const float*features,I*match,float*locator,float*logits,I*choice){if(!valid(t,B,a)||!q||!kind||!n||!features||!match||!locator||!logits||!choice)return 1;I K=a->K,L=a->L,R=a->R,N=256,one=1,H0=192,H1=384;float*x=0,*y=0;int rc=t->alloc(t->user,(void**)&x,(size_t)B*H1*4);if(rc||!x)return rc?rc:1;rc=t->alloc(t->user,(void**)&y,(size_t)B*H1*4);if(rc||!y){t->release(t->user,x);return rc?rc:1;}
#define RUN(name,N,B,...) do{void*v[]={__VA_ARGS__};if(!rc)rc=t->launch(t->user,#name,(unsigned)(N),(unsigned)(B),v);}while(0)
 RUN(ncc_bt_match,K,B,&B,&K,&L,&R,(void*)&q,(void*)&kind,(void*)&n,(void*)&a->pattern,(void*)&a->roles,(void*)&a->types,(void*)&a->first,(void*)&a->length,&match);
 RUN(ncc_e8_dense,H0,B,&B,&N,&H0,(void*)&features,(void*)&a->locator_w0,(void*)&a->locator_b0,&x);RUN(ncc_e8_gelu,H0,B,&B,&H0,&x,&y);RUN(ncc_e8_dense,1,B,&B,&H0,&one,&y,(void*)&a->locator_w1,(void*)&a->locator_b1,&locator);
 RUN(ncc_e8_dense,H1,B,&B,&N,&H1,(void*)&features,(void*)&a->selector_w0,(void*)&a->selector_b0,&x);RUN(ncc_e8_gelu,H1,B,&B,&H1,&x,&y);RUN(ncc_e8_dense,K,B,&B,&H1,&K,&y,(void*)&a->selector_w1,(void*)&a->selector_b1,&logits);
 RUN(ncc_bt_select,B,1,&B,&K,&locator,&logits,&match,&choice);int e=t->sync(t->user);if(!rc)rc=e;e=t->release(t->user,y);if(!rc)rc=e;e=t->release(t->user,x);if(!rc)rc=e;return rc;
#undef RUN
}
