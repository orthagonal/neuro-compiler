#include "batch.h"
#include "compiler/middleend/integrated_pipeline/runtime.h"
#include <stdlib.h>
#include <stdint.h>
struct E17AVBatch {
 const E2Runtime *rt;
 size_t count, ready;
 int leased;
 E17AUSource **sources;
 DeviceBatchArena *arena;
};
int e17av_batch_release(E17AVBatch *b){
 if(!b)return 0;
 /* Complete arena copies before destroying the destination or sources. */
 int rc=b->rt->sync(b->rt->user),r=destroy_resident_batch_arena(b->arena);
 if(!rc)rc=r;
 while(b->ready){r=e17au_source_release(b->sources[--b->ready]);if(!rc)rc=r;}
 if(b->leased)e16_batch_end(b->rt,rc!=0);
 free(b->sources);free(b);return rc;
}
int e17av_compile_prepared_batch(const E2Runtime *rt,uintptr_t dev,uintptr_t stream,
 const FrontendInput *inputs,const CompilationCapacity *caps,size_t count,const E2I *power,
 int rr,int ur,int lr,int packed,PlannedSourceCompilation *prepared,E17AVBatch **out){
 if(!out)return 1;
 *out=NULL;
 if(!rt||!rt->alloc||!rt->release||!rt->copy||!rt->launch||!rt->sync||
    !inputs||!caps||!power||!count||(packed!=0&&packed!=1)||
    count>SIZE_MAX/sizeof(ResidentTensorPacket)||count>SIZE_MAX/sizeof(E17AUSource*)||count>SIZE_MAX/sizeof(E2Runtime*))return 1;
 for(size_t j=0;j<count;j++)if(inputs[j].B!=1||inputs[j].T<1||inputs[j].T>4000000||inputs[j].N<1)return 1;
 E17AVBatch *b=calloc(1,sizeof(*b));if(!b)return 2;
 b->rt=rt;b->count=count;
 b->sources=calloc(count,sizeof(*b->sources));
 ResidentTensorPacket *packets=calloc(count,sizeof(*packets));
 const E2Runtime**lanes=calloc(count,sizeof(*lanes));
 if(!b->sources||!packets||!lanes){free(lanes);free(packets);free(b->sources);free(b);return 2;}
 int rc=0;
 if(prepared){for(size_t j=0;j<count;j++)lanes[j]=rt;}else{rc=e16_batch_begin(rt,count,lanes);if(rc)goto fail;b->leased=1;}
 for(size_t j=0;j<count;j++){
  rc=e17au_compile_prepared_source_resident(lanes[j],dev,inputs+j,caps+j,power,rr,ur,lr,packed,prepared?prepared+j:NULL,b->sources+j);
  if(rc)goto fail;
  b->ready++;
  const ResidentTensorPacket *p=e17au_source_packet(b->sources[j]);
  if(!p){rc=1;goto fail;}
  packets[j]=*p;
 }
 /* Fence each producer before the destination stream consumes its tensors. */
 if(b->leased){rc=e16_batch_wait(rt);if(rc)goto fail;}
 rc=create_resident_batch_arena(rt,stream,packets,count,count,&b->arena);if(rc)goto fail;
 const ResidentTensorPacket *view=NULL;
 rc=load_resident_batch_arena(b->arena,stream,packets,count,&view);if(rc)goto fail;
 free(lanes);free(packets);*out=b;return 0;
 fail:free(lanes);free(packets);e17av_batch_release(b);return rc;
}
int e17av_compile_batch(const E2Runtime *rt,uintptr_t dev,uintptr_t stream,
 const FrontendInput *inputs,const CompilationCapacity *caps,size_t count,const E2I *power,
 int rr,int ur,int lr,int packed,E17AVBatch **out){return e17av_compile_prepared_batch(rt,dev,stream,inputs,caps,count,power,rr,ur,lr,packed,NULL,out);}
const ResidentTensorPacket*e17av_batch_packet(const E17AVBatch *b){return b?resident_batch_arena_view(b->arena):NULL;}
size_t e17av_batch_count(const E17AVBatch *b){return b?b->count:0;}
size_t e17av_batch_bytes(const E17AVBatch *b){return b?resident_batch_arena_bytes(b->arena):0;}

const E17AUSource*e17av_batch_source(const E17AVBatch*b,size_t j){return b&&j<b->ready?b->sources[j]:NULL;}
const E2Runtime*e17av_batch_runtime(const E17AVBatch*b){return b?b->rt:NULL;}
