#ifndef E3_METADATA_H
#define E3_METADATA_H
#include "lexer.h"
typedef struct {E2Result storage;E2I B,T;E2I *ids,*terms,*features,*spell;unsigned char *flags,*types,*partition;unsigned *unsafe,*status;} TokenMetadata;
int classify_tokens(const E2Runtime*,E2I N,const unsigned char*source,const LexedTokens*,const unsigned char*imported,E2I L,const E2I*table,TokenMetadata*);
int release_token_metadata(const E2Runtime*,TokenMetadata*);
#endif
