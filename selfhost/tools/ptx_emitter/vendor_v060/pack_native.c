#include <stdlib.h>
#include <string.h>
#include "pack_native.h"
static void fill(int64_t *x,int n,int64_t v){for(int i=0;i<n;i++)x[i]=v;}
static void bigger(int64_t *x,int64_t v){if(v>*x)*x=v;}
int ncc_pack(int n,int b,int t,int role,const int64_t *rows,const int64_t *order,const int64_t *unit,const unsigned char *emit,const unsigned char *ok,const int64_t *reason,const int64_t *target,const int64_t *source,int64_t *nodes,unsigned char *valid,int64_t *node_ptr,int64_t *owners,unsigned char *structural,int64_t *descriptor,int64_t *deferred,int64_t *deferred_ptr){
    if(n<1||n>1000000||b<1||b>1000000||t<1||t>1000000)return -1;
    int m=2*n,size=1,rc=-2;while(size<t)size*=2;
    int64_t *lane=malloc((size_t)m*8),*sib=calloc((size_t)(b+m),8),*slot=calloc((size_t)(b+t),8),*tree=malloc((size_t)size*16);
    unsigned char *seen=calloc((size_t)m,1);
    if(!lane||!sib||!slot||!tree||!seen)goto done;
    fill(lane,m,-1);fill(nodes,m*9,-1);fill(descriptor,m*4,-1);fill(deferred,m*3,-1);fill(node_ptr,b+1,0);fill(deferred_ptr,b+1,0);fill(tree,2*size,-1);memset(valid,0,(size_t)m);memset(structural,0,(size_t)m);
    int count=0;rc=-3;
    for(int j=0;j<m;j++){
        int64_t i=order[j];if(i<0||i>=m||seen[i])goto done;seen[i]=1;int64_t u=unit[i];if(u<0||u>=b)goto done;
        if(emit[i]&&ok[u]){lane[i]=count++;node_ptr[u+1]++;}
    }
    for(int j=0;j<m;j++){
        int i=(int)order[j],k=(int)lane[i];if(k<0)continue;const int64_t *r=rows+i*9;int u=(int)unit[i];
        if(r[4]<-1||r[4]>=m||r[1]<-1||r[1]>=t||r[2]<-1||r[2]>=t||r[3]<-1||r[3]>=t)goto done;
        int64_t p=r[4]>=0?lane[r[4]]:-1,a=r[1];int64_t *o=nodes+k*9;
        o[0]=r[0];o[1]=a;o[2]=r[2];o[3]=r[3]>=0?r[3]+1:-1;o[4]=p;o[5]=sib[p>=0?p+b:u]++;o[6]=role;o[7]=slot[a>=0?a+b:u]++;o[8]=k;
        valid[k]=1;structural[k]=a==-1;memcpy(descriptor+k*4,r+5,4*8);
        if(o[2]>=0&&o[3]>o[2]){int l=(int)o[2]+size,h=(int)o[3]+size;while(l<h){if(l&1)bigger(tree+l++,k);if(h&1)bigger(tree+--h,k);l/=2;h/=2;}}
    }
    for(int j=1;j<size;j++){bigger(tree+2*j,tree[j]);bigger(tree+2*j+1,tree[j]);}
    memcpy(owners,tree+size,(size_t)t*8);
    int dc=0;
    for(int j=0;j<m;j++){
        int u=(int)unit[j/2];if(reason[j]<0||!ok[u])continue;
        if(target[j]<0||target[j]>=m||source[j]<0||source[j]>=n)goto done;
        deferred[dc*3]=reason[j];deferred[dc*3+1]=lane[target[j]];deferred[dc*3+2]=source[j];dc++;deferred_ptr[u+1]++;
    }
    for(int u=1;u<=b;u++){node_ptr[u]+=node_ptr[u-1];deferred_ptr[u]+=deferred_ptr[u-1];}
    rc=0;
done:free(lane);free(sib);free(slot);free(tree);free(seen);return rc;
}
