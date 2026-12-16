#include "core.h"
#include <stdlib.h>
#include <math.h>
typedef struct{size_t a,b,j;double w;} Edge;
typedef struct{size_t root,n,first;} Group;
static int cmpz(size_t a,size_t b){return (a>b)-(a<b);}
static int cmp_edge(const void *pa,const void *pb){const Edge *a=pa,*b=pb;int c=cmpz(a->a,b->a);if(!c)c=cmpz(a->b,b->b);if(!c)c=cmpz(a->j,b->j);return c;}
static int cmp_weight(const void *pa,const void *pb){const Edge *a=pa,*b=pb;int c=(a->w<b->w)-(a->w>b->w);return c?c:cmp_edge(pa,pb);}
static int cmp_group(const void *pa,const void *pb){const Group *a=pa,*b=pb;int c=cmpz(b->n,a->n);return c?c:cmpz(a->first,b->first);}
static size_t root(size_t *p,size_t i){while(p[i]!=i){p[i]=p[p[i]];i=p[i];}return i;}
int64_t nl_partition(size_t n,size_t cap,const int64_t *e,const double *w,size_t k,int64_t *members,int64_t *offsets){
    if(cap<2||!n||n>PTRDIFF_MAX/sizeof(Group)||n>PTRDIFF_MAX/sizeof(size_t)-1||k>PTRDIFF_MAX/sizeof(Edge)||!members||!offsets||(k&&(!e||!w)))return -1;
    Edge *edges=malloc((k?k:1)*sizeof(Edge));Group *groups=malloc(n*sizeof(Group));
    size_t *parent=malloc(n*sizeof(size_t)),*size=malloc(n*sizeof(size_t)),*head=malloc(n*sizeof(size_t)),*tail=malloc(n*sizeof(size_t)),*next=malloc(n*sizeof(size_t));
    int64_t ret=-1;if(!edges||!groups||!parent||!size||!head||!tail||!next)goto done;
    size_t m=0;for(size_t j=0;j<k;j++){
        if(e[2*j]<0||e[2*j+1]<0||(uint64_t)e[2*j]>=n||(uint64_t)e[2*j+1]>=n||!isfinite(w[j]))goto done;
        size_t a=(size_t)e[2*j],b=(size_t)e[2*j+1];if(a!=b){edges[m].a=a<b?a:b;edges[m].b=a<b?b:a;edges[m].j=j;edges[m].w=w[j];m++;}
    }
    qsort(edges,m,sizeof(Edge),cmp_edge);size_t u=0;
    for(size_t j=0;j<m;j++){if(u&&edges[u-1].a==edges[j].a&&edges[u-1].b==edges[j].b){edges[u-1].w+=edges[j].w;if(!isfinite(edges[u-1].w))goto done;}else edges[u++]=edges[j];}
    qsort(edges,u,sizeof(Edge),cmp_weight);
    for(size_t j=0;j<n;j++){parent[j]=j;size[j]=1;head[j]=tail[j]=next[j]=n;}
    for(size_t j=0;j<u;j++)if(edges[j].w>0){size_t a=root(parent,edges[j].a),b=root(parent,edges[j].b);if(a!=b&&size[a]<=cap-size[b]){if(size[a]<size[b]||(size[a]==size[b]&&a>b)){size_t t=a;a=b;b=t;}parent[b]=a;size[a]+=size[b];}}
    for(size_t j=0;j<n;j++){size_t r=root(parent,j);if(head[r]==n)head[r]=j;else next[tail[r]]=j;tail[r]=j;}
    size_t ng=0;for(size_t j=0;j<n;j++)if(head[j]!=n){groups[ng].root=j;groups[ng].n=size[j];groups[ng++].first=head[j];}
    qsort(groups,ng,sizeof(Group),cmp_group);
    size_t pos=0,g=0,pending=0;offsets[0]=0;
    for(size_t j=0;j<ng;j++){
        size_t count=groups[j].n;if(count>cap/2){if(pending)goto done;}
        else if(pending>cap-count){offsets[++g]=(int64_t)pos;pending=0;}
        for(size_t a=head[groups[j].root];a!=n;a=next[a])members[pos++]=(int64_t)a;
        if(count>cap/2)offsets[++g]=(int64_t)pos;else pending+=count;
    }
    if(pending)offsets[++g]=(int64_t)pos;
    if(pos==n)ret=(int64_t)g;
done:free(edges);free(groups);free(parent);free(size);free(head);free(tail);free(next);return ret;
}
