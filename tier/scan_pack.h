/* Device-resident work-efficient exclusive scans, six independent channels. */
GFN void gs_init(E2SSA s,const R20GPlan *p,GParallel *w,GI i){if(!p->ok)return;GI fn=p->callee;w->scan[0][i]=i<s.counts[2]&&s.blocks[4*i]==fn;w->scan[1][i]=i<s.counts[1]&&gpclone(s,i,fn);w->scan[2][i]=i<s.counts[3]&&gpevent(s,s.order[i],fn);w->scan[3][i]=i<s.counts[0]&&gpret(s,i,fn);w->scan[4][i]=i<s.counts[5]&&s.blocks[4*s.edges[2*i]]==fn;w->scan[5][i]=i<s.counts[4]&&gpclone(s,s.phi[3*i],fn);}
GFN void gs_up(const R20GPlan *p,GParallel *w,GI step,GI i){if(!p->ok)return;GI b=(i+1)*2*step-1,a=b-step;if(b>=R20G_P)return;for(int c=0;c<6;c++)w->scan[c][b]+=w->scan[c][a];}
GFN void gs_zero(const R20GPlan *p,GParallel *w){if(p->ok)for(int c=0;c<6;c++)w->scan[c][R20G_P-1]=0;}
GFN void gs_down(const R20GPlan *p,GParallel *w,GI step,GI i){if(!p->ok)return;GI b=(i+1)*2*step-1,a=b-step;if(b>=R20G_P)return;for(int c=0;c<6;c++){GI t=w->scan[c][a];w->scan[c][a]=w->scan[c][b];w->scan[c][b]+=t;}}
GFN void gs_map(E2SSA s,const R20GPlan *p,R20GPlan *q,const GParallel *w,GI i){if(!p->ok)return;GI n=s.counts[0],nl=s.counts[1],k=s.counts[2],ne=s.counts[3],extra=p->nl-nl,fn=p->callee;
 if(i<k){GI at=k+1+w->scan[0][i];q->block[i]=s.blocks[4*i]==fn?at:-1;q->outmem[i]=p->outmem[i];}
 if(i<n){GI old=i<nl?i:i+extra;q->old[i]=old;q->src[old]=i;q->kind[old]=0;GI rank=w->rank[i];q->rank[i]=rank;GI dst=-1;
  if(gpclone(s,i,fn)){GI op=s.rows[7*i];if(i<nl){dst=nl+w->scan[1][i];q->src[dst]=i;q->kind[dst]=1;}
   else if(op==OP_arg){GI v=s.args[32*p->site+s.rows[7*i+5]];dst=v<nl?v:v+extra;}
   else if(op==OP_mem_start){GI v=s.mem[p->site];dst=v<nl?v:v+extra;}
   else {dst=n+extra+w->scan[2][rank];q->src[dst]=i;q->kind[dst]=1;}}
  q->clone[i]=dst;
 }
 if(i<p->ne){if(i<ne){GI v=s.order[i];q->order[i]=v<nl?v:v+extra;}else q->order[i]=n+extra+i-ne;}
 if(i==0){GI count=w->phic;GI at=nl+count;while(at<p->nl){q->src[at]=p->site;q->kind[at]=(at==p->retphi)?2:3;at++;}}
}
GFN void gs_tuples(E2SSA s,const R20GPlan *p,R20GPlan *q,const GParallel *w,GI i){if(!p->ok||!w->valid)return;GI n=s.counts[0],nl=s.counts[1],ng=s.counts[5],np=s.counts[4],fn=p->callee;
 GI rc=w->retcount,phic=w->phic;GI merges=p->nl-nl-phic;
 if(i<ng){GI at=i+w->scan[4][i];GI x=s.edges[2*i],z=s.edges[2*i+1];gpedge(q,at,x==p->split?p->cont:x,z);if(q->block[x]>=0)gpedge(q,at+1,q->block[x],q->block[z]);}
 if(i==0)gpedge(q,p->ng-rc-1,p->split,p->entry);
 if(i<n&&gpret(s,i,fn)){GI at=w->scan[3][i];GI b=q->block[s.rows[7*i+2]];gpedge(q,p->ng-rc+at,b,p->cont);if(merges){gpphi(q,at*merges,p->retphi,b,q->clone[s.args[32*i]]);if(merges==2)gpphi(q,at*merges+1,p->memphi,b,q->clone[p->outmem[s.rows[7*i+2]]]);}}
 if(i<np){GI at=rc*merges+i+w->scan[5][i];GI a=s.phi[3*i],b=s.phi[3*i+1],v=s.phi[3*i+2];GI mapped=s.rows[7*a+1]==1?gmemory(s,q,v):gval(q,v);gpphi(q,at,q->old[a],b==p->split?p->cont:b,mapped);if(gpclone(s,a,fn))gpphi(q,at+1,q->clone[a],q->block[b],q->clone[v]);}
}
