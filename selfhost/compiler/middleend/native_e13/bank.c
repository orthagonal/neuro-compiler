/* R11 defuse.py relation() and tuple-key bank lookup, on prepacked virtual definitions.
 * Each row: unique_definition, unique_class_id, pure_kind (1 COPY,2 constant),
 * source virtual ID, constant width, constant bit pattern, original opcode ID.
 * Frozen bank rows: ID, relationship kind, class ID, destination opcode, source opcode.
 * A matching ID is a proposal only; whole-CFG certification is still mandatory. */
#include "legacy/e17_history/native_e2/device.h"
void ncc_e13_defuse_match(I V,I Q,I K,const I*def,const I*pairs,const I*bank,I*id){
 I b=batch_id(),q=lane_id();if(q>=Q)return;I j=b*Q+q,d=pairs[2*j],s=pairs[2*j+1];id[j]=0;
 if(d<0||d>=V||s<0||s>=V||d==s)return;
 const I*a=def+(b*V+d)*7,*c=def+(b*V+s)*7;
 if(a[0]!=1||c[0]!=1||a[1]<=0||a[1]!=c[1])return;
 I k=0;if(a[2]==1&&a[3]==s)k=1;else if(a[2]==2&&c[2]==2&&a[4]==c[4]&&a[5]==c[5])k=2;
 if(!k)return;
 for(I i=0;i<K;i++){const I*t=bank+i*5;if(t[1]==k&&t[2]==a[1]&&(k==1||(t[3]==a[6]&&t[4]==c[6]))){id[j]=t[0];return;}}
}
