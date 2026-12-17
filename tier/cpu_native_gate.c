/* Offline only: compare updated planner against immutable previous CUDA-gate expectations. */
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define GFN static
#include "body.h"
#include "pack.h"
#include "parallel.h"
#include "parallel_cpu.h"
typedef struct {E2I counts[8],rows[R20G_N*7],args[R20G_N*32],targets[R20G_N*2],mem[R20G_N],call[R20G_N],order[R20G_E],edges[R20G_G*2],blocks[R20G_K*4],phi[R20G_P*3];unsigned char live[R20G_N];unsigned producer;} Unit;
_Static_assert(sizeof(Unit)==3088456,"native case ABI mismatch");
static E2SSA view(Unit *u){E2SSA s={1,R20G_N,R20G_E,R20G_K,47,R20G_G,R20G_P,0,u->counts,u->rows,u->args,u->targets,u->mem,u->call,u->order,u->edges,u->blocks,u->phi,u->live,&u->producer};return s;}
int main(int argc,char **argv){if(argc!=2)return 1;FILE *f=fopen(argv[1],"rb");E2I hdr[4];assert(f&&fread(hdr,sizeof hdr,1,f)==1&&hdr[0]==0x5232304833LL&&hdr[1]==sizeof(Unit)&&hdr[2]==2&&hdr[3]==42);static Unit src,copy,want,got;static R20GPlan q;int yes=0,no=0;for(int stage=0;stage<2;stage++){E2I count;assert(fread(&count,8,1,f)==1&&count==(stage==0?23:19)&&fread(&src,sizeof src,1,f)==1);memcpy(&copy,&src,sizeof src);for(int i=0;i<count;i++){E2I meta[3];assert(fread(meta,sizeof meta,1,f)==1&&fread(&want,sizeof want,1,f)==1);memset(&got,0xa5,sizeof got);parallel_plan(view(&src),view(&got),meta[0],(int)meta[1],&q);for(GI j=0;j<R20G_P;j++)gwrite(view(&src),view(&got),&q,j);assert(q.ok==meta[2]&&!memcmp(&got,&want,sizeof got)&&!memcmp(&src,&copy,sizeof src));if(q.ok)yes++;else no++;printf("stage %d site %lld %s exact parity\n",stage,meta[0],q.ok?"accepted":"rejected");}}assert(fgetc(f)==EOF&&yes==40&&no==2);fclose(f);printf("PASS: %d accepted and %d rejected; all source tensors unchanged\n",yes,no);return 0;}
