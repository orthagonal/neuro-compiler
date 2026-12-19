#include <stdint.h>
/* Use the wire format's fixed-width IDs on LP64 and Windows. */
/* Chronological OPEN/CLOSE event reduction, compact row indices.
 * Keep the state updates explicit for Stage-0 bootstrap qualification. */
int ncc_trace(const int64_t *actions,const int64_t *positions,int steps,int length,int64_t *rows,int cap){
    int stack[128];
    int children[128];
    int d=0;
    int n=0;
    int pos=0;
    if(steps<1)return -1;
    if(length<0)return -1;
    if(cap<1)return -1;
    for(int i=0;i<steps;i=i+1){
        if(positions[i]!=pos)return -1;
        int64_t a=actions[i];
        if(a>=2){
            if(d>=128)return -1;
            if(n>=cap)return -1;
            int parent=-1;
            int ordinal=0;
            if(d>0){
                parent=stack[d-1];
                ordinal=children[d-1];
                children[d-1]=ordinal+1;
            }else{
                if(n!=0)return -1;
            }
            int base=n*5;
            rows[base]=a;
            rows[base+1]=pos;
            rows[base+2]=-1;
            rows[base+3]=parent;
            rows[base+4]=ordinal;
            stack[d]=n;
            children[d]=0;
            d=d+1;
            n=n+1;
        }else if(a==0){
            if(d==0)return -1;
            if(pos>=length)return -1;
            pos=pos+1;
        }else if(a==1){
            if(d==0)return -1;
            d=d-1;
            rows[stack[d]*5+2]=pos;
        }else{
            return -1;
        }
    }
    if(d!=0)return -1;
    if(pos!=length)return -1;
    if(n==0)return -1;
    return n;
}
