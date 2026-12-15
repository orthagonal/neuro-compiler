#include "adapters.h"
#include <string.h>
int e17ar_prepare_bounded(const E2Runtime*r,uintptr_t dev,const E17AREnvelope*in,size_t ac,size_t cc,E2I*def,unsigned*status,E17AREnvelope*out,E3Structure*structure){
 if(!r||!r->copy||!r->alloc||!r->release||!structure||!out)return 1;
 memset(structure,0,sizeof(*structure));
 int rc=e17ar_envelope(r,dev,in,ac,cc,def,status,out);if(rc)return rc;
 const E17APLeaf*f=out->field;
 if(f[AR_NODES].dim[0]>4000000||f[AR_CST].dim[0]>4000000||f[AR_TERMS].dim[0]>4000000)return 1;
 E3StructureInput p={1,f[AR_NODES].dim[0],f[AR_CST].dim[0],f[AR_TERMS].dim[0],
 (const E2I*)((uintptr_t)f[AR_NODEPTR].data+sizeof(E2I)),f[AR_CC].data,f[AR_TC].data,f[AR_NODES].data,f[AR_DESC].data,f[AR_CST].data,f[AR_TERMS].data,f[AR_SPELL].data};
 return e3_structure_checked(r,&p,status,structure);
}
