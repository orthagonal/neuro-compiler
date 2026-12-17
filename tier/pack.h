/* Research packer. The serial plan remains the conservative validation
 * oracle; these kernels reconstruct its tables from independent lane work.
 * No production launch is registered. Distinct p/q, ordered stream required. */
GFN int gpclone(E2SSA s,GI v,GI fn){return s.live[v]&&s.rows[7*v+3]==fn;}
GFN int gpevent(E2SSA s,GI v,GI fn){GI op=s.rows[7*v];return gpclone(s,v,fn)&&op!=OP_arg&&op!=OP_mem_start;}
GFN void gpinit(const R20GPlan *p,R20GPlan *q){q->ok=0;if(!p->ok)return;q->site=p->site;q->caller=p->caller;q->callee=p->callee;q->split=p->split;q->cont=p->cont;q->entry=p->entry;q->n=p->n;q->nl=p->nl;q->k=p->k;q->ne=p->ne;q->np=p->np;q->ng=p->ng;q->retphi=p->retphi;q->memphi=p->memphi;}
GFN void gpmap(E2SSA s,const R20GPlan *p,R20GPlan *q,GI i){if(!p->ok)return;GI n=s.counts[0],nl=s.counts[1],k=s.counts[2],ne=s.counts[3],extra=p->nl-nl,fn=p->callee;
 if(i<k){GI at=k+1;for(GI j=0;j<i;j++)at+=s.blocks[4*j]==fn;q->block[i]=s.blocks[4*i]==fn?at:-1;q->outmem[i]=p->outmem[i];}
 if(i<n){GI old=i<nl?i:i+extra;q->old[i]=old;q->src[old]=i;q->kind[old]=0;GI rank=-1;for(GI j=0;j<ne;j++)if(s.order[j]==i)rank=j;q->rank[i]=rank;GI dst=-1;
  if(gpclone(s,i,fn)){GI op=s.rows[7*i];if(i<nl){dst=nl;for(GI j=0;j<i;j++)dst+=gpclone(s,j,fn);q->src[dst]=i;q->kind[dst]=1;}
   else if(op==OP_arg){GI v=s.args[32*p->site+s.rows[7*i+5]];dst=v<nl?v:v+extra;}
   else if(op==OP_mem_start){GI v=s.mem[p->site];dst=v<nl?v:v+extra;}
   else {dst=n+extra;for(GI j=0;j<rank;j++)dst+=gpevent(s,s.order[j],fn);q->src[dst]=i;q->kind[dst]=1;}}
  q->clone[i]=dst;
 }
 if(i<p->ne){if(i<ne){GI v=s.order[i];q->order[i]=v<nl?v:v+extra;}else q->order[i]=n+extra+i-ne;}
 if(i==0){GI count=0;for(GI j=0;j<nl;j++)count+=gpclone(s,j,fn);GI at=nl+count;while(at<p->nl){q->src[at]=p->site;q->kind[at]=(at==p->retphi)?2:3;at++;}}
}
GFN GI gpret(E2SSA s,GI i,GI fn){return gpclone(s,i,fn)&&s.rows[7*i]==OP_ret;}
GFN void gpedge(R20GPlan *q,GI idx,GI a,GI z){q->edges[idx][0]=a;q->edges[idx][1]=z;}
GFN void gpphi(R20GPlan *q,GI idx,GI a,GI b,GI v){q->phi[idx][0]=a;q->phi[idx][1]=b;q->phi[idx][2]=v;}
GFN void gptuples(E2SSA s,const R20GPlan *p,R20GPlan *q,GI i){if(!p->ok)return;GI n=s.counts[0],nl=s.counts[1],ng=s.counts[5],np=s.counts[4],fn=p->callee;
 GI rc=0,phic=0;for(GI j=0;j<n;j++)rc+=gpret(s,j,fn);for(GI j=0;j<nl;j++)phic+=gpclone(s,j,fn);GI merges=p->nl-nl-phic;
 if(i<ng){GI at=i;for(GI j=0;j<i;j++)at+=q->block[s.edges[2*j]]>=0;GI x=s.edges[2*i],z=s.edges[2*i+1];gpedge(q,at,x==p->split?p->cont:x,z);if(q->block[x]>=0)gpedge(q,at+1,q->block[x],q->block[z]);}
 if(i==0)gpedge(q,p->ng-rc-1,p->split,p->entry);
 if(i<n&&gpret(s,i,fn)){GI at=0;for(GI j=0;j<i;j++)at+=gpret(s,j,fn);GI b=q->block[s.rows[7*i+2]];gpedge(q,p->ng-rc+at,b,p->cont);if(merges){gpphi(q,at*merges,p->retphi,b,q->clone[s.args[32*i]]);if(merges==2)gpphi(q,at*merges+1,p->memphi,b,q->clone[p->outmem[s.rows[7*i+2]]]);}}
 if(i<np){GI at=rc*merges+i;for(GI j=0;j<i;j++)at+=gpclone(s,s.phi[3*j],fn);GI a=s.phi[3*i],b=s.phi[3*i+1],v=s.phi[3*i+2];GI mapped=s.rows[7*a+1]==1?gmemory(s,q,v):gval(q,v);gpphi(q,at,q->old[a],b==p->split?p->cont:b,mapped);if(gpclone(s,a,fn))gpphi(q,at+1,q->clone[a],q->block[b],q->clone[v]);}
}
/* Exact plan parity before writing. Host qualification calls same lane code;
 * CUDA uses independent lanes and an atomic error bit. */
GFN int gpcheck(E2SSA s,const R20GPlan *p,const R20GPlan *q,GI i){if(!p->ok)return 0;int bad=0;if(i<s.counts[0])bad|=p->old[i]!=q->old[i]||p->clone[i]!=q->clone[i]||p->rank[i]!=q->rank[i];if(i<p->n)bad|=p->src[i]!=q->src[i]||p->kind[i]!=q->kind[i];if(i<s.counts[2])bad|=p->block[i]!=q->block[i];if(i<p->ne)bad|=p->order[i]!=q->order[i];if(i<p->ng)for(int j=0;j<2;j++)bad|=p->edges[i][j]!=q->edges[i][j];if(i<p->np)for(int j=0;j<3;j++)bad|=p->phi[i][j]!=q->phi[i][j];return bad;}
