/* Offline scheduling emulation, not production execution. */
#include <string.h>
#include "scan_pack.h"
static void parallel_plan(E2SSA s,E2SSA d,GI site,int approval,R20GPlan *q){
 static R20GPlan p;static GParallel w;memset(&p,0xa5,sizeof p);memset(&w,0xa5,sizeof w);memset(q,0xa5,sizeof *q);q->ok=0;
 gpar_init(s,d,site,approval,&p,&w);if(!w.valid)return;
 for(int i=0;i<R20G_P;i++)gidx_init(s,&w,i);for(int i=R20G_P-1;i>=0;i--)gidx_order(s,&w,i);for(int i=0;i<R20G_P;i++)gidx_blocks(s,&w,(i*613)%R20G_P);
 for(int i=0;i<R20G_P;i++)gpar_rows(s,&p,&w,(i*613)%R20G_P);for(int i=0;i<R20G_P;i++)gpar_summary(s,&p,&w,i);for(int step=1;step<R20G_P;step*=2)for(int i=0;i<R20G_P/(2*step);i++)gpar_tree(&w,step,i);gpar_reduce(s,d,&p,&w);if(!w.valid)return;
 for(int i=R20G_P-1;i>=0;i--)gidx_edges(s,&w,i);
 for(int b=s.counts[2]-1;b>=0;b--)gpar_blocks(s,&p,&w,b);
 for(int i=R20G_P-1;i>=0;i--)gidx_memphi(s,&p,&w,i);
 for(int pass=0;pass<R20G_K;pass++)for(int b=s.counts[2]-1;b>=0;b--)gpar_mem(s,&p,&w,pass,b);
 for(int b=0;b<s.counts[2];b++)gpar_memory_verify(s,&p,&w,R20G_K,b);for(int i=0;i<R20G_P;i++)gpar_err_summary(&w,s.counts[2],i);for(int step=1;step<R20G_P;step*=2)for(int i=0;i<R20G_P/(2*step);i++)gpar_tree(&w,step,i);gpar_ready(s,&p,&w);if(!p.ok)return;
 gpinit(&p,q);for(int i=0;i<R20G_P;i++)gs_init(s,&p,&w,i);for(int step=1;step<R20G_P;step*=2)for(int i=0;i<R20G_P/(2*step);i++)gs_up(&p,&w,step,i);gs_zero(&p,&w);for(int step=R20G_P/2;step>0;step/=2)for(int i=0;i<R20G_P/(2*step);i++)gs_down(&p,&w,step,i);for(int i=R20G_P-1;i>=0;i--)gs_map(s,&p,q,&w,i);gpar_fix(s,&p,q,&w);if(!w.valid)return;
 for(int i=0;i<R20G_P;i++)gpar_final_check(s,q,&w,i);for(int i=0;i<R20G_P;i++)gpar_err_summary(&w,R20G_P,i);for(int step=1;step<R20G_P;step*=2)for(int i=0;i<R20G_P/(2*step);i++)gpar_tree(&w,step,i);gpar_tuple_gate(q,&w);if(!w.valid)return;
 for(int i=0;i<R20G_P;i++)gs_tuples(s,&p,q,&w,(i*613)%R20G_P);gpar_commit(q,&w);
}
