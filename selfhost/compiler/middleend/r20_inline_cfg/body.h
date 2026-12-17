#include "cfg.h"
#include "b3/ops.h"
typedef E2I GI;
#ifndef GFN
#error define GFN
#endif
GFN int gref(GI x,GI n){return x>=0&&x<n;}
GFN int gscalar(GI op){return op==OP_const||op==OP_copy||op==OP_cast||(op>=OP_add&&op<=OP_uge)||op==OP_neg||op==OP_not||op==OP_lnot||op==OP_bool;}
GFN int gmem(GI op,GI ty){return op==OP_mem_start||(op==OP_phi&&ty==1)||op==OP_call||op==OP_icall||op==OP_extcall||op==OP_load||op==OP_store||op==OP_vload||op==OP_vstore||op==OP_atomic_load||op==OP_atomic_store||op==OP_atomic_rmw||op==OP_atomic_cmpxchg||op==OP_atomic_fence||op==OP_abi_load||op==OP_abi_store;}
GFN int geffect(GI op){return op==OP_load||op==OP_store||op==OP_call;}
GFN int gedge(R20GPlan *p,GI a,GI z){if(p->ng>=R20G_G)return 0;p->edges[p->ng][0]=a;p->edges[p->ng++][1]=z;return 1;}
GFN int gphi(R20GPlan *p,GI a,GI b,GI v){if(p->np>=R20G_P)return 0;p->phi[p->np][0]=a;p->phi[p->np][1]=b;p->phi[p->np++][2]=v;return 1;}
GFN GI gblock(const E2SSA s,const R20GPlan *p,GI i){GI b=s.rows[7*i+2];return b==p->split&&p->rank[i]>p->rank[p->site]?p->cont:b;}
GFN GI gval(const R20GPlan *p,GI i){return i<0?-1:(i==p->site?p->retphi:p->old[i]);}
GFN GI gmemory(const E2SSA s,const R20GPlan *p,GI i){return i==p->site?p->memphi:i<0?-1:p->old[i];}
/* Bounded structural transaction. Relies on upstream well-formed SSA,
 * including dominance, opcode typing, and source/ABI eligibility. The
 * synthetic approval input is never wired to production. Serial device
 * planner is intentionally a qualification prototype; writer is parallel. */
GFN void gplan(E2SSA s,E2SSA d,GI site,int approved,R20GPlan *p){
 p->ok=0;if(!approved||s.B!=1||d.B!=1||*s.producer)return;
 const GI *c=s.counts,*r=s.rows,*a=s.args,*m=s.mem,*t=s.targets,*bl=s.blocks;GI n=c[0],nl=c[1],k=c[2],ne=c[3],np=c[4],ng=c[5],nf=c[7];
 if(n<1||n>s.C||n>R20G_N||nl<0||nl>n||ne!=n-nl||ne>s.E||ne>R20G_E||k<1||k>s.K||k>R20G_K||np<0||np>s.P||np>R20G_P||ng<0||ng>s.G||ng>R20G_G||nf<1||nf>s.F||nf>d.F||d.O<s.O||!gref(site,n)||site<nl||!s.live[site]||r[7*site]!=OP_call)return;
 GI caller=r[7*site+3],callee=s.call[site],split=r[7*site+2],ty=r[7*site+1];if(!gref(caller,nf)||!gref(callee,nf)||callee==caller||!gref(split,k)||bl[4*split]!=caller||ty<=1||t[2*site]!=-1||t[2*site+1]!=-1)return;
 p->site=site;p->caller=caller;p->callee=callee;p->split=split;p->cont=k;p->entry=-1;p->np=p->ng=0;p->retphi=p->memphi=-1;
 for(GI i=0;i<n;i++)p->rank[i]=p->clone[i]=-1;
 for(GI i=0;i<ne;i++){GI v=s.order[i];if(v<nl||v>=n||p->rank[v]>=0)return;p->rank[v]=i;}
 GI nk=k+1,entry=-1,retcount=0,ret=-1,phic=0,clones=0,incoming=m[site],arity=0,params=0;
 GI effect=0,start=-1,memin[R20G_K],memout[R20G_K],memph[R20G_K];for(GI b=0;b<k;b++)memin[b]=memout[b]=memph[b]=-1;
 if(incoming>=0&&(!gref(incoming,n)||!s.live[incoming]||r[7*incoming+3]!=caller||!gmem(r[7*incoming],r[7*incoming+1])||incoming==site))return;
 if(incoming< -1)return;
 for(GI j=0;j<32;j++){GI v=a[32*site+j];if(v==-1)continue;if(j!=arity++||!gref(v,n)||!s.live[v]||v==site||r[7*v+3]!=caller)return;}
 for(GI b=0;b<k;b++){p->block[b]=-1;if(!gref(bl[4*b],nf))return;if(bl[4*b]==callee){if(!bl[4*b+3])return;p->block[b]=nk++;if(bl[4*b+2]){if(entry>=0)return;entry=b;}}}
 if(entry<0||nk>d.K||nk>R20G_K)return;p->entry=p->block[entry];
 for(GI i=0;i<n;i++){GI op=r[7*i],b=r[7*i+2],f=r[7*i+3];if(!gref(b,k)||!gref(f,nf)||bl[4*b]!=f)return;
  for(int j=0;j<32;j++){GI v=a[32*i+j];if(v< -1||v>=n||(s.live[i]&&v>=0&&(!s.live[v]||r[7*v+3]!=f)))return;}
  if(m[i]< -1||m[i]>=n||(s.live[i]&&m[i]>=0&&(!s.live[m[i]]||r[7*m[i]+3]!=f)))return;
  for(int j=0;j<2;j++){GI v=t[2*i+j];if(v< -1||v>=k||(v>=0&&bl[4*v]!=f))return;}
  if(!s.live[i]||f!=callee)continue;
  if(i<nl){if(op!=OP_phi||b==entry)return;if(r[7*i+1]==1){if(memph[b]>=0)return;memph[b]=i;effect=1;}phic++;continue;}
  if(op==OP_arg){GI j=r[7*i+5];if(b!=entry||!gref(j,arity)||(params&(1LL<<j))||r[7*a[32*site+j]+1]!=r[7*i+1])return;params|=1LL<<j;continue;}
  if(op==OP_mem_start){if(b!=entry||incoming<0||start>=0||m[i]!=-1)return;start=i;continue;}
  if(op==OP_ret){GI v=a[32*i];if(!gref(v,n)||!s.live[v]||r[7*v+1]!=ty)return;retcount++;ret=i;}
  else if(op!=OP_br&&op!=OP_cbr&&!gscalar(op)&&!geffect(op))return;
  /* Explicitly restricted effects: ordinary loads/stores and preserved direct
   * calls. The upstream certificate must include ABI/semantic legality. */
  if(geffect(op)){effect=1;if(m[i]<0||!gmem(r[7*m[i]],r[7*m[i]+1]))return;
   if(op==OP_call){GI fn=s.call[i];if(!gref(fn,nf)||fn==callee||fn==caller)return;}
   else if(s.call[i]!=-1||a[32*i]<0||(op==OP_store&&a[32*i+1]<0))return;
  }else if(s.call[i]!=-1||(op!=OP_ret&&m[i]!=-1))return;
  if(op==OP_ret&&m[i]>=0)effect=1;clones++;
 }
 if(params!=((1LL<<arity)-1)||!retcount)return;
 /* Every cloned block has exactly one terminal, with its target edges.
  * Entry must not have predecessors (no entry-PHI synthesis). */
 for(GI b=0;b<k;b++){if(p->block[b]<0&&b!=split)continue;GI last=-1,terms=0;
  for(GI j=0;j<ne;j++){GI i=s.order[j];if(!s.live[i]||r[7*i+2]!=b)continue;last=i;GI op=r[7*i];if(op==OP_br||op==OP_cbr||op==OP_ret||op==OP_unreachable)terms++;}
  if(last<0||terms!=1)return;GI op=r[7*last];if(op!=OP_br&&op!=OP_cbr&&op!=OP_ret)return;
  if(b==split&&p->rank[last]<=p->rank[site])return;
  GI out=0;for(GI e=0;e<ng;e++){GI x=s.edges[2*e],z=s.edges[2*e+1];if(!gref(x,k)||!gref(z,k)||bl[4*x]!=bl[4*z])return;if(z==entry)return;if(x!=b)continue;if(z!=t[2*last]&&(op!=OP_cbr||z!=t[2*last+1]))return;out++;}
  if(out!=(op==OP_br?1:op==OP_cbr?2:0))return;
  if(op==OP_br||op==OP_cbr){for(int j=0;j<(op==OP_br?1:2);j++){GI matches=0;for(GI e=0;e<ng;e++)matches+=s.edges[2*e]==b&&s.edges[2*e+1]==t[2*last+j];if(matches!=1)return;}if(op==OP_cbr&&t[2*last]==t[2*last+1])return;}
 }
 /* B3 returns in captured native SSA have no explicit memory operand.
  * Infer the outgoing token from the ordered effects. Explicit PHIs break
  * loop cycles; eliminated PHIs are allowed only if every predecessor's
  * proven outgoing token is the same. Reject unknown/ambiguous chains. */
 if(effect){if(start<0||incoming<0)return;memin[entry]=start;
  for(GI b=0;b<k;b++)if(p->block[b]>=0&&memph[b]>=0)memin[b]=memph[b];
  for(GI pass=0;pass<k;pass++){GI progress=0;
   for(GI b=0;b<k;b++)if(p->block[b]>=0&&memout[b]<0){GI token=memin[b];
    if(token<0){GI found=0,unknown=0;for(GI e=0;e<ng;e++)if(s.edges[2*e+1]==b){GI x=s.edges[2*e],v=memout[x];if(v<0){unknown=1;continue;}if(found&&v!=token)return;token=v;found=1;}if(!found||unknown)continue;memin[b]=token;}
    for(GI j=0;j<ne;j++){GI i=s.order[j];if(!s.live[i]||r[7*i+2]!=b)continue;GI op=r[7*i];if(geffect(op)){if(m[i]!=token||(b==entry&&p->rank[i]<=p->rank[start]))return;token=i;}else if(op==OP_ret&&m[i]>=0&&m[i]!=token)return;}
    memout[b]=token;progress++;
   }if(!progress)break;
  }
  for(GI b=0;b<k;b++)if(p->block[b]>=0&&memout[b]<0)return;
  for(GI e=0;e<ng;e++){GI x=s.edges[2*e],z=s.edges[2*e+1];if(p->block[x]<0)continue;if(memph[z]<0){if(memin[z]!=memout[x])return;continue;}GI hits=0;
   for(GI j=0;j<np;j++)if(s.phi[3*j]==memph[z]&&s.phi[3*j+1]==x){if(s.phi[3*j+2]!=memout[x])return;hits++;}if(hits!=1)return;
  }
  for(GI j=0;j<np;j++){GI q=s.phi[3*j],x=s.phi[3*j+1];if(!gref(q,nl)||!gref(x,k))return;if(!s.live[q]||r[7*q+3]!=callee||r[7*q+1]!=1)continue;GI z=r[7*q+2],hits=0;
   if(q!=memph[z]||p->block[x]<0||s.phi[3*j+2]!=memout[x])return;for(GI e=0;e<ng;e++)hits+=s.edges[2*e]==x&&s.edges[2*e+1]==z;if(hits!=1)return;
  }
 }else for(GI i=0;i<n;i++)if(s.live[i]&&r[7*i+3]==callee&&m[i]!=-1)return;
 for(GI b=0;b<k;b++)p->outmem[b]=memout[b];
 GI extra=phic+(retcount>1)+(effect&&retcount>1),nn=n+extra+clones;if(nn>d.C||nn>R20G_N||ne+clones>d.E||ne+clones>R20G_E)return;
 p->n=nn;p->nl=nl+extra;p->k=nk;p->ne=ne+clones;
 for(GI i=0;i<n;i++){GI v=i<nl?i:i+extra;p->old[i]=v;p->src[v]=i;p->kind[v]=0;}
 GI at=nl;for(GI i=0;i<nl;i++)if(s.live[i]&&r[7*i+3]==callee){p->clone[i]=at;p->src[at]=i;p->kind[at++]=1;}
 if(retcount>1){p->retphi=at;p->src[at]=site;p->kind[at++]=2;}
 if(effect&&retcount>1){p->memphi=at;p->src[at]=site;p->kind[at++]=3;}
 at=n+extra;for(GI j=0;j<ne;j++){GI i=s.order[j];if(!s.live[i]||r[7*i+3]!=callee)continue;GI op=r[7*i];if(op==OP_arg)p->clone[i]=p->old[a[32*site+r[7*i+5]]];else if(op==OP_mem_start)p->clone[i]=p->old[incoming];else{p->clone[i]=at;p->src[at]=i;p->kind[at++]=1;}}
 if(at!=nn)return;
 if(retcount==1)p->retphi=p->clone[a[32*ret]];if(!effect)p->memphi=incoming<0?-1:p->old[incoming];else if(retcount==1)p->memphi=p->clone[memout[r[7*ret+2]]];if(p->retphi<0||(effect&&p->memphi<0))return;
 /* Copy old order; appended cloned events retain callee per-block order. */
 for(GI j=0;j<ne;j++)p->order[j]=p->old[s.order[j]];for(GI j=0;j<clones;j++)p->order[ne+j]=n+extra+j;
 for(GI e=0;e<ng;e++){GI x=s.edges[2*e],z=s.edges[2*e+1];if(!gref(x,k)||!gref(z,k)||bl[4*x]!=bl[4*z])return;if(!gedge(p,x==split?p->cont:x,z))return;if(p->block[x]>=0&&!gedge(p,p->block[x],p->block[z]))return;}
 if(!gedge(p,split,p->entry))return;
 for(GI i=0;i<n;i++)if(s.live[i]&&r[7*i+3]==callee&&r[7*i]==OP_ret){if(!gedge(p,p->block[r[7*i+2]],p->cont))return;if(retcount>1&&!gphi(p,p->retphi,p->block[r[7*i+2]],p->clone[a[32*i]]))return;if(effect&&retcount>1&&!gphi(p,p->memphi,p->block[r[7*i+2]],p->clone[memout[r[7*i+2]]]))return;}
 for(GI j=0;j<np;j++){GI q=s.phi[3*j],b=s.phi[3*j+1],v=s.phi[3*j+2];if(!gref(q,nl)||!gref(b,k)||!gref(v,n)||bl[4*b]!=r[7*q+3])return;GI x=r[7*q+1]==1?gmemory(s,p,v):gval(p,v);if(x<0)return;if(!gphi(p,p->old[q],b==split?p->cont:b,x))return;if(s.live[q]&&r[7*q+3]==callee){if(p->clone[v]<0||p->block[b]<0||!gphi(p,p->clone[q],p->block[b],p->clone[v]))return;}}
 if(p->ng>d.G||p->np>d.P)return;
 for(GI i=0;i<n;i++)if(s.live[i]&&m[i]==site&&incoming<0)return;
 /* All cloned operands must have a mapped value; no implicit external refs. */
 for(GI i=0;i<n;i++)if(s.live[i]&&r[7*i+3]==callee){for(int j=0;j<32;j++){GI v=a[32*i+j];if(v>=0&&p->clone[v]<0)return;}}
 p->ok=1;
}
/* Caller must dispatch only after p->ok. Rejection leaves the original
 * E2SSA untouched; destination is scratch. All writes are independent. */
GFN void gwrite(E2SSA s,E2SSA d,const R20GPlan *p,GI i){
 if(!p->ok)return;
 if(i<8)((GI*)d.counts)[i]=i==0?p->n:i==1?p->nl:i==2?p->k:i==3?p->ne:i==4?p->np:i==5?p->ng:s.counts[i];if(i==0)((unsigned*)d.producer)[0]=0;
 if(i<d.C){GI *r=(GI*)d.rows+7*i,*a=(GI*)d.args+32*i,*t=(GI*)d.targets+2*i;GI v=i<p->n?p->src[i]:-1,kind=i<p->n?p->kind[i]:-1;
  for(int j=0;j<7;j++)r[j]=v<0?-1:s.rows[7*v+j];for(int j=0;j<32;j++)a[j]=-1;for(int j=0;j<2;j++)t[j]=-1;
  ((GI*)d.mem)[i]=-1;((GI*)d.call)[i]=-1;((unsigned char*)d.live)[i]=v<0?0:s.live[v];
  if(kind==2||kind==3){r[0]=OP_phi;if(kind==3)r[1]=1;r[2]=p->cont;r[5]=0;r[6]=-1;}
  else if(kind==0&&v==p->site){r[0]=OP_br;r[1]=0;r[5]=r[6]=-1;t[0]=p->entry;}
  else if(kind==0){r[2]=gblock(s,p,v);for(int j=0;j<32;j++)a[j]=gval(p,s.args[32*v+j]);for(int j=0;j<2;j++)t[j]=s.targets[2*v+j];((GI*)d.mem)[i]=gmemory(s,p,s.mem[v]);((GI*)d.call)[i]=s.call[v];}
  else if(kind==1){r[2]=p->block[r[2]];r[3]=p->caller;r[4]=s.rows[7*p->site+4];if(r[0]==OP_ret){r[0]=OP_br;r[1]=0;r[5]=r[6]=-1;t[0]=p->cont;}else{for(int j=0;j<32;j++){GI x=s.args[32*v+j];a[j]=x<0?-1:p->clone[x];}for(int j=0;j<2;j++){GI x=s.targets[2*v+j];t[j]=x<0?-1:p->block[x];}GI x=s.mem[v];((GI*)d.mem)[i]=x<0?-1:p->clone[x];((GI*)d.call)[i]=s.call[v];if(r[0]==OP_call)r[4]=s.rows[7*v+4];}}
 }
 if(i<d.K){GI *b=(GI*)d.blocks+4*i;GI src=-1;if(i<s.counts[2])src=i;else if(i==p->cont)src=p->split;else if(i<p->k)for(GI j=0;j<s.counts[2];j++)if(p->block[j]==i)src=j;for(int j=0;j<4;j++)b[j]=src<0?-1:s.blocks[4*src+j];if(i>=s.counts[2]&&src>=0){b[0]=p->caller;b[1]=s.blocks[4*p->split+1];b[2]=0;}}
 if(i<d.E)((GI*)d.order)[i]=i<p->ne?p->order[i]:-1;
 if(i<d.G)for(int j=0;j<2;j++)((GI*)d.edges)[2*i+j]=i<p->ng?p->edges[i][j]:-1;
 if(i<d.P)for(int j=0;j<3;j++)((GI*)d.phi)[3*i+j]=i<p->np?p->phi[i][j]:-1;
}
