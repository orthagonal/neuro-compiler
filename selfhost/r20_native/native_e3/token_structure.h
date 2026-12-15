#ifndef E3_TOKEN_STRUCTURE_H
#define E3_TOKEN_STRUCTURE_H
#include "metadata.h"
typedef struct {E2Result storage;E2I *regions;unsigned char *scope,*cuts,*active;unsigned *status;} E3TokenStructure;
/* D5 token metadata, borrowed resident inputs, output regions [B,T,5].
 * context is optional [B,L], indexed by spelling; L=0 means no imports. */
int e3_token_structure(const E2Runtime*,const E3Lex*,const E3Meta*,E2I L,const unsigned char*context,int strict,E3TokenStructure*);
int e3_token_structure_release(const E2Runtime*,E3TokenStructure*);
#endif
