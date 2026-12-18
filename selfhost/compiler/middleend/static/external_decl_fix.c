#include "compiler/shared/device_abi/device.h"
typedef long long I;
void ncc_e17ai_external_decl_fix(I N,I*info){
 I i=lane_id();
 if(i>=N)return;
 I*o=info+10*i;
 /* External file-scope declarations do not allocate storage. */
 if(o[2]&&!o[1])o[5]=1;
}
