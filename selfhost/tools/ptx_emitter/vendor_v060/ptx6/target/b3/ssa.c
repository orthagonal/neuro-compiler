#include "ssa.h"
#include <stdlib.h>
#include <string.h>
void b3_alias_round(const I *src,I *dst,I n);
_Static_assert(sizeof(I) == 8, "SSA IDs must be 64 bits");
#define R(i,j) s->rows[7*(i)+(j)]
#define A(i,j) s->args[AW*(i)+(j)]
#define B(i,j) p->blocks[4*(i)+(j)]
#define E(i,j) p->ev[7*(i)+(j)]
#define AL(field,count,size) {size_t count0=(count);s->field=calloc(count0?count0:1,size);if(!s->field)goto fail;}
static int effect(I op){switch(op){case OP_arg:case OP_load:case OP_store:case OP_call:case OP_br:case OP_cbr:case OP_ret:case OP_unreachable:case OP_copy:case OP_vload:case OP_vstore:case OP_icall:case OP_extcall:case OP_atomic_load:case OP_atomic_store:case OP_stacksave:case OP_stackrestore:case OP_abi_load:case OP_abi_store:case OP_atomic_rmw:case OP_va_start:case OP_va_arg:case OP_va_end:case OP_atomic_cmpxchg:case OP_atomic_fence:return 1;default:return 0;}}
void b3_free(SSA *s){free(s->rows);free(s->args);free(s->targets);free(s->mem);free(s->phi);free(s->edges);free(s->rep);free(s->lp);free(s->order);free(s->call);free(s->reach);free(s->active);free(s->live);free(s->accepted);memset(s,0,sizeof *s);}
static int idx(I x,I n){return x>=0&&x<n;}
int b3_ssa(const Plan *p,SSA *s){
 I *last=NULL,*pred=NULL,*only=NULL,*next=NULL;unsigned char *undef=NULL,*seen=NULL;memset(s,0,sizeof *s);
 I nb=p->nb,ne=p->ne,nf=p->nf,nu=p->nu;
 if(nb<1||ne<1||nf<1||nu<1||nb>B3_CAP||ne>B3_CAP||nf>nb||nu>nb||p->nv<1||p->nv>B3_CAP||p->nedge<0||p->nedge>2*ne)goto fail;
 s->nb=nb;s->ne=ne;s->nu=nu;AL(lp,nb+1,8);AL(reach,nb,1);AL(accepted,nu,1);memset(s->accepted,1,nu);
 if(p->vp[0]||p->vp[nf]!=p->nv)goto fail;
 for(I f=0;f<nf;f++)if(p->vp[f+1]<=p->vp[f]||p->vp[f+1]>p->nv||p->vt[p->vp[f]]!=1)goto fail;
 for(I b=0;b<nb;b++){I f=B(b,0);if(!idx(f,nf)||!idx(B(b,1),nu)||B(b,2)<0||B(b,2)>1||B(b,3)<0||B(b,3)>1)goto fail;s->lp[b+1]=s->lp[b]+p->vp[f+1]-p->vp[f];s->reach[b]=(unsigned char)B(b,2);}
 I nl=s->lp[nb],n=nl+ne;if(n>B3_CAP)goto fail;s->nl=nl;s->n=n;
 AL(rows,7*n,8);AL(args,AW*n,8);AL(targets,2*n,8);AL(mem,n,8);AL(rep,n,8);AL(call,n,8);AL(order,ne,8);AL(edges,2*p->nedge,8);AL(active,n,1);AL(live,n,1);
 last=malloc(nl*8);pred=calloc(nb,8);only=malloc(nb*8);next=malloc(n*8);undef=calloc(n,1);seen=calloc(ne,1);if(!last||!pred||!only||!next||!undef||!seen)goto fail;
 for(I b=0;b<nb;b++){only[b]=-1;for(I i=s->lp[b];i<s->lp[b+1];i++){I v=i-s->lp[b];R(i,0)=OP_undef;R(i,1)=p->vt[p->vp[B(b,0)]+v];R(i,2)=b;R(i,3)=B(b,0);R(i,4)=-1;R(i,6)=v;last[i]=i;}}
 for(I i=0;i<n;i++){s->rep[i]=i;s->mem[i]=s->call[i]=-1;s->targets[2*i]=s->targets[2*i+1]=-1;for(int j=0;j<AW;j++)A(i,j)=-1;}
 for(I e=0;e<ne;e++){I i=nl+e,b=E(e,2),op=E(e,0),f=E(e,3),v=E(e,6);if(!idx(b,nb)||!idx(f,nf)||B(b,0)!=f||!idx(op,OP_COUNT)||!idx(p->order[e],ne)||seen[p->order[e]])goto fail;seen[p->order[e]]=1;s->order[e]=nl+p->order[e];memcpy(s->rows+7*i,p->ev+7*e,7*8);for(int j=0;j<AW;j++){I a=p->args[e*AW+j];if(a!=-1&&!idx(a,ne))goto fail;A(i,j)=a<0?-1:a+nl;}I m=p->mem[e];if(m!=-1&&!idx(m,ne))goto fail;s->mem[i]=m<0?-1:m+nl;for(int j=0;j<2;j++){I t=p->targets[2*e+j];if(t!=-1&&(!idx(t,nb)||B(t,0)!=f))goto fail;s->targets[2*i+j]=t;}
 if(op==OP_read||op==OP_write){if(v<0||v>=s->lp[b+1]-s->lp[b]||R(i,1)!=p->vt[p->vp[f]+v])goto fail;I l=s->lp[b]+v;if(op==OP_read)s->rep[i]=last[l];else{if(A(i,0)<0)goto fail;s->rep[i]=A(i,0);last[l]=i;}}
 }
 for(I e=0;e<p->nedge;e++){I a=p->edges[2*e],b=p->edges[2*e+1];if(!idx(a,nb)||!idx(b,nb)||B(a,0)!=B(b,0))goto fail;}
 for(I round=0;round<nb;round++){int change=0;for(I e=0;e<p->nedge;e++){I a=p->edges[2*e],b=p->edges[2*e+1];if(s->reach[a]&&!s->reach[b]){s->reach[b]=1;change=1;}}if(!change)break;}
 for(I b=0;b<nb;b++)if(s->reach[b]&&!B(b,3))s->accepted[B(b,1)]=0;
 I np=0;for(I e=0;e<p->nedge;e++){I a=p->edges[2*e],b=p->edges[2*e+1];if(s->reach[a]&&s->reach[b]){I k=s->nedge++;s->edges[2*k]=a;s->edges[2*k+1]=b;pred[b]++;only[b]=a;}}
 for(I b=0;b<nb;b++){I count=s->lp[b+1]-s->lp[b];for(I v=0;v<count;v++){I i=s->lp[b]+v;if(pred[b]==1)s->rep[i]=last[s->lp[only[b]]+v];if(pred[b]>1)R(i,0)=OP_phi;}}
 /* Exact synchronous pointer jumping, equivalent to tensor gather rounds. */
 for(I i=0;i<n;i++)if(!idx(s->rep[i],n))goto fail;
 for(I k=n;k;k>>=1){b3_alias_round(s->rep,next,n);memcpy(s->rep,next,n*8);}
 for(I i=0;i<n;i++)if(s->rep[s->rep[i]]!=s->rep[i])goto fail;
 for(I e=0;e<s->nedge;e++){I b=s->edges[2*e+1];if(pred[b]>1){np+=s->lp[b+1]-s->lp[b];if(np>B3_CAP)goto fail;}}
 AL(phi,3*np,8);s->nphi=np;np=0;for(I e=0;e<s->nedge;e++){I a=s->edges[2*e],b=s->edges[2*e+1];if(pred[b]>1)for(I v=0;v<s->lp[b+1]-s->lp[b];v++){s->phi[3*np]=s->lp[b]+v;s->phi[3*np+1]=a;s->phi[3*np+2]=s->rep[last[s->lp[a]+v]];np++;}}
 for(I i=0;i<n;i++){for(int j=0;j<AW;j++)if(A(i,j)>=0)A(i,j)=s->rep[A(i,j)];if(s->mem[i]>=0)s->mem[i]=s->rep[s->mem[i]];undef[i]=R(i,0)==OP_undef&&s->rep[i]==i;}
 for(I k=0;k<=nl;k++){int change=0;for(I j=0;j<np;j++){I a=s->phi[3*j],b=s->phi[3*j+2];if(undef[b]&&!undef[a]){undef[a]=1;change=1;}}if(!change)break;}
 for(I i=nl;i<n;i++)if(R(i,0)==OP_read&&R(i,1)!=1&&s->reach[R(i,2)]&&undef[s->rep[i]])s->accepted[B(R(i,2),1)]=0;
 for(I i=0;i<n;i++){I op=R(i,0);s->active[i]=s->rep[i]==i&&op!=OP_read&&op!=OP_write&&s->reach[R(i,2)]&&s->accepted[B(R(i,2),1)];s->live[i]=s->active[i]&&effect(op);if(op==OP_call||op==OP_funcaddr){for(I f=0;f<nf;f++)if(p->origins[f]==R(i,5)){s->call[i]=f;break;}if(s->active[i]&&s->call[i]<0)goto fail;}}
 for(I k=0;k<n;k++){int change=0;for(I i=0;i<n;i++)if(s->live[i]){for(int j=0;j<=AW;j++){I v=j==AW?s->mem[i]:A(i,j);if(v>=0&&!s->live[v]&&s->active[v]){s->live[v]=1;change=1;}}}for(I j=0;j<np;j++){I a=s->phi[3*j],b=s->phi[3*j+2];if(s->live[a]&&!s->live[b]&&s->active[b]){s->live[b]=1;change=1;}}if(!change)break;}
 if(!b3_verify(p,s))goto fail;
 free(last);free(pred);free(only);free(next);free(undef);free(seen);return 1;
 fail:free(last);free(pred);free(only);free(next);free(undef);free(seen);b3_free(s);return 0;
}
int b3_verify(const Plan *p,const SSA *s){for(I i=0;i<s->n;i++)if(s->live[i]){if(!s->active[i]||!s->reach[R(i,2)]||!s->accepted[B(R(i,2),1)])return 0;for(int j=0;j<=AW;j++){I a=j==AW?s->mem[i]:A(i,j);if(a>=0&&(!idx(a,s->n)||!s->live[a]||R(a,3)!=R(i,3)))return 0;}}for(I j=0;j<s->nphi;j++){I a=s->phi[3*j],b=s->phi[3*j+2];if(s->live[a]&&(!s->live[b]||R(a,3)!=R(b,3)||(R(a,1)!=1&&R(a,1)!=R(b,1))))return 0;}return 1;}
