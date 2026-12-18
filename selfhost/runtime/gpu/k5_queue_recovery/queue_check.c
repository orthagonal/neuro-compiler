/* Standalone physical-device qualification of conditional graph traversal.
 * Inputs and final results are explicit test boundaries, not production CPU
 * reads of a compiler queue. The recorded copy exercises scratch reuse. */
#include "compiler/middleend/integrated_pipeline/runtime.h"
#include <stdio.h>
#include <string.h>
typedef E2I I;
typedef struct { I capacity,tile; I *cursor,*stats,*visits;} Probe;
static int body(const E2Runtime*rt,void*user){Probe*p=user;void*tmp=0;int rc=rt->alloc(rt->user,&tmp,sizeof(I));if(!rc)rc=rt->copy(rt->user,tmp,p->cursor,sizeof(I));if(!rc){void*a[]={&p->capacity,&p->tile,&tmp,&p->stats,&p->visits};rc=rt->launch(rt->user,"ncc_k5_queue_probe",(unsigned)p->tile,1,a);}if(tmp){int e=rt->release(rt->user,tmp);if(!rc)rc=e;}return rc;}
int main(void){enum{CAP=37};const char*modules[]={"assets/ptx_cubin/native_k5_recovery/ptx/extract.ptx"};E16Cuda*c=0;int rc=e16_cuda_open(&c,modules,1,NULL,0);if(rc){fprintf(stderr,"queue test CUDA open %d\n",rc);return 1;}const E2Runtime*rt=e16_cuda_runtime(c);Probe p={CAP,4,0,0,0};
 void*dev[3]={0};size_t sizes[]={8,8,8*(CAP+1)};for(int j=0;j<3&&!rc;j++)rc=rt->alloc(rt->user,&dev[j],sizes[j]);p.cursor=dev[0];p.stats=dev[1];p.visits=dev[2];
 const I counts[]={0,1,3,4,5,16,17,20,CAP,-1,CAP+1};
 for(size_t j=0;j<sizeof(counts)/sizeof(*counts)&&!rc;j++){I n=counts[j],v[CAP+1]={0},cursor=-1,expect=(n>=0&&n<=CAP)?n:0;rc=e16_cuda_upload(c,p.stats,&n,8);if(!rc)rc=e16_cuda_upload(c,p.visits,v,sizeof v);if(!rc)rc=e16_cuda_queue_loop(rt,p.cursor,p.stats,CAP,p.tile,body,&p);if(!rc)rc=e16_cuda_download(c,v,p.visits,sizeof v);if(!rc)rc=e16_cuda_download(c,&cursor,p.cursor,8);if(rc)break;I tiles=(expect+p.tile-1)/p.tile;if(v[CAP]!=tiles||cursor!=tiles*p.tile)rc=1;for(I k=0;k<CAP;k++)if(v[k]!=(k<expect))rc=1;printf("count=%lld tiles=%lld expected=%lld visited_once=%s cursor=%lld\n",n,v[CAP],tiles,rc?"FAIL":"PASS",cursor);}
 for(int j=0;j<3;j++)if(dev[j]){int e=rt->release(rt->user,dev[j]);if(!rc)rc=e;}int e=e16_cuda_close(c);if(!rc)rc=e;printf("K5 GPU queue check: %s\n",rc?"FAIL":"PASS");return rc?1:0;}
