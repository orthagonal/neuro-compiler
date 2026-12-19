/* Host-only orchestration test. No CUDA execution is simulated. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef long long I;
typedef struct {int unused;} E2Runtime;
typedef struct {int unused;} E2SSA;
typedef struct {int error;} E2Result;
typedef struct {void *address,*g3c;} Recovery;
typedef struct {Recovery *recovery;} BackendOptimizationAssets;
typedef struct {const I *region_guard; int identity_guard;} LiveSchedulingAssets;
static char events[16];
static int n,fail;
static const I *seen;
static int rewrite_address_modes(const E2Runtime*t,const E2SSA*s,E2Result*r,const void*a,const I*g){
 (void)t;(void)s;(void)r;(void)a;events[n++]='A';seen=g;return fail==1?5:0;
}
static int rewrite_instruction_selection(const E2Runtime*t,const E2SSA*s,E2Result*r,const void*a,const I*g){
 (void)t;(void)s;(void)r;(void)a;events[n++]='I';seen=g;return fail==2?6:0;
}
static void capture_mir_stage(const E2Runtime*t,const char*tag,const void*h,const void*o,const I*c,I cap){
 (void)t;(void)h;(void)o;(void)c;(void)cap;
 events[n++]=!strcmp(tag,"post_g4b16c")?'a':'i';
}
#define NCC_R20_INLINE 1
#include "compiler/middleend/adapters_r9/pipeline_stages/isel_phase_bank.inc"
static void reset(int f){memset(events,0,sizeof events);n=0;fail=f;seen=NULL;}
int main(void){
 E2Runtime rt={0};E2SSA s={0};E2Result r={0};int token=1;I guard=1;
 Recovery rec={&token,&token};BackendOptimizationAssets a={&rec};
 LiveSchedulingAssets sched={&guard,1};
 reset(0);run_isel_phase_bank(&rt,&s,&r,&a,1,NULL,NULL,NULL,NULL,1);
 assert(!strcmp(events,"AaIi") && !r.error && !seen);
 reset(0);run_isel_phase_bank(&rt,&s,&r,&a,0,&sched,NULL,NULL,NULL,1);
 assert(!strcmp(events,"AaIi") && seen==&guard);
 reset(0);sched.identity_guard=0;run_isel_phase_bank(&rt,&s,&r,&a,0,&sched,NULL,NULL,NULL,1);
 assert(!strcmp(events,"ai"));
 reset(1);run_isel_phase_bank(&rt,&s,&r,&a,1,NULL,NULL,NULL,NULL,1);
 assert(!strcmp(events,"Aai") && r.error==5);
 reset(2);r.error=0;run_isel_phase_bank(&rt,&s,&r,&a,1,NULL,NULL,NULL,NULL,1);
 assert(!strcmp(events,"AaIi") && r.error==6);
 reset(0);r.error=0;rec.address=NULL;run_isel_phase_bank(&rt,&s,&r,&a,1,NULL,NULL,NULL,NULL,1);
 assert(!strcmp(events,"aIi"));
 puts("PASS: ISEL phase orchestration");return 0;
}
