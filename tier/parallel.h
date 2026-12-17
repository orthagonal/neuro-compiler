/* Bounded independent-lane planner. Ordered launches, distinct scratch/output.
 * Input must be validated E2SSA; approval is research only. No serial gplan call. */
typedef struct { GI bad,rc,pc,cc,ef,ret,starts,start,argc,blocks,entries,entry,edges,phis; unsigned long long mask; } GSummary;
typedef struct { GI valid,arity,incoming,entry,retcount,ret,start,effect,phic,clones;
 GI err[R20G_P],rank[R20G_N],mp[R20G_K],in[R20G_K],out[2][R20G_K],
 rc[R20G_N],pc[R20G_N],cc[R20G_N],ef[R20G_N],arg[R20G_N],ms[R20G_N]; GSummary sums[R20G_P]; GI scan[6][R20G_P];
 GI order_hits[R20G_N], last_rank[R20G_K], terms[R20G_K], memphi_count[R20G_K], memphi_row[R20G_K], memrefs[R20G_K], in_degree[R20G_K], out_degree[R20G_K], target_hits[2][R20G_K];
 GI incoming_head[R20G_K], incoming_next[R20G_G], edge_slot[2][R20G_K], phi_hits[R20G_G], phi_value[R20G_G]; } GParallel;
GFN void gpar_init(E2SSA s,E2SSA d,GI site,int approved,R20GPlan *p,GParallel *w){
 p->ok=0;w->valid=0;if(!approved||s.B!=1||d.B!=1||*s.producer)return;
 const GI *c=s.counts,*r=s.rows,*a=s.args,*bl=s.blocks;GI n=c[0],nl=c[1],k=c[2],ne=c[3],np=c[4],ng=c[5],nf=c[7];
 if(n<1||n>s.C||n>R20G_N||nl<0||nl>n||ne!=n-nl||ne>s.E||ne>R20G_E||k<1||k>s.K||k>R20G_K||np<0||np>s.P||np>R20G_P||ng<0||ng>s.G||ng>R20G_G||nf<1||nf>s.F||nf>d.F||d.O<s.O||!gref(site,n)||site<nl||!s.live[site]||r[7*site]!=OP_call)return;
 GI caller=r[7*site+3],callee=s.call[site],split=r[7*site+2],ty=r[7*site+1],incoming=s.mem[site];
 if(!gref(caller,nf)||!gref(callee,nf)||caller==callee||!gref(split,k)||bl[4*split]!=caller||ty<=1||s.targets[2*site]!=-1||s.targets[2*site+1]!=-1)return;
 if(incoming< -1||(incoming>=0&&(!gref(incoming,n)||!s.live[incoming]||r[7*incoming+3]!=caller||!gmem(r[7*incoming],r[7*incoming+1])||incoming==site)))return;
 GI arity=0;for(GI j=0;j<32;j++){GI v=a[32*site+j];if(v==-1)continue;if(j!=arity++||!gref(v,n)||!s.live[v]||v==site||r[7*v+3]!=caller)return;}
 p->site=site;p->caller=caller;p->callee=callee;p->split=split;p->cont=k;w->arity=arity;w->incoming=incoming;w->valid=1;
}
/* Nonnegative counters and maximums: atomic on device, identical host emulation.
 * Zero initialization and scatter are distinct ordered launches. */
GFN void gi_add(GI *p,GI v){
#ifdef __CUDA_ARCH__
 atomicAdd((unsigned long long*)p,(unsigned long long)v);
#else
 *p+=v;
#endif
}
GFN void gi_max(GI *p,GI v){
#ifdef __CUDA_ARCH__
 atomicMax((unsigned long long*)p,(unsigned long long)v);
#else
 if(v>*p)*p=v;
#endif
}
/* One-based edge lists: insertion order may vary but all queries reduce
 * commutatively or require a unique token. Never traverse before scatter ends. */
GFN GI gi_exchange(GI *p,GI v){
#ifdef __CUDA_ARCH__
 return (GI)atomicExch((unsigned long long*)p,(unsigned long long)v);
#else
 GI old=*p;*p=v;return old;
#endif
}
GFN void gidx_init(E2SSA s,GParallel *w,GI i){
 if(!w->valid)return;
 if(i<s.counts[0])w->rank[i]=w->order_hits[i]=0;
 if(i<s.counts[5])w->phi_hits[i]=w->phi_value[i]=w->incoming_next[i]=0;
 if(i<s.counts[2])w->incoming_head[i]=w->edge_slot[0][i]=w->edge_slot[1][i]=0;
 if(i<s.counts[2])w->last_rank[i]=w->terms[i]=w->memphi_count[i]=w->memphi_row[i]=w->memrefs[i]=w->in_degree[i]=w->out_degree[i]=w->target_hits[0][i]=w->target_hits[1][i]=0;
}
GFN void gidx_order(E2SSA s,GParallel *w,GI j){
 if(!w->valid||j>=s.counts[3])return;GI i=s.order[j];
 if(i<s.counts[1]||i>=s.counts[0])return; /* original row check rejects invalid event */
 gi_add(&w->order_hits[i],1);gi_max(&w->rank[i],j+1);
}
GFN void gidx_blocks(E2SSA s,GParallel *w,GI i){
 if(!w->valid||i>=s.counts[0]||!s.live[i])return;
 GI b=s.rows[7*i+2],op=s.rows[7*i],ty=s.rows[7*i+1];
 if(!gref(b,s.counts[2]))return; /* row validator rejects malformed block */
 if(i<s.counts[1]){if(ty==1){gi_add(&w->memphi_count[b],1);gi_max(&w->memphi_row[b],i+1);}}
 else {gi_max(&w->last_rank[b],w->rank[i]);if(op==OP_br||op==OP_cbr||op==OP_ret||op==OP_unreachable)gi_add(&w->terms[b],1);}
 if(s.mem[i]!=-1)gi_add(&w->memrefs[b],1);
}
GFN void gpar_rows(E2SSA s,const R20GPlan *p,GParallel *w,GI i){
 w->err[i]=0;if(!w->valid)return;const GI *r=s.rows,*a=s.args,*bl=s.blocks;GI n=s.counts[0],nl=s.counts[1],k=s.counts[2],ne=s.counts[3],nf=s.counts[7];int bad=0;
 if(i<ne){GI v=s.order[i];bad|=v<nl||v>=n;}
 if(i<s.counts[5]){GI x=s.edges[2*i],z=s.edges[2*i+1];if(!gref(x,k)||!gref(z,k)||bl[4*x]!=bl[4*z])bad=1;}
 if(i<s.counts[4]){GI q=s.phi[3*i],b=s.phi[3*i+1],v=s.phi[3*i+2];if(!gref(q,nl)||!gref(b,k)||!gref(v,n)||bl[4*b]!=r[7*q+3])bad=1;}
 if(i<k){if(!gref(bl[4*i],nf)||(bl[4*i]==p->callee&&!bl[4*i+3]))bad=1;}
 if(i<n){GI op=r[7*i],b=r[7*i+2],f=r[7*i+3],rank=w->rank[i]-1,hits=w->order_hits[i];w->rc[i]=w->pc[i]=w->cc[i]=w->ef[i]=0;w->arg[i]=w->ms[i]=-1;
  w->rank[i]=rank;if(hits!=(i>=nl))bad=1;
  if(!gref(b,k)||!gref(f,nf)||bl[4*b]!=f){w->err[i]=1;return;}
  for(int j=0;j<32;j++){GI v=a[32*i+j];if(v< -1||v>=n||(s.live[i]&&v>=0&&(!s.live[v]||r[7*v+3]!=f)))bad=1;}
  GI m=s.mem[i];if(m< -1||m>=n||(s.live[i]&&m>=0&&(!s.live[m]||r[7*m+3]!=f)))bad=1;
  for(int j=0;j<2;j++){GI v=s.targets[2*i+j];if(v< -1||v>=k||(v>=0&&bl[4*v]!=f))bad=1;}
  if(s.live[i]&&m==p->site&&w->incoming<0)bad=1;
  if(s.live[i]&&f==p->callee){
   if(i<nl){if(op!=OP_phi||bl[4*b+2])bad=1;w->pc[i]=1;w->ef[i]=r[7*i+1]==1;}
   else if(op==OP_arg){GI j=r[7*i+5];if(!bl[4*b+2]||!gref(j,w->arity)||r[7*a[32*p->site+j]+1]!=r[7*i+1])bad=1;else w->arg[i]=j;}
   else if(op==OP_mem_start){if(!bl[4*b+2]||w->incoming<0||m!=-1)bad=1;w->ms[i]=i;}
   else {w->cc[i]=1;if(op==OP_ret){GI v=a[32*i];if(!gref(v,n)||!s.live[v]||r[7*v+1]!=r[7*p->site+1])bad=1;w->rc[i]=1;w->ef[i]=m>=0;}
    else if(op!=OP_br&&op!=OP_cbr&&!gscalar(op)&&!geffect(op))bad=1;
    if(geffect(op)){w->ef[i]=1;if(!gref(m,n)||!gmem(r[7*m],r[7*m+1]))bad=1;if(op==OP_call){GI fn=s.call[i];if(!gref(fn,nf)||fn==p->caller||fn==p->callee)bad=1;}else if(s.call[i]!=-1||a[32*i]<0||(op==OP_store&&a[32*i+1]<0))bad=1;}
    else if(s.call[i]!=-1||(op!=OP_ret&&m!=-1))bad=1;
   }
  }
 }w->err[i]=bad;
}
/* Tree reduction, one independent lane per pair per launch. */
GFN void gpar_summary(E2SSA s,const R20GPlan *p,GParallel *w,GI i){
 if(!w->valid)return;GSummary x={0};x.bad=w->err[i];x.ret=x.start=x.entry=-1;
 if(i<s.counts[0]){x.rc=w->rc[i];x.pc=w->pc[i];x.cc=w->cc[i];x.ef=w->ef[i];if(x.rc)x.ret=i;if(w->ms[i]>=0){x.starts=1;x.start=i;}if(w->arg[i]>=0){x.argc=1;x.mask=1ULL<<w->arg[i];}}
 if(i<s.counts[2]&&s.blocks[4*i]==p->callee){x.blocks=1;if(s.blocks[4*i+2]){x.entries=1;x.entry=i;}}
 /* Row validation might have failed: avoid reading invalid references. */
 if(!x.bad&&i<s.counts[5])x.edges=s.blocks[4*s.edges[2*i]]==p->callee;
 if(!x.bad&&i<s.counts[4])x.phis=gpclone(s,s.phi[3*i],p->callee);
 w->sums[i]=x;
}
GFN void gpar_tree(GParallel *w,GI stride,GI i){
 if(!w->valid)return;GI j=i*2*stride;if(j+stride>=R20G_P)return;GSummary *a=&w->sums[j];const GSummary *b=&w->sums[j+stride];
 a->bad|=b->bad;a->rc+=b->rc;a->pc+=b->pc;a->cc+=b->cc;a->ef|=b->ef;a->starts+=b->starts;a->argc+=b->argc;a->blocks+=b->blocks;a->entries+=b->entries;a->edges+=b->edges;a->phis+=b->phis;a->mask|=b->mask;
 if(b->ret>=0)a->ret=b->ret;if(b->start>=0)a->start=b->start;if(b->entry>=0)a->entry=b->entry;
}
GFN void gpar_reduce(E2SSA s,E2SSA d,R20GPlan *p,GParallel *w){
 if(!w->valid)return;const GSummary *x=&w->sums[0];GI n=s.counts[0],k=s.counts[2],nk=k+1+x->blocks;
 if(x->bad||x->entries!=1||!x->rc||x->starts>1||x->argc!=w->arity||x->mask!=((1ULL<<w->arity)-1)||nk>d.K||nk>R20G_K||(x->ef&&(x->start<0||w->incoming<0))){w->valid=0;return;}
 GI extra=x->pc+(x->rc>1)+(x->ef&&x->rc>1),nn=n+extra+x->cc,ne=s.counts[3]+x->cc;
 if(nn>d.C||nn>R20G_N||ne>d.E||ne>R20G_E){w->valid=0;return;}
 w->entry=x->entry;w->ret=x->ret;w->retcount=x->rc;w->phic=x->pc;w->clones=x->cc;w->effect=x->ef;w->start=x->start;
 p->n=nn;p->nl=s.counts[1]+extra;p->k=nk;p->ne=ne;p->retphi=p->memphi=-1;
 GI ng=s.counts[5]+1+x->rc+x->edges,np=s.counts[4]+x->rc*((x->rc>1)+(x->ef&&x->rc>1))+x->phis;
 if(ng>d.G||ng>R20G_G||np>d.P||np>R20G_P){w->valid=0;return;}p->ng=ng;p->np=np;
}
/* Error-only reduction after independent block and final row checks. */
GFN void gpar_err_summary(GParallel *w,GI count,GI i){if(w->valid){GSummary x={0};x.bad=i<count?w->err[i]:0;x.ret=x.start=x.entry=-1;w->sums[i]=x;}}
/* Edges were validated by row checks and reduced before this scatter. */
GFN void gidx_edges(E2SSA s,GParallel *w,GI e){
 if(!w->valid||e>=s.counts[5])return;
 GI x=s.edges[2*e],z=s.edges[2*e+1];
 gi_add(&w->in_degree[z],1);gi_add(&w->out_degree[x],1);
 w->incoming_next[e]=gi_exchange(&w->incoming_head[z],e+1);
 if(w->last_rank[x]){GI last=s.order[w->last_rank[x]-1];
  if(z==s.targets[2*last]){gi_add(&w->target_hits[0][x],1);gi_max(&w->edge_slot[0][x],e+1);}
  if(z==s.targets[2*last+1]){gi_add(&w->target_hits[1][x],1);gi_max(&w->edge_slot[1][x],e+1);}
 }
}
GFN void gpar_blocks(E2SSA s,const R20GPlan *p,GParallel *w,GI b){
 if(!w->valid||b>=s.counts[2])return;w->err[b]=0;w->mp[b]=w->in[b]=w->out[0][b]=w->out[1][b]=-1;
 if(s.blocks[4*b]!=p->callee&&b!=p->split)return;
 GI last=w->last_rank[b]?s.order[w->last_rank[b]-1]:-1,terms=w->terms[b],mp=-1;int bad=0;
 if(last<0||terms!=1){w->err[b]=1;return;}GI op=s.rows[7*last];if(op!=OP_br&&op!=OP_cbr&&op!=OP_ret)bad=1;if(b==p->split&&w->rank[last]<=w->rank[p->site])bad=1;
 if(w->in_degree[w->entry])bad=1;
 if(w->out_degree[b]!=(op==OP_br?1:op==OP_cbr?2:0))bad=1;
 for(int j=0;j<(op==OP_br?1:op==OP_cbr?2:0);j++)if(w->target_hits[j][b]!=1)bad=1;if(op==OP_cbr&&s.targets[2*last]==s.targets[2*last+1])bad=1;
 if(s.blocks[4*b]==p->callee){mp=w->memphi_row[b]-1;if(w->memphi_count[b]>1)bad=1;w->mp[b]=mp;w->in[b]=b==w->entry?w->start:mp;if(!w->effect&&w->memrefs[b])bad=1;}
 w->err[b]=bad;
}
/* Synchronous fixed-point iteration. Each block owns its output and error;
 * read previous pass only, so launch order cannot change the result. */
GFN void gpar_mem(E2SSA s,const R20GPlan *p,GParallel *w,GI pass,GI b){
 if(!w->valid||!w->effect||b>=s.counts[2]||s.blocks[4*b]!=p->callee)return;
 GI *prev=w->out[pass&1],*next=w->out[1-(pass&1)];next[b]=prev[b];if(w->err[b]||prev[b]>=0)return;
 GI token=w->in[b];if(token<0){GI found=0,unknown=0;for(GI h=w->incoming_head[b];h;h=w->incoming_next[h-1]){GI e=h-1;GI v=prev[s.edges[2*e]];if(v<0){unknown=1;continue;}if(found&&v!=token){w->err[b]=1;return;}token=v;found=1;}if(!found||unknown)return;w->in[b]=token;}
 for(GI j=0;j<s.counts[3];j++){GI i=s.order[j];if(!s.live[i]||s.rows[7*i+2]!=b)continue;GI op=s.rows[7*i];if(geffect(op)){if(s.mem[i]!=token||(b==w->entry&&w->rank[i]<=w->rank[w->start])){w->err[b]=1;return;}token=i;}else if(op==OP_ret&&s.mem[i]>=0&&s.mem[i]!=token){w->err[b]=1;return;}}
 next[b]=token;
}
/* Map each live callee memory-PHI tuple to its unique predecessor edge.
 * Row validation has established all tuple IDs and edge endpoints. Block
 * validation requires unique branch targets; reject ambiguous mappings here
 * as well. The atomic error flag is read only after this launch completes. */
GFN void gidx_memphi(E2SSA s,const R20GPlan *p,GParallel *w,GI j){
 if(!w->valid||!w->effect||j>=s.counts[4])return;
 GI q=s.phi[3*j],x=s.phi[3*j+1],v=s.phi[3*j+2];
 if(!s.live[q]||s.rows[7*q+1]!=1)return;
 GI b=s.rows[7*q+2];if(s.blocks[4*b]!=p->callee)return;
 if(q!=w->mp[b]||s.blocks[4*x]!=p->callee){gi_max(&w->err[b],1);return;}
 GI h=0,hits=0;
 for(int k=0;k<2;k++){GI e=w->edge_slot[k][x];if(e&&s.edges[2*(e-1)+1]==b){h=e;hits+=w->target_hits[k][x];}}
 if(hits!=1||!h){gi_max(&w->err[b],1);return;}
 gi_add(&w->phi_hits[h-1],1);gi_max(&w->phi_value[h-1],v+1);
}
GFN void gpar_memory_verify(E2SSA s,R20GPlan *p,GParallel *w,GI passes,GI b){
 if(!w->valid||b>=s.counts[2])return;GI *out=w->out[passes&1];p->outmem[b]=out[b];if(!w->effect||s.blocks[4*b]!=p->callee)return;int bad=out[b]<0;
 for(GI h=w->incoming_head[b];h;h=w->incoming_next[h-1]){GI e=h-1,x=s.edges[2*e];if(w->mp[b]<0){if(w->in[b]!=out[x])bad=1;}else if(w->phi_hits[e]!=1||w->phi_value[e]-1!=out[x])bad=1;}
 w->err[b]|=bad;
}
GFN void gpar_ready(E2SSA s,R20GPlan *p,GParallel *w){if(!w->valid)return;if(w->sums[0].bad){w->valid=0;return;}p->entry=-1;if(w->retcount>1){p->retphi=s.counts[1]+w->phic;if(w->effect)p->memphi=p->retphi+1;}p->ok=1;}
/* After gpmap, compute the single-return and pure memory substitutions. */
GFN void gpar_fix(E2SSA s,R20GPlan *p,R20GPlan *q,GParallel *w){if(!w->valid||!p->ok)return;p->entry=q->entry=q->block[w->entry];if(w->retcount==1){q->retphi=q->clone[s.args[32*w->ret]];if(w->effect){GI b=s.rows[7*w->ret+2];q->memphi=q->clone[p->outmem[b]];}}if(!w->effect)q->memphi=w->incoming<0?-1:q->old[w->incoming];if(q->retphi<0||(w->effect&&q->memphi<0))w->valid=0;}
GFN void gpar_final_check(E2SSA s,const R20GPlan *q,GParallel *w,GI i){w->err[i]=0;if(!w->valid)return;int bad=0;if(i<s.counts[0]&&gpclone(s,i,q->callee)){for(int j=0;j<32;j++){GI v=s.args[32*i+j];if(v>=0&&q->clone[v]<0)bad=1;}}if(i<s.counts[4]){GI a=s.phi[3*i],b=s.phi[3*i+1],v=s.phi[3*i+2];GI x=s.rows[7*a+1]==1?gmemory(s,q,v):gval(q,v);if(x<0||(gpclone(s,a,q->callee)&&(q->clone[v]<0||q->block[b]<0)))bad=1;}w->err[i]=bad;}
GFN void gpar_tuple_gate(R20GPlan *q,GParallel *w){q->ok=0;if(!w->valid)return;if(w->sums[0].bad)w->valid=0;}
GFN void gpar_tuples(E2SSA s,const R20GPlan *p,R20GPlan *q,const GParallel *w,GI i){if(w->valid&&p->ok)gptuples(s,p,q,i);}
GFN void gpar_commit(R20GPlan *q,const GParallel *w){q->ok=w->valid!=0;}
