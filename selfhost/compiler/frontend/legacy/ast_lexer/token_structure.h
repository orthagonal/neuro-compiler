#ifndef E3_TOKEN_STRUCTURE_H
#define E3_TOKEN_STRUCTURE_H
#include "metadata.h"
typedef struct {E2Result storage;E2I *regions;unsigned char *scope,*cuts,*active;unsigned *status;} TokenStructure;
/* D5 token metadata, borrowed resident inputs, output regions [B,T,5].
 * context is optional [B,L], indexed by spelling; L=0 means no imports. */
int analyze_token_structure(const E2Runtime*,const LexedTokens*,const TokenMetadata*,E2I L,const unsigned char*context,int strict,TokenStructure*);
int release_token_structure(const E2Runtime*,TokenStructure*);
#endif
