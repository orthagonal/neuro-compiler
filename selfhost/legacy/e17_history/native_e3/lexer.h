#ifndef E3_LEXER_H
#define E3_LEXER_H
#include "legacy/e17_history/native_e2/pipeline.h"
typedef struct {E2Result storage;E2I B,T;E2I*rows,*count;} E3Lex;
/* Source [B,N] ASCII after translation/preprocessing, length [B] on device.
 * table is a fixed device-resident lexical vocabulary, [K+P,22]. */
int e3_lex(const E2Runtime*,E2I B,E2I N,E2I T,E2I K,E2I P,const E2I*length,const unsigned char*source,const E2I*table,E3Lex*);
int e3_lex_release(const E2Runtime*,E3Lex*);
#endif
