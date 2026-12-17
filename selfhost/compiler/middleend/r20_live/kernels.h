/* Shared CUDA/CPU qualification body. CPU compilation only in qualification. */
#include "inline.h"
#include "b3/ops.h"
#ifndef R20_FN
#error Define R20_FN and R20_BANK for target
#endif
typedef E2I I;
typedef unsigned char B;
typedef struct {I op,a,b,ac,bc;} R20Node;
typedef struct {I id,type,arity,n;R20Node node[16];} R20Recipe;
R20_BANK const R20Recipe r20_bank[]={
#include "bank.inc"
};
/* Phase IDs are not selector slots or R15 local executor IDs. */
R20_FN const R20Recipe *r20_recipe_by_phase_id(I id){
 for(I j=0;j<(I)(sizeof(r20_bank)/sizeof(r20_bank[0]));j++)if(r20_bank[j].id==id)return r20_bank+j;
 return 0;
}
R20_FN int r20_has(const I *a,I n,I x){for(I i=0;i<n;i++)if(a[i]==x)return 1;return 0;}
R20_FN int r20_ref(I x,I n){return x>=0&&x<n;}
R20_FN int r20_const_eq(I a,I b,I t){return t==7?(unsigned)a==(unsigned)b:a==b;}
typedef struct {I op,type,val,a,b;} R20NativeNode;
typedef struct {I id,type,arity,n;R20NativeNode node[17];} R20NativeRecipe;
R20_BANK const R20NativeRecipe r20_native_bank[]={
#include "native_bank.inc"
};
/* Native-source variants are extracted verbatim and SMT-checked offline.
 * Compare full live body in execution order, with no function-name heuristic. */
R20_FN int r20_native_match(const R20NativeRecipe *q,const I *r,const I *a,const I *m,const I *f,const I *t,const I *o,const B *live,I n,I nl,I ne,I callee,I body,I site,R20IPlan *p){
 I par[2]={-1,-1},node[17],nr=0,ret=-1,seen=0;
 for(I j=0;j<ne;j++){I v=o[j];if(!live[v]||r[7*v+3]!=callee)continue;
  if(ret>=0||r[7*v+2]!=body||m[v]!=-1||f[v]!=-1||t[2*v]!=-1||t[2*v+1]!=-1)return 0;
  seen++;I op=r[7*v],ty=r[7*v+1];
  if(op==OP_arg){I k=r[7*v+5];if(nr||!r20_ref(k,q->arity)||par[k]>=0||ty!=q->type)return 0;par[k]=v;for(I l=0;l<32;l++)if(a[32*v+l]!=-1)return 0;continue;}
  if(op==OP_ret){if(nr!=q->n||a[32*v]!=node[nr-1])return 0;for(I l=1;l<32;l++)if(a[32*v+l]!=-1)return 0;ret=v;continue;}
  if(nr>=q->n)return 0;const R20NativeNode *z=q->node+nr;if(op!=z->op||ty!=z->type||(op==OP_const&&!r20_const_eq(r[7*v+5],z->val,ty==6?7:ty)))return 0;
  for(I k=0;k<32;k++){I ref=k==0?z->a:k==1?z->b:-99,expected=-1,dest=-1;if(ref!=-99){if(ref<0){if(!r20_ref(-1-ref,q->arity)||par[-1-ref]<0)return 0;expected=par[-1-ref];dest=a[32*site-1-ref];}else{if(ref>=nr)return 0;expected=node[ref];dest=n+ref;}}if(a[32*v+k]!=expected)return 0;if(k<2)p->a[nr][k]=dest;}
  node[nr]=v;p->src[nr]=v;nr++;
 }
 if(ret<0||nr!=q->n)return 0;for(I k=0;k<q->arity;k++)if(par[k]<0)return 0;
 for(I i=0;i<n;i++)if(live[i]&&r[7*i+3]==callee){if(i<nl)return 0;seen--;}
 if(seen)return 0;p->n=nr-1;p->ret=ret;return 1;
}
/* Reject unless exact ordered operand graph, complete live single-block body,
 * and external linkage/ABI certificate. No edits are made by this kernel. */
R20_FN void r20_plan_checked(E2SSA s,const I *proposal,const B *binding,const B *dom,R20IPlan *out,I batch){
 R20IPlan *p=out+batch;p->call=-1;p->n=0;p->pos=-1;p->ret=-1;
 const I *c=s.counts+8*batch,*r=s.rows+7*s.C*batch,*a=s.args+32*s.C*batch,*m=s.mem+s.C*batch,*f=s.call+s.C*batch,*o=s.order+s.E*batch,*t=s.targets+2*s.C*batch,*bl=s.blocks+4*s.K*batch;
 const B *live=s.live+s.C*batch;I n=c[0],nl=c[1],ne=c[3],site=proposal[2*batch],id=proposal[2*batch+1];
 if(s.producer[batch]||n<1||n>s.C||nl<0||nl>n||ne!=n-nl||ne>s.E||c[2]<1||c[2]>s.K||c[7]<1||c[7]>s.F||c[4]<0||c[4]>s.P||!r20_ref(site,n)||site<nl||!live[site]||r[7*site]!=OP_call||t[2*site]!=-1||t[2*site+1]!=-1)return;
 const R20Recipe *q=r20_recipe_by_phase_id(id);if(!q||r[7*site+1]!=q->type)return;
 I callee=f[site],caller=r[7*site+3],cb=r[7*site+2],body=-1;
 if(!r20_ref(callee,c[7])||!r20_ref(caller,c[7])||callee==caller||!r20_ref(cb,c[2])||bl[4*cb]!=caller||binding[batch*s.F+callee]!=1)return;
 for(I i=0;i<c[2];i++)if(bl[4*i]==callee){if(body!=-1)return;body=i;}if(body<0)return;
 I incoming=m[site];p->incoming_mem=incoming;
 if(incoming!=-1){if(!r20_ref(incoming,n)||incoming==site||!live[incoming]||r[7*incoming+3]!=caller)return;I op=r[7*incoming];if(!(op==OP_mem_start||(op==OP_phi&&r[7*incoming+1]==1)||op==OP_call||op==OP_icall||op==OP_extcall||op==OP_load||op==OP_store||op==OP_vload||op==OP_vstore||op==OP_atomic_load||op==OP_atomic_store||op==OP_atomic_rmw||op==OP_atomic_cmpxchg||op==OP_atomic_fence||op==OP_abi_load||op==OP_abi_store))return;}
 I pos=-1,ret=-1,params[2]={-1,-1},actual[16],seen[17],ns=0,clone[17],nc=0;
 for(I i=0;i<16;i++)actual[i]=-1;
 /* Validate all order entries used by this transaction; upstream guarantees permutation. */
 for(I j=0;j<ne;j++){I v=o[j];if(v<nl||v>=n)return;if(v==site){if(pos!=-1)return;pos=j;}}
 if(pos<0)return;
 for(I j=0;j<32;j++){I v=a[32*site+j];if(j>=q->arity){if(v!=-1)return;continue;}if(!r20_ref(v,n)||!live[v]||r[7*v+1]!=q->type||r[7*v+3]!=caller||r[7*v]==OP_undef)return;if(r[7*v+2]!=cb){if(!dom||dom[3*batch+j]!=1)return;}else{int before=v<nl&&r[7*v]==OP_phi;for(I k=0;k<pos;k++)if(o[k]==v)before=1;if(!before)return;}}
 /* Incoming memory token must itself dominate the call before bypass. */
 if(dom&&incoming>=0){if(r[7*incoming+2]!=cb){if(dom[3*batch+2]!=1)return;}else{int before=incoming<nl&&r[7*incoming]==OP_phi;for(I k=0;k<pos;k++)if(o[k]==incoming)before=1;if(!before)return;}}
 /* B3 calls can also serve as memory-order tokens. Bypass only that
  * use, preserving scalar consumers at the same value ID. */
 for(I i=0;i<n;i++)if(live[i]&&m[i]==site&&(incoming<0||r[7*i+3]!=caller))return;
 for(I j=0;j<c[4];j++){const I *ph=s.phi+(batch*s.P+j)*3;if(!r20_ref(ph[0],n)||ph[0]==site)return;if(ph[2]==site&&r[7*ph[0]+1]==1&&(incoming<0||r[7*ph[0]+3]!=caller))return;}
 for(I k=0;k<(I)(sizeof(r20_native_bank)/sizeof(r20_native_bank[0]));k++){const R20NativeRecipe *v=r20_native_bank+k;if(v->id==id&&r20_native_match(v,r,a,m,f,t,o,live,n,nl,ne,callee,body,site,p)){p->pos=pos;p->call=site;return;}}
 /* Inventory the entire live callee, ignoring no side effects. */
 for(I i=0;i<n;i++)if(live[i]&&r[7*i+3]==callee){I op=r[7*i],ty=r[7*i+1];if(i<nl||r[7*i+2]!=body||m[i]!=-1||f[i]!=-1||t[2*i]!=-1||t[2*i+1]!=-1)return;
   if(op==OP_arg){I k=r[7*i+5];if(!r20_ref(k,q->arity)||params[k]!=-1||ty!=q->type)return;params[k]=i;for(I j=0;j<32;j++)if(a[32*i+j]!=-1)return;}
   else if(op==OP_ret){if(ret!=-1)return;ret=i;for(I j=1;j<32;j++)if(a[32*i+j]!=-1)return;}
   else {if(ns>=17)return;seen[ns++]=i;if(op==OP_const){if(ty!=q->type&&ty!=6&&ty!=7)return;for(I j=0;j<32;j++)if(a[32*i+j]!=-1)return;}
    else {if(ty!=q->type||!(op==OP_add||op==OP_sub||op==OP_mul||op==OP_and||op==OP_or||op==OP_xor||op==OP_shl||op==OP_lshr))return;for(I j=2;j<32;j++)if(a[32*i+j]!=-1)return;}}
 }
 if(ret<0)return;for(I j=0;j<q->arity;j++)if(params[j]<0)return;
 actual[q->n-1]=a[32*ret];I used[17],nu=0;
 for(I j=q->n;j-->0;){I v=actual[j];const R20Node *z=q->node+j;if(!r20_has(seen,ns,v)||r[7*v]!=z->op||r[7*v+1]!=q->type)return;if(!r20_has(used,nu,v)){if(nu>=17)return;used[nu++]=v;}
   for(I k=0;k<2;k++){I x=a[32*v+k],ref=k?z->b:z->a,val=k?z->bc:z->ac;if(!r20_ref(x,n)||!live[x]||r[7*x+3]!=callee)return;
    if(ref==-3){I ty=r[7*x+1];int shift=k==1&&(z->op==OP_shl||z->op==OP_lshr);if(r[7*x]!=OP_const||(!shift&&ty!=q->type)||(shift&&ty!=q->type&&ty!=6&&ty!=7)||!r20_const_eq(r[7*x+5],val,shift?7:q->type))return;if(!r20_has(used,nu,x)){if(nu>=17)return;used[nu++]=x;}}
    else if(ref<0){if(x!=params[-1-ref])return;}
    else {if(ref>=j||(actual[ref]!=-1&&actual[ref]!=x))return;actual[ref]=x;}
   }
 }
 if(nu!=ns||ns<1||ns>R20I_EXTRA+1)return;
 /* Use native topological order, remap parameter rows to caller operands.
  * All cloned instructions are before the original call position, final value
  * uses the original call row ID. Reject any unexpected schedule/operand. */
 int returned=0;
 for(I j=0;j<ne;j++){I v=o[j];if(!live[v]||r[7*v+3]!=callee)continue;
  if(v==ret){if(returned||nc!=ns)return;returned=1;continue;}
  if(returned)return;if(r[7*v]==OP_arg)continue;
  if(!r20_has(seen,ns,v)||r20_has(clone,nc,v)||nc>=ns)return;clone[nc++]=v;
 }
 if(!returned||nc!=ns||clone[nc-1]!=actual[q->n-1])return;
 for(I j=0;j<nc;j++){I v=clone[j];p->src[j]=v;for(I k=0;k<2;k++){I x=a[32*v+k],y=-1;if(x!=-1){for(I u=0;u<q->arity;u++)if(x==params[u])y=a[32*site+u];for(I u=0;u<j;u++)if(x==clone[u])y=n+u;if(y<0)return;}p->a[j][k]=y;}}
 p->n=nc-1;p->pos=pos;p->ret=ret;p->call=site;
}
/* Legacy qualification-only replay with simulated eligibility. */
#ifdef R20_INLINE_QUALIFICATION
R20_FN void r20_plan(E2SSA s,const I *proposal,const B *binding,R20IPlan *out,I batch){r20_plan_checked(s,proposal,binding,0,out,batch);}
#endif
/* Separate row and order tensor writes, disjoint output buffers. All batch
 * lanes use the same immutable plan. Rejected sites copy the source unchanged. */
R20_FN void r20_write(E2SSA s,E2SSA d,const R20IPlan *plans,I b,I i){
 const R20IPlan *p=plans+b;const I *c=s.counts+8*b;I n=c[0],ne=c[3];int take=p->call>=0;I add=take?p->n:0;
 if(i<8)((I*)d.counts)[8*b+i]=c[i]+(i==0||i==3?add:0);
 if(i==0)((unsigned*)d.producer)[b]=s.producer[b];
 if(i<d.C){I dst=b*d.C+i,src=-1,j=-1;if(i<s.C)src=b*s.C+i;if(take&&(i==p->call||(i>=n&&i<n+add))){j=i==p->call?add:i-n;src=b*s.C+p->src[j];}
  I *r=(I*)d.rows+7*dst,*a=(I*)d.args+32*dst,*t=(I*)d.targets+2*dst;
  for(I k=0;k<7;k++)r[k]=src>=0?s.rows[7*src+k]:-1;
  for(I k=0;k<32;k++)a[k]=src>=0?s.args[32*src+k]:-1;
  for(I k=0;k<2;k++)t[k]=src>=0?s.targets[2*src+k]:-1;
  I oldmem=src>=0?s.mem[src]:-1;((I*)d.mem)[dst]=take&&oldmem==p->call?p->incoming_mem:oldmem;((I*)d.call)[dst]=src>=0?s.call[src]:-1;((B*)d.live)[dst]=src>=0?s.live[src]:0;
  if(j>=0){I old=b*s.C+p->call;r[2]=s.rows[7*old+2];r[3]=s.rows[7*old+3];/* source origin belongs to caller */r[4]=s.rows[7*old+4];for(I k=0;k<32;k++)a[k]=k<2?p->a[j][k]:-1;}
 }
 if(i<d.P){I *ph=(I*)d.phi+(b*d.P+i)*3;const I *old=s.phi+(b*s.P+i)*3;for(I k=0;k<3;k++)ph[k]=old[k];if(take&&i<c[4]&&ph[2]==p->call&&r20_ref(ph[0],n)&&s.rows[(b*s.C+ph[0])*7+1]==1)ph[2]=p->incoming_mem;}
 if(i<d.E){I v=-1;if(i<ne+add&&ne>=0&&ne<=s.E){if(!take||i<p->pos)v=s.order[b*s.E+i];else if(i<p->pos+add)v=n+i-p->pos;else v=s.order[b*s.E+i-add];}((I*)d.order)[b*d.E+i]=v;}
}
