#ifndef NL_GRAPH_SEED_H
#define NL_GRAPH_SEED_H
/* Deterministic unweighted adjacency seed. Scratch supplied by caller;
 * O(N+E+N log N), no all-pairs matrix or external library. Duplicate edges
 * contribute to exact votes and degree. A low-degree start is useful for
 * chains; the heap restarts disconnected components at maximum degree. */
static int seed_better(size_t a,size_t b,const size_t *deg){return deg[a]>deg[b]||(deg[a]==deg[b]&&a<b);}
static void seed_down(size_t *heap,size_t len,size_t at,const size_t *deg){for(;;){size_t l=2*at+1;if(l>=len)return;size_t r=l+1,b=(r<len&&seed_better(heap[r],heap[l],deg))?r:l;if(!seed_better(heap[b],heap[at],deg))return;size_t t=heap[at];heap[at]=heap[b];heap[b]=t;at=b;}}
static void graph_seed(const int64_t *e,size_t n,size_t k,int low,int64_t *order,size_t *head,size_t *dst,size_t *next,size_t *deg,size_t *heap,size_t *votes,unsigned char *seen){
 for(size_t i=0;i<n;i++){head[i]=deg[i]=votes[i]=0;heap[i]=i;seen[i]=0;}
 for(size_t j=0;j<k;j++)for(size_t d=0;d<2;d++){size_t a=(size_t)e[2*j+d],b=(size_t)e[2*j+1-d],q=2*j+d+1;dst[q]=b;next[q]=head[a];head[a]=q;deg[a]++;}
 for(size_t j=n/2;j;j--)seed_down(heap,n,j-1,deg);size_t hn=n,a=heap[0];
 if(low){for(size_t i=0;i<n;i++)if(deg[i]&&(!deg[a]||deg[i]<deg[a]||(deg[i]==deg[a]&&i<a)))a=i;}
 for(size_t i=0;i<n;i++){order[i]=(int64_t)a;seen[a]=1;if(i+1==n)break;size_t best=n;
  for(size_t q=head[a];q;q=next[q]){size_t b=dst[q];if(seen[b])continue;votes[b]++;if(best==n||votes[b]>votes[best]||(votes[b]==votes[best]&&seed_better(b,best,deg)))best=b;}
  for(size_t q=head[a];q;q=next[q])votes[dst[q]]=0;
  if(best==n){while(hn&&seen[heap[0]]){heap[0]=heap[--hn];if(hn)seed_down(heap,hn,0,deg);}best=heap[0];}a=best;
 }
}
#endif
