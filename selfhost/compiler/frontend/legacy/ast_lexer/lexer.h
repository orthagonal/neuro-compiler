#ifndef E3_LEXER_H
#define E3_LEXER_H
#include "compiler/shared/device_abi/pipeline.h"
typedef struct {E2Result storage;E2I B,T;E2I*rows,*count;} LexedTokens;
/* Source [B,N] ASCII after translation/preprocessing, length [B] on device.
 * table is a fixed device-resident lexical vocabulary, [K+P,22]. */
int lex_source(const E2Runtime*,E2I B,E2I N,E2I T,E2I K,E2I P,const E2I*length,const unsigned char*source,const E2I*table,LexedTokens*);
int release_lexed_tokens(const E2Runtime*,LexedTokens*);
#endif
