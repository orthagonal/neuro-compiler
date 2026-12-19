#include "adapters.h"
#include <string.h>
int prepare_bounded_analysis(const E2Runtime*r,uintptr_t dev,const PreparationEnvelope*in,size_t ac,size_t cc,E2I*def,unsigned*status,PreparationEnvelope*out,SyntaxStructure*structure){
 if(!r||!r->copy||!r->alloc||!r->release||!structure||!out)return 1;
 memset(structure,0,sizeof(*structure));
 int rc=prepare_analysis_envelope(r,dev,in,ac,cc,def,status,out);if(rc)return rc;
 const ResidentTensorLeaf*f=out->field;
 if(f[AR_NODES].dim[0]>4000000||f[AR_CST].dim[0]>4000000||f[AR_TERMS].dim[0]>4000000)return 1;
 StructureAnalysisInput p={1,f[AR_NODES].dim[0],f[AR_CST].dim[0],f[AR_TERMS].dim[0],
 (const E2I*)((uintptr_t)f[AR_NODEPTR].data+sizeof(E2I)),f[AR_CC].data,f[AR_TC].data,f[AR_NODES].data,f[AR_DESC].data,f[AR_CST].data,f[AR_TERMS].data,f[AR_SPELL].data};
 return analyze_syntax_structure_checked(r,&p,status,structure);
}
